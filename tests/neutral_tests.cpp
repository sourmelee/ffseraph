// Game modules (docs/MODULES.md): the neutral core's readers and the rules of
// a ruleset. The module read here is made up (FFSentinel docs/modules/example,
// packed by its tools/module_check.py); no game's content is in it.
#include "game_card.h"
#include "neutral/shelf.h"
#include "neutral/command_line.h"
#include "neutral/field_map.h"
#include "neutral/walk.h"
#include "neutral/travel.h"
#include "neutral/minimap.h"
#include "neutral/module.h"
#include "neutral/rules.h"
#include "neutral/menu.h"
#include "neutral/battle_screen.h"
#include "image_assets.h"
#include <map>
#include <sstream>
#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <array>
#include <vector>

using namespace seraph;
using namespace seraph::neutral;
namespace fs=std::filesystem;
namespace {
void check(bool ok,const std::string& why){if(!ok)throw std::runtime_error(why);}
std::vector<std::uint8_t> bytes(const fs::path& path){
    std::ifstream in(path,std::ios::binary);
    check(bool(in),"the fixture "+path.string()+" is not there");
    return std::vector<std::uint8_t>((std::istreambuf_iterator<char>(in)),std::istreambuf_iterator<char>());
}
std::string text(const fs::path& path){const auto b=bytes(path);return std::string(b.begin(),b.end());}
void write(const fs::path& path,const std::string& s){std::ofstream(path,std::ios::binary)<<s;}
void write(const fs::path& path,const std::vector<std::uint8_t>& b){
    std::ofstream(path,std::ios::binary).write(reinterpret_cast<const char*>(b.data()),std::streamsize(b.size()));
}
// A picture as a PNG file whose data is only stored, not packed.
std::vector<std::uint8_t> png(int width,int height,const std::vector<std::uint8_t>& rgba){
    std::vector<std::uint8_t> out{0x89,'P','N','G',13,10,26,10};
    const auto number=[](std::vector<std::uint8_t>& to,std::uint32_t v){for(int k=24;k>=0;k-=8)to.push_back(std::uint8_t(v>>k));};
    const auto part=[&](const char* name,const std::vector<std::uint8_t>& data){
        number(out,std::uint32_t(data.size()));const auto from=out.size();
        out.insert(out.end(),name,name+4);out.insert(out.end(),data.begin(),data.end());
        std::uint32_t crc=~0u;
        for(auto i=from;i<out.size();++i){crc^=out[i];for(int k=0;k<8;++k)crc=(crc>>1)^(crc&1?0xEDB88320u:0u);}
        number(out,~crc);
    };
    std::vector<std::uint8_t> head;number(head,std::uint32_t(width));number(head,std::uint32_t(height));head.insert(head.end(),{8,6,0,0,0});part("IHDR",head);
    std::vector<std::uint8_t> lines,packed{0x78,1};const auto line=std::size_t(width)*4;
    for(int y=0;y<height;++y){lines.push_back(0);lines.insert(lines.end(),rgba.begin()+std::ptrdiff_t(line*std::size_t(y)),rgba.begin()+std::ptrdiff_t(line*std::size_t(y+1)));}
    std::uint32_t a=1,b=0;
    for(std::size_t at=0;at<lines.size();){
        const auto n=std::min<std::size_t>(65535,lines.size()-at);
        packed.push_back(at+n==lines.size());
        for(const auto v:{n&255,n>>8,(~n)&255,(~n>>8)&255})packed.push_back(std::uint8_t(v));
        for(std::size_t i=0;i<n;++i,++at){packed.push_back(lines[at]);a=(a+lines[at])%65521;b=(b+a)%65521;}
    }
    number(packed,b<<16|a);part("IDAT",packed);part("IEND",{});
    return out;
}
template<class F> std::string refusal(F&& f){
    try{f();}catch(const std::exception& e){return e.what();}
    return {};
}
bool has(const std::string& sentence,const std::string& part){return sentence.find(part)!=std::string::npos;}
std::string swapped(std::string s,const std::string& from,const std::string& to){
    const auto at=s.find(from);check(at!=std::string::npos,"the card has no "+from);
    return s.replace(at,from.size(),to);
}
std::string without(std::string s,const std::string& line){
    const auto ending=has(s,line+"\r\n")?"\r\n":"\n";
    return swapped(std::move(s),line+ending,"");
}
// The cases of FFSentinel tools/module_vectors.py: the reference rules there,
// run on this module's own tables. Each line is a rule, what goes in, "=",
// what must come out. Returns how many cases of each rule were equal; throws
// at the first that is not.
std::map<std::string,int> equalToVectors(const Rules& rules,const std::string& lines){
    static const std::array<const char*,8> moved{"strength","vitality","magic","spirit","dexterity","luck","hp","mp"};
    const auto& values=rules.values();
    const auto at=[&](const char* name){const int v=values.find(name);check(v>=0,std::string("the rules bring no value ")+name);return std::size_t(v);};
    std::map<std::string,int> equal;
    std::istringstream in(lines);
    for(std::string line;std::getline(in,line);){
        if(line.empty()||line[0]=='#')continue;
        std::istringstream words(line);
        std::string provider,rule,word;
        words>>provider>>rule;
        std::vector<long long> given,wanted,got;
        for(bool after=false;words>>word;){if(word=="=")after=true;else(after?wanted:given).push_back(std::stoll(word));}
        const auto g=[&](std::size_t i){check(i<given.size(),"a vector is too short: "+line);return int(given[i]);};
        if(provider=="ff7-levels"){
            const auto* levels=rules.levels();
            check(levels,"the rules have no door levels");
            if(rule=="start"){
                const auto c=rules.begin(g(0));
                got={c.level,c.experience};
                for(std::size_t i=0;i<6;++i)got.push_back(c.own[at(moved[i])]);
                for(std::size_t i=0;i<6;++i)got.push_back(c.added[at(moved[i])]);
                for(const int v:{c.hp,c.own[at("hp")],c.mp,c.own[at("mp")]})got.push_back(v);
            }else if(rule=="join"){
                auto c=rules.begin(g(0));
                const auto known=std::vector<int>(given.begin()+2,given.begin()+2+g(1));
                const std::size_t rest=std::size_t(2+g(1));
                int k=0;
                levels->join(c,known,g(rest),[&]{const int v=(g(rest+1)*(k+1)+g(rest+2)+k*k/3)%8;++k;return v;});
                got={c.level,c.experience};
                for(const char* name:moved)got.push_back(c.own[at(name)]);
            }else if(rule=="experience")got={levels->experience(g(0),g(1))};
            else if(rule=="level")got={levels->levelAt(g(0),std::uint32_t(given.at(1)))};
            else if(rule=="after")got={levels->after(g(0),int(at(moved.at(std::size_t(g(1))))),g(2),g(3),g(4))};
            else check(false,"a rule of ff7-levels these tests do not know: "+rule);
        }else if(provider=="ff7-equipment"&&rule=="worth"){
            auto c=rules.blank();
            for(std::size_t i=0;i<6;++i){c.own[at(moved[i])]=g(i);c.added[at(moved[i])]=g(6+i);}
            c.worn={g(12),g(13),g(14)};
            c.hp=g(15);c.own[at("hp")]=g(16);c.mp=g(17);c.own[at("mp")]=g(18);
            const auto w=rules.worth(c);
            for(std::size_t i=0;i<6;++i)got.push_back(w.values[at(moved[i])]);
            for(const char* name:{"attack","defence","magic_attack","magic_defence","hp","mp"})got.push_back(w.values[at(name)]);
            for(const long long v:{(long long)w.hp,(long long)w.mp,(long long)w.hitsWith,(long long)w.halves,(long long)w.nothingFrom,(long long)w.healedBy,
                                   (long long)w.gives,(long long)w.keepsOut})got.push_back(v);
        }else if(provider=="mp"&&rule=="pay"){
            const auto* points=rules.points();
            check(points,"the rules have no door mp");
            Character c;c.mp=g(0);
            got={points->enough(c,g(1))};
            points->pay(c,g(1));
            got.push_back(c.mp);
        }else if(provider=="ff7-use"){
            const auto* uses=rules.uses();
            check(uses,"the rules have no door uses");
            if(rule=="start")got={rules.begin(g(0)).mood};
            else if(rule=="offers"||rule=="casts")for(int n=0;n<g(0);++n)got.push_back(rule=="offers"?uses->offers(n):uses->casts(n));
            else if(rule=="item"||rule=="cast"){
                const bool item=rule=="item";
                const std::size_t first=item?3:7,each=item?12:5;
                std::vector<Character> people(3,rules.blank());
                std::vector<Someone> party(3);
                for(std::size_t i=0;i<3;++i)if(const auto p=first+each*i;g(p)){
                    people[i].hp=g(p+1);people[i].mp=g(p+3);
                    party[i]={&people[i],g(p+2),g(p+4)};
                    if(item){people[i].mood=g(p+5);for(std::size_t k=0;k<6;++k)people[i].added[at(moved[k])]=g(p+6+k);}
                }
                Used done;
                if(item)done=uses->use(g(0),party,std::size_t(g(2)),g(1)!=0);
                else{
                    Worth w;w.values.assign(values.size(),0);
                    w.values[at("magic_attack")]=g(6);
                    people[std::size_t(g(2))].level=g(5);
                    done=uses->cast(g(0),g(1),party,std::size_t(g(2)),w,std::size_t(g(3)),g(4)!=0);
                }
                got={done==Used::unknown?2:done==Used::done?1:0};
                for(const auto& c:people){
                    got.push_back(c.hp);got.push_back(c.mp);
                    if(item){got.push_back(c.mood);for(std::size_t k=0;k<6;++k)got.push_back(c.added[at(moved[k])]);}
                }
            }else check(false,"a rule of ff7-use these tests do not know: "+rule);
        }else if(provider=="ff7-limits"){
            const auto* limit=rules.limit();
            check(limit,"the rules have no door limit");
            const auto state=[](const Character& c){
                std::vector<long long> out{c.limits.level,c.limits.gauge,c.limits.known,c.limits.beaten};
                out.insert(out.end(),c.limits.used.begin(),c.limits.used.end());
                return out;
            };
            auto c=rules.begin(g(0));
            if(rule=="start")got=state(c);
            else if(rule=="places")for(int level=1;level<=limit->tiers();++level)for(int place=0;place<limit->places();++place)got.push_back(limit->at(g(0),level,place));
            else{
                c.limits={g(1),g(2),std::uint32_t(g(3)),g(4),{g(5),g(6),g(7)}};
                if(rule=="choose")got={limit->choose(c,g(8))};
                else if(rule=="book")got={limit->read(c,g(8))};
                else if(rule=="after")limit->fought(c,g(8),g(9));
                else if(rule=="gauge"){c.mood=g(10);limit->struck(c,g(8),g(9));got={c.limits.gauge};}
                else check(false,"a rule of ff7-limits these tests do not know: "+rule);
                if(rule!="gauge"){const auto now=state(c);got.insert(got.end(),now.begin(),now.end());}
            }
        }else if(provider=="ff7-encounters"&&rule=="step"){
            const auto* door=rules.encounters();
            check(door,"the rules have no door encounters");
            auto game=rules.newGame();
            game.road={g(4),g(5),g(6),g(7),g(8),g(3)};
            std::vector<Worth> worths(1);
            worths[0].abilities.party={0,g(9),0,g(11),g(10)}; // as ff7-materia orders it
            const auto last=std::find_if(game.party.rbegin(),game.party.rend(),[](int who){return who>=0;});
            auto& c=game.characters[std::size_t(*last)];
            for(auto& stone:c.stones)stone=Stone{};
            if(g(12)){
                const auto open=rules.sockets()->sockets(c);
                constexpr int firstStrike=10;
                check(!open.empty()&&rules.stones()->levels(firstStrike)==5,"nobody can carry the Materia this vector needs");
                c.stones[std::size_t(open.front().first)]={firstStrike,rules.stones()->pointsFor(firstStrike,5)};
            }
            check(door->here(game,g(0),g(1),g(2)),"no battle comes on the square of a vector: "+line);
            const auto met=door->step(game,g(0),g(1),g(2),worths);
            got={met.battle,met.surprise};
            got.insert(got.end(),game.road.begin(),game.road.begin()+5);
        }else if(provider=="ff7-shops"){
            const auto* shops=rules.shops();
            check(shops,"the rules have no door shops");
            if(rule=="start")got={rules.newGame().gil};
            else if(rule=="goods"){
                const auto& all=shops->goods(std::size_t(g(0)));
                got.push_back((long long)all.size());
                for(const auto& good:all)for(const long long v:{(long long)good.stone,(long long)good.number,(long long)shops->price(good)})got.push_back(v);
            }else if(rule=="worth")for(int k=0;k<g(1);++k)got.push_back(shops->worth(g(0)+k));
            else if(rule=="stone")got={shops->worth(Stone{g(0),std::uint32_t(g(1))})};
            else if(rule=="buy"){
                auto game=rules.newGame();
                const int number=g(1);
                const auto* kind=rules.bag()->kindOf(number);
                check(kind,"a vector buys what lies in no bag: "+line);
                game.gil=std::uint32_t(g(0));
                game.bag.assign(game.bag.size(),BagPlace{});
                rules.bag()->add(game,number,g(2));
                std::size_t wearers=0;
                const auto& places=rules.equipment()->places();
                for(std::size_t who=0;who<game.characters.size();++who)for(std::size_t place=0;place<places.size();++place)if(places[place].table==kind->table){
                    const int row=number-kind->first;
                    game.known[who]=wearers<std::size_t(g(3))||who%2; // who is not known does not count
                    game.characters[who].worn[place]=wearers<std::size_t(g(3))||!game.known[who]?row:row?row-1:row+1;
                    wearers+=wearers<std::size_t(g(3));
                }
                check(wearers==std::size_t(g(3)),"a vector has more wear a thing than there are characters: "+line);
                got={shops->most(game,{false,number})};
                if(got[0]>0){ // and buying them does what it says
                    const auto before=game.gil;
                    check(rules.buy(game,{false,number},int(got[0])).empty()&&game.gil==before-shops->price({false,number})*got[0]&&rules.bag()->count(game,number)==g(2)+got[0],"what is bought: "+line);
                    check(!rules.buy(game,{false,number},1).empty()||shops->price({false,number})==0,"and no more than that: "+line);
                }
            }else check(false,"a rule of ff7-shops these tests do not know: "+rule);
        }else if(provider=="items"&&rule=="bag"){
            auto game=rules.newGame();
            for(int k=0;k<g(0);++k){
                const int number=g(std::size_t(2+3*k)),count=g(std::size_t(3+3*k));
                got.push_back(g(std::size_t(1+3*k))?rules.bag()->take(game,number,count):rules.bag()->add(game,number,count));
            }
            std::vector<long long> held;
            for(std::size_t place=0;place<game.bag.size();++place)if(game.bag[place].number>=0){
                held.push_back((long long)place);held.push_back(game.bag[place].number);held.push_back(game.bag[place].count);
            }
            got.push_back((long long)held.size()/3);
            got.insert(got.end(),held.begin(),held.end());
        }else if(provider=="ff7-materia"&&rule=="stock"){
            const auto game=rules.newGame();
            std::vector<long long> held;
            for(std::size_t place=0;place<game.stock.size();++place)if(game.stock[place].kind>=0){
                held.push_back((long long)place);held.push_back(game.stock[place].kind);held.push_back(game.stock[place].points);
            }
            got.push_back((long long)held.size()/3);
            got.insert(got.end(),held.begin(),held.end());
        }else if(provider=="ff7-equipment"&&rule=="start"){
            const auto c=rules.begin(g(0));
            got.assign(c.worn.begin(),c.worn.end());
        }else if(provider=="ff7-materia"&&rule=="start"){
            const auto c=rules.begin(g(0));
            for(const auto& stone:c.stones){got.push_back(stone.kind);got.push_back(stone.kind<0?0:stone.points);}
        }else if(provider=="ff7-materia"&&(rule=="worth"||rule=="begins")){
            auto c=rules.blank();
            Choices choices;
            if(rule=="begins"){c=rules.begin(g(0));choices.magicOrder=g(1);}
            else{
                for(std::size_t i=0;i<6;++i){c.own[at(moved[i])]=g(i);c.added[at(moved[i])]=g(6+i);}
                c.worn={g(12),g(13),g(14)};
                c.hp=g(15);c.own[at("hp")]=g(16);c.mp=g(17);c.own[at("mp")]=g(18);
                choices.magicOrder=g(19);
                for(std::size_t k=0;k<16;++k){c.stones[k].kind=g(20+2*k);c.stones[k].points=std::uint32_t(given.at(21+2*k));}
            }
            const auto w=rules.worth(c,choices);
            const auto& a=w.abilities;
            for(std::size_t i=0;i<6;++i)got.push_back(w.values[at(moved[i])]);
            for(const char* name:{"attack","defence","magic_attack","magic_defence","hp","mp"})got.push_back(w.values[at(name)]);
            for(const long long v:{(long long)w.hp,(long long)w.mp,(long long)w.hitsWith,(long long)w.halves,(long long)w.nothingFrom,(long long)w.healedBy,
                                   (long long)w.gives,(long long)w.keepsOut,(long long)w.values[at("experience_more")],(long long)w.values[at("cover")],
                                   (long long)a.marks,(long long)a.columns})got.push_back(v);
            for(const int v:a.party)got.push_back(v);
            got.push_back((long long)a.reactions.size());
            for(const auto& r:a.reactions)for(const int v:{r.when,r.number,r.chance})got.push_back(v);
            long long there=0;
            for(const auto& m:a.menu)there+=bool(m);
            got.push_back(there);
            for(std::size_t k=0;k<a.menu.size();++k)if(a.menu[k])for(const int v:{int(k),a.menu[k]->number,a.menu[k]->all,a.menu[k]->beside})got.push_back(v);
            check(a.lists.size()==3&&a.lists[0].name=="magic"&&a.lists[1].name=="summons"&&a.lists[2].name=="skills","the three lists of spells");
            for(const auto& list:a.lists){
                there=0;
                for(const auto& p:list.places)there+=bool(p);
                got.push_back(there);
                for(std::size_t k=0;k<list.places.size();++k)if(const auto& p=list.places[k]){
                    for(const int v:{int(k),p->number,p->cost,p->targets})got.push_back(v);
                    if(list.name!="skills")for(const int v:{p->all,p->fourfold,p->times,p->beside,p->turbo})got.push_back(v);
                }
            }
        }else if(provider=="ff7-materia"&&rule=="ap"){
            check(rules.stones(),"the rules have no door materia");
            auto c=rules.blank();
            c.worn={g(0),g(1),-1};
            for(std::size_t k=0;k<16;++k){c.stones[k].kind=g(2+2*k);c.stones[k].points=std::uint32_t(given.at(3+2*k));}
            const auto gained=rules.stones()->gain(c,std::uint32_t(given.at(34)));
            for(const auto& stone:c.stones){got.push_back(stone.kind);got.push_back(stone.kind<0?0:stone.points);}
            got.push_back(gained.rose);got.push_back((long long)gained.born.size());
            for(const int kind:gained.born)got.push_back(kind);
        }else check(false,"a vector of a rule these tests do not know: "+line);
        if(got!=wanted){
            std::string said;
            for(const auto v:got)said+=" "+std::to_string(v);
            check(false,"not what the reference rule gives: "+line+"; FFSeraph gives"+said);
        }
        ++equal[provider+" "+rule];
    }
    return equal;
}
}

int main(int argc,char** argv){
    try{
        if(argc==4&&std::string(argv[1])=="--vectors"){
            // Any module against vectors cut from it (the owner's built module, on his machine).
            const auto module=loadModule(argv[2]);
            const Rules rules(module.ruleset,module.tables);
            for(const auto& [rule,cases]:equalToVectors(rules,text(argv[3])))std::cout<<rule<<": "<<cases<<" cases equal\n";
            return 0;
        }
        if((argc==3||argc==4)&&std::string(argv[1])=="--menu"){
            // The menu of any module as text, after keys: u d (cursor), k (enter), b (back), q e (character), z x (level), o (order of spells, exchange), l r (left, right).
            const auto module=loadModule(argv[2]);
            Menu menu(module);
            for(const char key:std::string(argc==4?argv[3]:"")){
                const std::string keys="udkbqezxolr";
                const auto at=keys.find(key);
                if(at==std::string::npos)throw std::runtime_error(std::string("no key ")+key);
                if(!menu.press(Menu::Key(at)))std::cout<<"(the menu was left)\n";
            }
            const auto screen=menu.screen();
            for(std::size_t i=0;i<std::max(screen.left.size(),screen.right.size());++i){
                std::string left=i<screen.left.size()?std::string(screen.left[i].chosen?"> ":"  ")+screen.left[i].text:"";
                if(left.size()<58)left.append(58-left.size(),' ');
                std::cout<<left<<(i<screen.right.size()?std::string(screen.right[i].chosen?"|> ":"|  ")+screen.right[i].text:"")<<'\n';
            }
            std::cout<<screen.note<<'\n'<<screen.keys<<'\n';
            return 0;
        }
        check(argc==3,"usage: seraph_neutral_tests FIXTURE_FOLDER VECTORS   or   --vectors MODULE_FOLDER VECTORS   or   --menu MODULE_FOLDER [KEYS]");
        const fs::path fixture=argv[1];
        const auto packed=bytes(fixture/moduleTablesName);
        const auto card=text(fixture/gameCardName);

        // --- The packed tables come back as they were written.
        const auto tables=Tables::read(packed);
        {std::string names;
         for(const auto& t:tables.all())names+=t.name+" ";
         check(names=="accessories armour attacks backdrops bag battle_scripts battles character_scripts characters commands curves element_bits encounters field_random_table fights figures growth_steps items limits look magic_menu_orders magic_order maps materia materia_effects materia_prices menu_sounds monster_attacks monster_pictures monster_scripts monsters new_game prices random_table shops stalls starting_bag starting_characters talk weapons ","the tables in the order of their names");}
        const auto& items=tables.table("items");
        check(items.rows==16&&items.column("name",ColumnKind::text).text(1)=="Test Blade"&&items.column("kind",ColumnKind::u8).number(2)==2&&
              items.column("price",ColumnKind::u32).number(2)==600,"plain columns");
        const auto& characters=tables.table("characters");
        const auto& weapon=characters.column("weapon",ColumnKind::ref);
        check(characters.rows==3&&weapon.number(0)==1&&weapon.number(1)==noRow&&weapon.target==tables.find("items")-tables.all().data(),"a ref names a row of another table, or none");
        const auto& carries=characters.column("carries",ColumnKind::list);
        check(carries.element==ColumnKind::ref&&carries.listSize(0)==3&&carries.listValue(0,2)==2&&carries.listSize(1)==0&&carries.listSize(2)==1,
            "a list of refs");
        const auto& curve=characters.column("curve",ColumnKind::list);
        check(curve.element==ColumnKind::i16&&curve.listValue(0,1)==-3&&curve.listSize(2)==0,"a list of numbers, with a negative one");
        check(tables.table("stalls").column("percent",ColumnKind::i16).number(0)==100,"the third table");
        check(tables.find("nothing")==nullptr&&has(refusal([&]{tables.table("nothing");}),"no table \"nothing\""),"a missing table is named");
        check(has(refusal([&]{items.column("weight",ColumnKind::u8);}),"\"items\" has no column \"weight\""),"a missing column is named");
        check(has(refusal([&]{items.column("price",ColumnKind::u8);}),"holds u32, not u8"),"another kind of column is named");

        // --- Damage is refused or read as something else; it never faults.
        std::size_t refused=0;
        for(std::size_t at=0;at<packed.size();++at)for(const std::uint8_t flip:{0x01,0x80,0xFF}){
            auto bad=packed;bad[at]^=flip;
            try{Tables::read(bad);}catch(const std::runtime_error& e){
                check(has(e.what(),"The module's tables are damaged"),"damage has its own sentence");++refused;
            }
        }
        check(refused>packed.size(),"most damage is noticed");
        for(std::size_t size=0;size<packed.size();++size)
            check(!refusal([&]{Tables::read(std::vector<std::uint8_t>(packed.begin(),packed.begin()+std::ptrdiff_t(size)));}).empty(),"a cut-off file is refused");
        {auto longer=packed;longer.push_back(0);check(!refusal([&]{Tables::read(longer);}).empty(),"bytes after the end are refused");}

        // --- A map of the module: read as written, and walked by the field's own rule.
        const auto packedMap=bytes(fixture/"maps"/"room.map");
        const auto room=ModuleMap::read(packedMap);
        check(room.width==8&&room.height==6&&room.dots==32&&room.sheets==std::vector<std::string>({"room-1"})&&room.layers.size()==3&&room.top==1&&room.light&&
              room.under==1&&room.startX==1&&room.startY==3&&room.facing==3,"the room as it was written");
        check(room.blocked(0,0)&&!room.blocked(1,1)&&room.blocked(2,2)&&room.blocked(4,4)&&room.blocked(-1,3)&&room.blocked(8,3)&&
              room.layers[0][1*8+1]==1&&room.layers[1][1*8+3]==7&&room.layers[1][0]==0,"its walls and tiles");
        check(room.front(4,1)==1&&room.front(6,3)==3&&room.front(3,1)==0&&room.front(-1,0)==0,"who lies in front, a square at a time");
        // The two bytes behind the start: more layers on top than there are, light without a layer on top, a flag nobody knows, no marks where they are said to be.
        for(const auto [at,value]:std::vector<std::array<int,2>>{{26,3},{26,0},{27,4},{27,2},{26,255}}){
            auto bad=packedMap;bad[std::size_t(at)]=std::uint8_t(value);
            check(has(refusal([&]{ModuleMap::read(bad);}),"The module's map is damaged"),"a wrong count of layers on top or a wrong flag is refused");
        }
        const auto field=fieldMap(room);
        check(field.map.start.width==8&&field.map.start.height==6&&field.map.start.x==1&&field.map.start.y==3&&field.map.start.direction==3&&
              field.map.start.layer==0&&field.map.layers.size()==1&&field.map.images.ids[0]==-1&&field.map.images.ids[1]==-1,
            "the field's own map, built from it: the walls alone, for the field is only asked where one may go");
        // Every free square, every direction: the field lets a figure step exactly where no wall stands.
        constexpr int stepX[]{0,0,-1,1},stepY[]{-1,1,0,0};
        int steps=0,stopped=0;
        for(int y=0;y<room.height;++y)for(int x=0;x<room.width;++x)if(!room.blocked(x,y))for(unsigned d=0;d<4;++d){
            const bool may=mayStep(field,x,y,d);
            check(may==!room.blocked(x+stepX[d],y+stepY[d]),"the field stops at walls and nowhere else");
            ++(may?steps:stopped);
        }
        check(steps>0&&stopped>0&&mayStep(field,1,3,3)&&!mayStep(field,1,3,2)&&!mayStep(field,1,1,0)&&!mayStep(field,3,2,2),"from the start: right is free, left is the wall");
        // A square may leave only some of its sides open, or be open whatever the sides say (the marks of a map of
        // Final Fantasy Dimensions' kind). The field's own rule reads them: a step needs the side it leaves by and
        // the side it enters by.
        {
            ModuleMap m;m.width=3;m.height=3;m.dots=32;m.sheets={"room-1"};m.layers.push_back(std::vector<std::uint16_t>(9,1));m.under=1;
            m.levels.resize(1);m.edges.resize(m.layers.size());auto& walls=m.levels[0].walls;walls.assign(9,ModuleMap::wallFree);m.startX=1;m.startY=1;
            const auto set=[&](int x,int y,std::uint8_t mark){walls[std::size_t(y*3+x)]=mark;};
            set(1,0,ModuleMap::wallSides+0xD); // above the middle: its lower side is shut
            set(0,1,ModuleMap::wallSides+0x0); // left of it: no side open
            set(2,1,ModuleMap::wallOpen);      // right of it: open whatever the sides say
            set(1,2,ModuleMap::wallBlocked);   // below it: a wall
            set(2,2,ModuleMap::wallSides+0xE); // its upper side is shut
            const auto sided=fieldMap(m);
            check(m.sides(1,0)==0xD&&m.sides(1,1)==15&&m.sides(2,1)==15&&!m.blocked(0,1)&&m.blocked(1,2),"a square's sides, as the map says them");
            check(!mayStep(sided,1,1,0)&&!mayStep(sided,1,0,1),"a shut side stops a step both ways");
            check(mayStep(sided,0,0,3)&&mayStep(sided,1,0,2)&&mayStep(sided,1,0,3),"the square's other sides are open");
            check(!mayStep(sided,1,1,2)&&!mayStep(sided,0,1,0)&&!mayStep(sided,0,0,1),"a square with no side open is neither entered nor left");
            check(mayStep(sided,1,1,3)&&mayStep(sided,2,1,2)&&mayStep(sided,2,0,1)&&mayStep(sided,2,2,0),
                "a square that is open whatever the sides say is entered from every side, also past a shut one");
            check(!mayStep(sided,2,1,1),"leaving it, the side of the next square still counts");
            check(!mayStep(sided,1,1,1)&&!mayStep(sided,1,1,0),"walls and shut sides round the middle");
            // Packed: a mark is free, blocked, open, or sixteen and the sides; nothing else is read.
            auto marked=packedMap;const auto wallsAt=marked.size()-2*std::size_t(room.width*room.height); // the marks of who lies in front come after them
            marked[wallsAt+1*8+1]=ModuleMap::wallSides+0xE;
            check(ModuleMap::read(marked).sides(1,1)==0xE&&!ModuleMap::read(marked).blocked(1,1),"a packed map says a square's sides");
            marked[wallsAt+1*8+1]=ModuleMap::wallOpen;
            check(ModuleMap::read(marked).mark(1,1)==ModuleMap::wallOpen,"and a square that is open whatever the sides say");
            for(const std::uint8_t wrong:{std::uint8_t(3),std::uint8_t(15),std::uint8_t(31),std::uint8_t(255)}){
                marked[wallsAt+1*8+1]=wrong;
                check(!refusal([&]{ModuleMap::read(marked);}).empty(),"a mark the format does not know is refused");
            }
        }
        std::size_t refusedMaps=0;
        for(std::size_t at=0;at<packedMap.size();++at)for(const std::uint8_t flip:{0x01,0x80,0xFF}){
            auto bad=packedMap;bad[at]^=flip;
            try{ModuleMap::read(bad);}catch(const std::runtime_error& e){
                check(has(e.what(),"The module's map is damaged"),"a damaged map has its own sentence");++refusedMaps;
            }
        }
        check(refusedMaps>packedMap.size()/2,"much damage to a map is noticed");
        for(std::size_t size=0;size<packedMap.size();++size)
            check(!refusal([&]{ModuleMap::read(std::vector<std::uint8_t>(packedMap.begin(),packedMap.begin()+std::ptrdiff_t(size)));}).empty(),"a cut-off map is refused");
        {auto longer=packedMap;longer.push_back(0);check(!refusal([&]{ModuleMap::read(longer);}).empty(),"bytes after a map's end are refused");}
        { // As many sheets as a map likes: the field asks for the walls alone, the walker draws from them all.
            auto three=packedMap;
            const std::string names("a\0b\0c\0\0\0",8); // three names, filled up to a multiple of 4
            three.erase(three.begin()+28,three.begin()+28+8); // "room-1" and its zeros
            three.insert(three.begin()+28,names.begin(),names.end());
            three[20]=3;
            check(ModuleMap::read(three).sheets.size()==3&&refusal([&]{fieldMap(ModuleMap::read(three));}).empty(),"a map of three sheets is walked");
        }
        check(validModuleName("md1stin")&&validModuleName("nmkin_1")&&validModuleName("guard-scorpion")&&!validModuleName("Cloud")&&
              !validModuleName("")&&!validModuleName("-a")&&!validModuleName("two words")&&!validModuleName("a/b"),"the names a module may give");

        // --- The list of slots, doors and providers.
        check(slots().size()==11&&doors().size()==25&&cheats().size()==2,"eleven slots, twenty-five doors, two cheats");
        for(const auto& p:providers()){
            check(findProvider(p.slot,p.name)==&p,"a provider is listed once");
            bool slot=false;
            for(const auto& s:slots())slot=slot||s.name==p.slot;
            check(slot,"a provider fills a slot that is listed");
            for(const auto& list:{doorList(p.offers),doorList(p.needs)})for(const auto door:list){
                bool known=false;
                for(const auto d:doors())known=known||d==door;
                check(known,"a provider names doors that are listed");
            }
        }
        check(has(listProviders(),"provider abilities ff7-materia offers [materia spells commands] needs [sockets mp] scale ff7 built\n"),"the list as text");

        // --- A ruleset: the card's lines, and what makes one wrong.
        const auto rules=readRuleset(card);
        check(rules.name=="example"&&rules.active==3&&rules.reserve==6&&rules.parties==1&&rules.cheats.size()==2&&
              rules.startParty==std::vector<int>({0,1})&&rules.of("menus").size()==10&&rules.of("menus")[2]=="materia"&&
              rules.of("resources").size()==4&&rules.offers("sockets")&&!rules.offers("junction"),"the card's lines of a module");
        checkRuleset(rules);
        const auto wrong=[&](const std::string& changed){return refusal([&]{checkRuleset(readRuleset(changed));});};
        check(has(wrong(swapped(card,"slot.equipment=ff7-equipment","slot.equipment=ff8-weapons")),"\"ff7-materia\" needs \"sockets\""),
            "a need that nothing offers names both");
        check(has(wrong(without(card,"slot.resources=mp")),"needs \"mp\""),"so does a resource that is not there");
        check(has(wrong(swapped(card,"slot.turns=ff7-atb","slot.turns=ff8-atb")),"mix the scales of ff7 and ff8"),"two scales are refused");
        check(has(wrong(swapped(card,"slot.menus=limit","slot.menus=junction")),"\"junction\" needs \"junction\""),
            "a page of the menu needs its system");
        check(has(wrong(without(card,"slot.battle=ff7-battle")),"leave the slot battle empty"),"an empty slot is named");
        check(has(wrong(card+"slot.battle=ff8-battle\n"),"takes one provider"),"a slot for one takes one");
        check(has(wrong(card+"slot.menus=save\n"),"twice"),"a provider is named once");
        check(has(wrong(swapped(card,"slot.turns=ff7-atb","slot.turns=made-up")),"\"made-up\" in the slot turns"),"an unknown provider is named");
        check(has(wrong(card+"slot.weather=rain\n"),"does not know (weather)"),"an unknown slot is named");
        check(has(wrong(swapped(card,"party=3 6 1","party=0 6 1")),"party"),"a party of nobody is refused");
        check(has(wrong(swapped(card,"cheat=party","cheat=godmode")),"(godmode)"),"an unknown cheat is named");
        check(has(wrong(swapped(card,"start.party=0 1","start.party=0 1 2 0 1 2 0 1 2 0")),"more characters"),"more characters than the party holds");
        for(const auto& bad:{swapped(card,"party=3 6 1","party=3 6"),swapped(card,"party=3 6 1","party=3 x 1"),swapped(card,"party=3 6 1","party=3 6 1 "),
                without(card,"party=3 6 1"),swapped(card,"slot.look=ff7-look","slot.look="),card+"start.party=1\n",card+"party=3 6 1\n"})
            check(has(wrong(bad),"card is damaged"),"a damaged line of the card is refused");
        check(has(wrong(without(card,"content=module/1")),"not the card of a game module"),"another game's card is no module");

        // --- The card's switch: other rules pass only on the card of a module.
        const auto read=parseGameCard(card);
        check(read.game.id=="module-example"&&read.game.ruleset=="example"&&read.game.title=="Example room","the card of a module is taken");
        check(has(refusal([&]{parseGameCard(without(card,"content=module/1"));}),"other rules (example)"),"other rules without a module are refused as before");
        check(has(refusal([&]{parseGameCard(swapped(card,"content=module/1","content=module/2"));}),"other rules (example)"),"a later format is not taken");
        check(has(refusal([&]{parseGameCard(swapped(card,"base=ffd","base=ff7"));}),"another game (ff7)"),"the base stays Final Fantasy Dimensions");

        // --- A module from its folder.
        const auto module=loadModule(fixture);
        check(module.module=="example"&&module.id=="module-example"&&module.title=="Example room"&&module.author=="FFSentinel"&&
              module.version=="1"&&module.saves==1&&!module.local&&module.tables.all().size()==40,"a module is read");
        const auto said=describe(module);
        check(has(said,"Module: Example room (example), version 1\n")&&has(said,"Rules: example; 3 fight, 6 in reserve, 1 party\n")&&
              has(said,"abilities: ff7-materia\n")&&has(said,"battle: ff7-battle\n")&&has(said,"growth: ff7-levels\n")&&has(said,"equipment: ff7-equipment\n")&&
              has(said,"characters 3 rows, 22 columns; ")&&has(said,"shops 5 rows, 5 columns; stalls 1 rows, 3 columns; starting_bag 4 rows, 3 columns; starting_characters 3 rows, 32 columns; talk 3 rows, 2 columns; weapons 16 rows, 27 columns;\n")&&
              has(said,"Begins on: room, 8 x 6 squares, 1 sheet, 27 blocked, start 1,3\n")&&
              has(said,"Cheats: everything party\n")&&has(said,"cannot play it yet"),"what a module is, in words");
        check(module.startMap=="room"&&module.start&&module.start->width==8,"its first map is read with it");
        const auto root=fs::temp_directory_path()/"seraph-neutral-tests";
        fs::remove_all(root);
        const auto make=[&](const std::string& name,const std::string& cardText,const std::vector<std::uint8_t>* tableBytes){
            const auto folder=root/name;fs::create_directories(folder);
            for(const char* part:{"maps","tilesets","figures"})fs::copy(fixture/part,folder/part,fs::copy_options::recursive);
            if(!cardText.empty())write(folder/gameCardName,cardText);
            if(tableBytes)write(folder/moduleTablesName,*tableBytes);
            return folder;
        };
        check(has(refusal([&]{loadModule(make("empty","",nullptr));}),"There is no game module in"),"a folder without a card is no module");
        check(has(refusal([&]{loadModule(make("no-tables",card,nullptr));}),"has no tables"),"a module without tables is refused");
        {auto bad=packed;bad[0]='X';check(has(refusal([&]{loadModule(make("bad-tables",card,&bad));}),"tables are damaged"),"damaged tables are refused");}
        check(has(refusal([&]{loadModule(make("rules",swapped(card,"slot.turns=ff7-atb","slot.turns=ff8-atb"),&packed));}),"mix the scales"),
            "rules that do not fit are refused before the tables are read");
        check(has(refusal([&]{loadModule(make("member",swapped(card,"start.party=0 1","start.party=0 7"),&packed));}),"character 7"),
            "a character who is not in the tables is named");
        check(has(refusal([&]{loadModule(make("id",swapped(card,"module=example","module=another"),&packed));}),"card is damaged"),
            "the card's id and the module's id belong together");
        check(has(refusal([&]{loadModule(make("modules/other",card,&packed));}),"must lie in a folder of its own name"),"modules/ID/ is named as the module");
        check(loadModule(make("modules/example",card,&packed)).title=="Example room","and is read from there");
        check(has(refusal([&]{loadModule(make("no-map",swapped(card,"start.map=room","start.map=cellar"),&packed));}),"has no map \"cellar\" (maps/cellar.map)"),
            "a map that is not there is named");
        check(has(refusal([&]{loadModule(make("bad-name",swapped(card,"start.map=room","start.map=../room"),&packed));}),"not a name a module can give"),
            "a map is named by a name, never by a path");
        {const auto folder=make("no-sheet",card,&packed);fs::remove(folder/"tilesets"/"room-1.png");
         check(has(refusal([&]{loadModule(folder);}),"needs tilesets/room-1.png, which is not in the module"),"a sheet that is not there is named");}
        {const auto folder=make("bad-map",card,&packed);auto bad=packedMap;bad[21]=9;write(folder/"maps"/"room.map",bad);
         check(has(refusal([&]{loadModule(folder);}),"Map \"room\": The module's map is damaged"),"a damaged map is named");}

        // --- Battles on the maps: fights that wait at a place, and those that come by chance.
        {
            const Rules rules(module.ruleset,module.tables);
            auto game=rules.newGame(5);
            Traveller t(module);
            const auto go=[&](unsigned way){t.tick(way);while(t.walker().walking())t.tick(std::nullopt);return t.arrived();};
            check(go(3)&&!t.waits(),"without a game nothing waits");
            t.setGame(&game);
            check(go(3)&&t.waits()&&t.waits()->mark==7&&t.waits()->battle==1&&t.waits()->says==std::vector<int>{2},"a fight waits on its square");
            check(!go(1)||!t.waits(),"and on no other");
            t.goOn({"room",3,3,3,{}});
            check(go(3)&&t.waits()&&t.waits()->mark==7,"it is as wide as the table says");
            t.goOn({"room",5,2,3,{}});
            check(!t.address().fight&&go(3)&&t.walker().x()==6,"who waits for another fight is not there yet");
            Fights::win(game,7);Fights::win(game,7);
            check(game.fought==std::vector<int>{7}&&Fights::won(game,7)&&!Fights::won(game,12),"what is won is kept, once");
            t.goOn({"room",2,3,3,{}});
            check(go(3)&&!t.waits(),"and does not come again");
            t.goOn({"room",5,2,3,{}});
            check(!go(3)&&t.walker().blocked()&&t.walker().x()==5,"now somebody stands there and closes the square");
            const auto guard=t.address();
            check(guard.fight&&guard.fight->mark==12&&guard.fight->after==std::vector<int>{1}&&!guard.person,"and answers when the player asks");
            const auto with=t.render(320,240);
            Fights::win(game,12);
            check(with.rgba!=t.render(320,240).rgba,"they are seen until they are beaten");
            check(!t.address().fight&&go(3),"then the square is free");
            check(Fights(module.tables).all().size()==2,"what is not there in a new game is passed over");
            // What lies there may be a stone: a new one goes into the stock, once, and stays when that is full.
            Chest lies;lies.mark=77;lies.stone=1;
            auto full=game;
            for(auto& s:full.stock)if(s.kind<0)s={0,0};
            const auto many=[](const Game& g,int kind){return std::count_if(g.stock.begin(),g.stock.end(),[&](const Stone& s){return s.kind==kind;});};
            const auto had=many(game,1);
            check(has(openChest(full,rules,lies),"no room")&&!chestOpened(full,77),"a full stock takes no stone");
            check(has(openChest(game,rules,lies),"Found ")&&chestOpened(game,77)&&many(game,1)==had+1&&openChest(game,rules,lies)=="It is empty."&&many(game,1)==had+1,"a stone that lies there is taken once");
            // By chance: the danger grows, a battle comes, and a cheat keeps them away.
            check(rules.encounters()&&rules.encounters()->here(game,0,5,3)&&!rules.encounters()->here(game,1,5,3),"battles come on the map the table names");
            int squares=0;
            Met met;
            while(met.battle<0&&squares<500){met=rules.walked(game,0,5,3);++squares;}
            check(met.battle>=0&&squares>5,"a battle comes after some way");
            check(rules.fight(game,met)!=nullptr,"and can be fought");
            rules.encounters()->wake(game);
            check(rules.walked(game,0,5,3).battle<0,"after it the danger is gone");
            game.peace=true;
            for(int k=0;k<500;++k)check(rules.walked(game,0,5,3).battle<0,"with the cheat none comes");
            game.peace=false;
            for(auto& c:game.characters)c.hp=0;
            for(int k=0;k<500;++k)check(rules.walked(game,0,5,3).battle<0,"nor when nobody can fight");
        }

        // --- Walking: the module's own map, sheets and figure; the field's rules.
        {
            const auto walkerFigure=figureOfCharacter(module.tables,0);
            check(walkerFigure.name=="walker"&&walkerFigure.ticks==4&&walkerFigure.walk==std::vector<int>({1,0,2,0}),"a figure from the module's tables");
            check(walkerFigure.column(false,0)==0&&walkerFigure.column(true,0)==1&&walkerFigure.column(true,3)==1&&walkerFigure.column(true,4)==0&&
                  walkerFigure.column(true,8)==2&&walkerFigure.column(true,12)==0&&walkerFigure.column(true,16)==1,"which column of its sheet a walking figure shows");
            const auto place=[](FigureSheet::Cell c){return std::array<int,3>{c.x(),c.y(),c.mirrored};};
            check(place(FigureSheet::walking(1,0))==std::array<int,3>{1,1,0}&&place(FigureSheet::walking(0,1))==std::array<int,3>{51,51,0}&&
                  place(FigureSheet::walking(2,2))==std::array<int,3>{101,101,0}&&place(FigureSheet::walking(3,2))==std::array<int,3>{101,101,1}&&
                  place(FigureSheet::waits())==std::array<int,3>{1,151,0}&&place(FigureSheet::kneels())==std::array<int,3>{201,151,0}&&
                  place(FigureSheet::lies())==std::array<int,3>{1,251,0},"the cells of a sheet lie where Dimensions' own do");
            check(has(refusal([&]{figureOfCharacter(module.tables,2);}),"Character 2 of the module has no figure"),"a character without a figure is named");
            Walker walker(module);
            check(walker.x()==1&&walker.y()==3&&walker.facing()==3&&walker.pixelX()==48&&walker.pixelY()==112&&!walker.walking(),"the walker stands on the map's start");
            // A square in six steps, by the field's own way between two squares.
            constexpr int way[]{5,10,16,21,26,32};
            for(int step=0;step<6;++step){
                walker.tick(3u);
                check(walker.pixelX()==48+way[step]&&walker.pixelY()==112&&walker.walking()==(step<5),"the way from one square to the next");
            }
            check(walker.x()==2&&walker.y()==3&&walker.steps()==1,"one square walked");
            const auto go=[&](unsigned direction,int squares){for(int i=0;i<squares*walkSteps;++i)walker.tick(direction);};
            go(2,1);check(walker.x()==1&&walker.steps()==2,"and back");
            walker.tick(2u);
            check(walker.x()==1&&walker.facing()==2&&walker.blocked()&&!walker.walking()&&walker.steps()==2,"a wall stops the figure, which turns to it");
            for(int i=0;i<40;++i)walker.tick(2u);
            check(walker.x()==1&&walker.pixelX()==48&&walker.steps()==2,"however long the key is held");
            walker.tick(std::nullopt);check(!walker.blocked()&&walker.facing()==2,"it stays turned");
            go(3,9);check(walker.x()==6&&walker.y()==3&&walker.steps()==7,"along the row to the far wall and no further");
            go(2,5);go(0,2);check(walker.x()==1&&walker.y()==1,"round the block of walls");
            go(3,2);check(walker.x()==3&&walker.y()==1&&walker.facing()==3,"under the beam");
            // The view: 640 x 384 dots; the room is smaller and stands in its middle (192, 96).
            const auto view=walker.render(640,384);
            const auto dot=[&](int x,int y){const auto* p=&view.rgba[(std::size_t(y)*640+std::size_t(x))*4];return std::array<int,4>{p[0],p[1],p[2],p[3]};};
            check(view.width==640&&view.height==384&&dot(0,0)==std::array<int,4>{0,0,0,255}&&dot(639,383)==std::array<int,4>{0,0,0,255},"black where the map ends");
            check(dot(192+32+16,96+96+16)==std::array<int,4>{70,90,120,255}&&dot(192+64+16,96+96+16)==std::array<int,4>{90,110,140,255}&&
                  dot(192+16,96+16)==std::array<int,4>{120,120,120,255},"the map's own tiles, from its own sheet");
            check(dot(192+96+16,96+44)==std::array<int,4>{180,180,200,255},"the layer over the figures hides the figure's body");
            check(dot(192+96+16,96+28)==std::array<int,4>{30,85,45,255},"and the figure stands over the layer under it");
            check(dot(280+30,112+15)==std::array<int,4>{240,240,240,255}&&dot(280+17,112+15)==std::array<int,4>{30,85,45,255},"who looks to the right is the one who looks to the left, turned over");
            std::uint64_t print=1469598103934665603ull;
            for(const auto byte:view.rgba){print^=byte;print*=1099511628211ull;}
            check(print==17362362180227678411ull,"the whole view, dot for dot: "+std::to_string(print));
            go(1,1);
            check(walker.y()==1&&walker.blocked(),"the wall below the beam");
            {   // Before the layer over the figures: the next square says it of the upper part, and on the way there both squares must.
                const auto seen=[](const Walker& w,int x,int y){const auto v=w.render(640,384);const auto* p=&v.rgba[(std::size_t(y)*640+std::size_t(x))*4];return std::array<int,4>{p[0],p[1],p[2],p[3]};};
                const std::array<int,4> beam{180,180,200,255},body{60,170,90,255};
                Walker on(module);
                const auto along=[&](unsigned direction,int count){for(int i=0;i<count*walkSteps;++i)on.tick(direction);};
                along(2,1);along(0,2);along(3,2);
                for(int i=0;i<3;++i)on.tick(3u);
                check(on.walking()&&seen(on,192+on.pixelX()+4,96+39)==beam,"on the way the beam still covers the figure");
                for(int i=0;i<3;++i)on.tick(3u);
                check(on.x()==4&&on.y()==1&&seen(on,192+on.pixelX(),96+39)==std::array<int,4>{60,170,91,255}&&seen(on,192+on.pixelX(),96+54)==beam,"on the arrival tick its upper part lies before the beam in the active stride pose");
                on.tick(std::nullopt);
                check(seen(on,192+on.pixelX(),96+39)==body&&seen(on,192+on.pixelX(),96+54)==beam,"on the marked square its upper part lies before the beam, its lower part behind it");
                along(3,2);along(1,2);
                check(on.x()==6&&on.y()==3&&seen(on,192+on.pixelX(),96+120)==std::array<int,4>{240,255,255,255},"light on top is added to the figure, also where it lies in front of the rest");
            }
            {   // Walking animation parity with regular FFSeraph (field_control.cpp / field_motor.cpp):
                // continuous 30 Hz walk cycle with no tile-boundary jolt to standing, 1-tick arrival grace before idle,
                // phase reset on direction change, and wall-push behavior matching field_walk_tests.cpp.
                ModuleMap open;
                open.width=12;open.height=6;open.dots=32;open.sheets={"room-1"};
                open.layers.push_back(std::vector<std::uint16_t>(std::size_t(open.width*open.height),1));
                open.under=1;open.levels.resize(1);open.edges.resize(1);
                open.levels[0].walls.assign(std::size_t(open.width*open.height),ModuleMap::wallFree);
                for(int x=0;x<open.width;++x){open.levels[0].walls[std::size_t(x)]=ModuleMap::wallBlocked;open.levels[0].walls[std::size_t((open.height-1)*open.width+x)]=ModuleMap::wallBlocked;}
                for(int y=0;y<open.height;++y){open.levels[0].walls[std::size_t(y*open.width)]=ModuleMap::wallBlocked;open.levels[0].walls[std::size_t(y*open.width+open.width-1)]=ModuleMap::wallBlocked;}
                open.startX=1;open.startY=1;open.facing=3;
                // Encode column 0/1/2 directly in RGB so every rendered frame reports its exact sheet column.
                ImagePixels coded{FigureSheet::width,FigureSheet::height,std::vector<std::uint8_t>(std::size_t(FigureSheet::width*FigureSheet::height)*4,0)};
                for(int row=0;row<3;++row)for(int col=0;col<3;++col)for(int y=0;y<FigureSheet::cell;++y)for(int x=0;x<FigureSheet::cell;++x){
                    const auto p=(std::size_t(FigureSheet::first+FigureSheet::pitch*row+y)*std::size_t(FigureSheet::width)+std::size_t(FigureSheet::first+FigureSheet::pitch*col+x))*4;
                    coded.rgba[p]=std::uint8_t(10+col);coded.rgba[p+1]=std::uint8_t(20+row);coded.rgba[p+2]=200;coded.rgba[p+3]=255;
                }
                const auto drawnColumn=[](const Walker& w){
                    const auto v=w.render(640,384);
                    // Open map is 384x192, centered at (128, 96) in 640x384; sample inside the figure cell.
                    const int cx=128+w.pixelX(),cy=96+w.pixelY()-8;
                    const auto p=(std::size_t(cy)*std::size_t(v.width)+std::size_t(cx))*4;
                    check(v.rgba[p+2]==200,"figure pixel sampled");
                    return int(v.rgba[p])-10;
                };
                Walker w(fixture,open,walkerFigure);w.wear(walkerFigure,coded);
                check(drawnColumn(w)==0,"standing starts on column 0");
                // 48 ticks (8 continuous tiles right): must match regular FFSeraph's phase 1..48 with zero tile-boundary jolts.
                for(int t=1;t<=48;++t){
                    w.tick(3u);
                    const int expected=walkerFigure.walk[std::size_t((t/walkerFigure.ticks)%int(walkerFigure.walk.size()))];
                    check(drawnColumn(w)==expected,"continuous walk tick "+std::to_string(t)+" shows column "+std::to_string(expected));
                }
                check(w.x()==9&&w.y()==1&&!w.walking(),"walked 8 squares");
                // Arrival tick (tick 48 -> phase 0 -> col 1) stayed in walk pose; first idle tick returns to standing (0).
                w.tick(std::nullopt);
                check(drawnColumn(w)==0,"first idle tick returns to standing column 0");
                // Walk 3 tiles left (18 ticks -> arrival tick 18 is col 1), then turn down: phase resets to start fresh 3-tick stride.
                for(int t=1;t<=18;++t)w.tick(2u);
                check(w.x()==6&&!w.walking()&&drawnColumn(w)==1,"tile 3 arrival tick keeps active stride without jolting to 0");
                for(int t=1;t<=16;++t){
                    w.tick(1u);
                    const int expected=walkerFigure.walk[std::size_t((t/walkerFigure.ticks)%int(walkerFigure.walk.size()))];
                    check(drawnColumn(w)==expected,"direction change resets walk phase at tick "+std::to_string(t));
                }
                // Walk right into the far wall (x=10) and keep holding right: continues walking-in-place like regular FFSeraph.
                w.place(9,2,3);
                for(int t=1;t<=6;++t)w.tick(3u);
                check(w.x()==10&&!w.walking()&&drawnColumn(w)==0,"arrived next to wall");
                for(int t=7;t<=22;++t){
                    w.tick(3u);
                    const int expected=walkerFigure.walk[std::size_t((t/walkerFigure.ticks)%int(walkerFigure.walk.size()))];
                    check(w.blocked()&&w.x()==10&&drawnColumn(w)==expected,"pushing already-faced wall keeps walking animation at tick "+std::to_string(t));
                }
                // Turning into a different blocked wall (bottom wall at y=4 -> pressing down while at y=4) switches to stationary idle.
                w.place(10,4,3);
                for(int t=1;t<=6;++t)w.tick(3u); // idle against right wall (was not walking before hitting it)
                check(w.blocked()&&drawnColumn(w)==0,"pushing wall from idle stays idle");
                w.place(9,4,3);
                for(int t=1;t<=8;++t)w.tick(3u); // walking into right wall
                check(drawnColumn(w)==2,"walking into right wall is animating");
                w.tick(1u); // press down into blocked bottom wall (different direction)
                check(w.blocked()&&w.facing()==1&&drawnColumn(w)==0,"blocked turn to another wall issues stationary idle face");
                w.tick(1u);
                check(w.blocked()&&drawnColumn(w)==0,"holding blocked turned direction stays idle");
            }
            {   // Who does not fit a cell has the sheet with every measure twice as large; the figure in it is shown just the same.
                const auto one=decodePngPortable(Bytes::load(fixture/"figures"/"walker.png"));
                std::vector<std::uint8_t> two(std::size_t(512*1024)*4);
                for(int row=0;row<10;++row)for(int column=0;column<5;++column)for(int y=0;y<48;++y){
                    const auto from=(std::size_t(1+50*row+y)*256+std::size_t(1+50*column))*4,to=(std::size_t(2+100*row+48+y)*512+std::size_t(2+100*column+24))*4;
                    std::copy_n(one.rgba.begin()+std::ptrdiff_t(from),48*4,two.begin()+std::ptrdiff_t(to));
                }
                const auto larger=make("larger",card,&packed);write(larger/"figures"/"walker.png",png(512,1024,two));
                const auto twice=loadModule(larger);Walker first(module),second(twice);
                for(const unsigned way:{3u,3u,2u,0u,0u,3u,3u,3u,1u})for(int i=0;i<walkSteps;++i){
                    first.tick(way);second.tick(way);
                    check(first.render(640,384).rgba==second.render(640,384).rgba,"a figure on the sheet with more room is shown as on the small one");
                }
                write(larger/"figures"/"walker.png",png(512,512,std::vector<std::uint8_t>(std::size_t(512*512)*4)));
                check(has(refusal([&]{Walker w(twice);}),"figures/walker.png is 512 x 512 dots"),"a sheet of another size is refused");
            }
            const auto small=walker.render(96,64); // a view smaller than the room follows the figure and stops at the edges
            check(small.width==96&&small.height==64,"a small view");
            auto bare=module;bare.start.reset();
            check(has(refusal([&]{Walker w(bare);}),"names no map to begin on"),"a module without a first map cannot be walked");
            const auto noFigure=make("no-figure",card,&packed);fs::remove(noFigure/"figures"/"walker.png");
            check(has(refusal([&]{Walker w(loadModule(noFigure));}),"has no figures/walker.png"),"a figure's sheet that is not there is named");
            const auto badSheet=make("bad-sheet",card,&packed);write(badSheet/"tilesets"/"room-1.png",std::string("not a picture"));
            check(has(refusal([&]{Walker w(loadModule(badSheet));}),"tilesets/room-1.png is not a picture"),"a sheet that is no picture is named");
        }

        fs::remove_all(root);

        // --- The rules: the providers of the ruleset put together, and what a character is worth by them.
        {
            const Rules rules(module.ruleset,module.tables);
            for(const auto& p:providers())check(hasProvider(p.slot,p.name)==p.built,"providers.def says built of "+std::string(p.name)+" as the code has it");
            const auto& waiting=rules.waiting();
            const auto waits=[&](const char* name){return std::find(waiting.begin(),waiting.end(),name)!=waiting.end();};
            check(!waits("ff7-battle")&&!waits("ff7-atb")&&!waits("ff7-ai")&&rules.actions()&&!waits("ff7-levels")&&!waits("ff7-equipment")&&!waits("ff7-materia")&&!waits("mp")&&!waits("ff7-use"),"which providers have their code");
            const auto& values=rules.values();
            check(values.size()==14&&values.find("strength")==0&&values.find("hp")==6&&values[std::size_t(values.find("attack"))].plus==0&&values.find("cover")==13&&
                  values[6].holds==Holds::hp&&values[6].atRest==10&&values.find("gil")<0,"the values the providers bring, by name");
            check(rules.levels()&&rules.levels()->topLevel()==99&&rules.equipment()&&rules.equipment()->places().size()==3&&
                  rules.equipment()->places()[2].mayBeEmpty&&rules.sockets()&&rules.sockets()->most()==16&&rules.stones(),"the doors they offer");
            // The module's own look: its one row, and the pictures it names as FFSeraph reads them.
            {const auto* look=rules.look();
             check(look&&look->name=="Example look"&&look->frame=="frame"&&look->corner==3&&look->inset==2&&look->hand=="pointer"&&
                   look->corners[0]==Ink{20,90,60}&&look->corners[3]==Ink{50,10,70}&&look->ink==Ink{240,240,220}&&look->heading==Ink{250,200,90}&&!look->shadow&&!waits("ff7-look")&&
                   look->sounds.size()==6&&look->sounds[2]==std::make_pair(std::string("refused"),std::string("refused")),
                 "the look of the module's table");
             const auto frame=decodePngPortable(Bytes::load(module.folder/"icons"/(look->frame+".png"))),hand=decodePngPortable(Bytes::load(module.folder/"icons"/(look->hand+".png")));
             check(frame.width==2*look->corner+1&&frame.height==frame.width&&frame.rgba[3]==0&&frame.rgba[4*1+3]==255&&hand.width==8&&hand.height==7,
                 "its frame is a corner, a line and a corner, and its hand is there");
             auto other=module.ruleset;
             for(auto& c:other.chosen)if(c.first=="look")c.second="ffseraph";
             check(!Rules(other,module.tables).look(),"FFSeraph's own look is none of the module's");}
            const auto blank=rules.blank();
            check(blank.own.size()==14&&blank.added.size()==14&&blank.worn==std::vector<int>({-1,-1,-1})&&blank.stones.size()==16&&blank.stones[0].kind==-1,
                "a character of the sizes the rules ask for");
            check(has(refusal([&]{rules.worth(blank);}),"wears number -1 as weapon"),"a character without a weapon is refused by name");
            check(has(refusal([&]{Character other;rules.worth(other);}),"not made for these rules"),"and one of another shape");
            {auto bare=module.ruleset;
             bare.chosen.erase(std::remove_if(bare.chosen.begin(),bare.chosen.end(),[](const auto& c){return c.first=="growth";}),bare.chosen.end());
             check(has(refusal([&]{Rules r(bare,module.tables);}),"ff7-equipment needs the value \"strength\", which no provider of the ruleset brings"),
                 "a value that nobody brings is named");}
            // Sockets as the weapon and the armour of the module's tables have them.
            {auto c=blank;c.worn={0,0,-1};
             const auto& w=module.tables.table("weapons").column("slots",ColumnKind::list);
             const auto& a=module.tables.table("armour").column("slots",ColumnKind::list);
             std::size_t there=0;
             for(std::size_t k=0;k<8;++k)there+=(w.listValue(0,k)!=0)+(a.listValue(0,k)!=0);
             const auto sockets=rules.sockets()->sockets(c);
             check(sockets.size()==there&&there>0,"a socket for each slot that is there");
             bool pairs=false;
             for(std::size_t i=0;i<sockets.size();++i)if(const int p=sockets[i].second.partner;p>=0){
                 pairs=true;
                 check(std::size_t(p)<sockets.size()&&sockets[std::size_t(p)].second.partner==int(i)&&sockets[std::size_t(p)].second.place==sockets[i].second.place&&
                       (sockets[std::size_t(p)].first^sockets[i].first)==1,"a pair is two sockets side by side that name each other");
             }
             check(pairs,"the made-up weapon has a pair");}
            // Case for case what FFSentinel's reference rules give on these tables.
            const auto equal=equalToVectors(rules,text(argv[2]));
            const auto cases=[&](const char* rule){const auto at=equal.find(rule);return at==equal.end()?0:at->second;};
            check(cases("ff7-levels experience")==297&&cases("ff7-levels level")==99&&cases("ff7-levels after")==900&&cases("ff7-equipment worth")==300&&
                  cases("ff7-materia worth")==150&&cases("ff7-materia ap")==150&&cases("ff7-levels start")==3&&cases("ff7-equipment start")==3&&
                  cases("ff7-materia start")==3&&cases("ff7-materia begins")==3&&cases("items bag")==300&&cases("ff7-materia stock")==1&&
                  cases("ff7-levels join")==90&&cases("mp pay")==100&&cases("ff7-use start")==3&&cases("ff7-use offers")==1&&cases("ff7-use casts")==1&&
                  cases("ff7-use item")==300&&cases("ff7-use cast")==300,"every vector of the reference rules is met");
            // What the rules refuse by name.
            {auto c=blank;c.worn={0,0,-1};c.stones[3].kind=96;
             check(has(refusal([&]{rules.worth(c);}),"carries Materia number 96, and the module has 96"),"a Materia that is not there is named");
             c.stones[3].kind=-1;Choices choices;choices.magicOrder=6;
             check(has(refusal([&]{rules.worth(c,choices);}),"no order number 6"),"and an order of the magic menu that is not there");}
            {auto bare=module.ruleset;
             bare.chosen.erase(std::remove_if(bare.chosen.begin(),bare.chosen.end(),[](const auto& c){return c.first=="equipment";}),bare.chosen.end());
             check(has(refusal([&]{Rules r(bare,module.tables);}),"needs the value \"attack\"")||has(refusal([&]{Rules r(bare,module.tables);}),"needs the door sockets"),
                 "Materia without anything that carries it is refused by name");}
        }

        // --- A game: the party, the bag, the stock, and what the rules let be changed.
        {
            const Rules rules(module.ruleset,module.tables);
            const auto fresh=rules.newGame();
            check(fresh.characters[0].level==rules.begin(0).level&&fresh.known==std::vector<bool>({true,true,false})&&fresh.characters[1].hp==rules.worth(fresh,1).values[6]&&
                  rules.newGame(7).characters[0].experience==fresh.characters[0].experience,"the first of the party is as recorded, the second joins, the third is not known");
            check(fresh.characters.size()==3&&fresh.party==std::vector<int>({0,1,-1})&&fresh.bag.size()==72&&rules.bag()->places()==72&&
                  fresh.bag[0].number==0&&fresh.bag[0].count==3&&fresh.bag[2].number<0&&fresh.bag[3].number==258&&fresh.bag[3].count==9&&
                  fresh.stock.size()==200&&rules.stones()->stock()==200&&fresh.stock[1].kind==14&&fresh.stock[1].points==700&&fresh.stock[3].kind<0,
                "a new game: everybody as they join, the party of the card, the bag and the stock of the tables");
            check(rules.bag()->kinds().size()==4&&rules.bag()->number("armour",2)==258&&rules.bag()->number("armour",8)==-1&&rules.bag()->number("figures",0)==-1&&
                  rules.bag()->kindOf(300)->table=="accessories"&&!rules.bag()->kindOf(200)&&rules.bag()->kindOf(258)->most==9,"the bag's numbers are the module's own");
            // How many there are of each thing and of each kind of stone, wherever they are.
            const auto census=[&](const Game& game){
                std::map<int,int> things,stones;
                for(const auto& place:game.bag)if(place.number>=0)things[place.number]+=place.count;
                for(const auto& c:game.characters){
                    for(std::size_t place=0;place<c.worn.size();++place)if(c.worn[place]>=0)++things[rules.bag()->number(rules.equipment()->places()[place].table,c.worn[place])];
                    for(const auto& stone:c.stones)if(stone.kind>=0)++stones[stone.kind];
                }
                for(const auto& stone:game.stock)if(stone.kind>=0)++stones[stone.kind];
                return std::make_pair(things,stones);
            };
            auto game=fresh;
            const auto before=census(game);
            // Wearing: only what the character may wear and the bag holds; what was worn goes back.
            const int worn=game.characters[0].worn[0];
            check(has(rules.wear(game,0,0,-1),"Something must be worn")&&rules.wear(game,0,0,worn).empty()&&census(game)==before,"a weapon cannot be left out");
            int refused=0,done=0;
            for(std::size_t place=0;place<3;++place)for(int row=-1;row<int(rules.equipment()->count(place));++row){
                const bool may=rules.equipment()->mayWear(0,place,row),same=row==game.characters[0].worn[place];
                const bool held=row<0||rules.bag()->count(game,rules.bag()->number(rules.equipment()->places()[place].table,row))>0;
                const auto said=rules.wear(game,0,place,row);
                check(said.empty()==(same||(may&&held)),"worn exactly when the rules allow it and the bag holds it");
                check(said.empty()?game.characters[0].worn[place]==row:game.characters[0].worn[place]!=row,"and otherwise nothing changes");
                said.empty()?++done:++refused;
                check(census(game)==before,"nothing is lost or made by changing what is worn");
            }
            check(done>3&&refused>10,"some were worn and many refused");
            // The cheat: everything the tables name.
            const auto added=rules.everything(game);
            check(added.first>40&&added.second>80&&rules.everything(game)==std::make_pair(0,0),"the cheat fills the bag and the stock once");
            {auto things=census(game).first;
             for(const auto& kind:rules.bag()->kinds())for(int row=0;row<kind.many;++row)
                 check(things[kind.first+row]==(rules.name(kind.table,row).empty()?0:kind.most),"with what is worn, as many of each named thing as the bag holds");}
            // Stones: in and out of a socket, through the stock.
            const auto full=census(game);
            const auto sockets=rules.sockets()->sockets(game.characters[0]);
            check(!sockets.empty(),"the first character has a socket");
            const auto socket=std::size_t(sockets[0].first);
            const auto held=game.characters[0].stones[socket],lying=game.stock[1];
            check(rules.put(game,0,socket,1).empty()&&game.characters[0].stones[socket].kind==lying.kind&&game.characters[0].stones[socket].points==lying.points&&
                  game.stock[1].kind==held.kind&&census(game)==full,"a stone of the stock changes places with the one in the socket");
            check(rules.put(game,0,socket,-1).empty()&&game.characters[0].stones[socket].kind<0&&census(game)==full,"and is taken out into the stock");
            {std::size_t none=0;
             std::vector<bool> there(16,false);
             for(const auto& s:sockets)there[std::size_t(s.first)]=true;
             while(none<16&&there[none])++none;
             if(none<16)check(has(rules.put(game,0,none,1),"no socket"),"nothing is put where no socket is");}
        }

        // --- Using things and casting spells: what the rules say to the game.
        {
            const Rules rules(module.ruleset,module.tables);
            auto game=rules.newGame();
            const int most=rules.worth(game,1).values[6],mostMp=rules.worth(game,1).values[7];
            check(has(rules.use(game,1,0),"holds none")&&has(rules.use(game,129,0),"cannot be used")&&rules.bag()->count(game,129)==1,"what the bag has not got, and what is no item");
            check(rules.bag()->add(game,2,1)==1&&has(rules.use(game,2,0),"cannot be used"),"what the module's table keeps for battle");
            check(has(rules.use(game,0,2),"would do nothing")&&rules.bag()->count(game,0)==3,"nobody stands there");
            game.characters[1].hp=0;
            check(has(rules.use(game,0,1),"would do nothing"),"who is down is not healed");
            const Spell cure{0,10,0,1,0,0,0,0},life{7,20,0,0,0,0,0,0},fire{0x1B,4,0,1,0,0,0,0};
            auto& caster=game.characters[0];
            caster.mp=9;
            check(has(rules.cast(game,0,cure,0,0,false),"not enough MP"),"a spell must be paid");
            caster.mp=rules.worth(game,0).values[7];caster.hp=10;
            const int had=caster.mp;
            check(has(rules.cast(game,0,fire,0x1B,0,false),"battle only")&&has(rules.cast(game,0,life,7,1,true),"on everybody")&&has(rules.cast(game,1,cure,0,0,false),"is down")&&
                  has(rules.cast(game,0,cure,0,1,false),"would do nothing")&&caster.mp==had,"what cannot be cast costs nothing");
            const auto w=rules.worth(game,0);
            const int base=6*(caster.level+w.values[std::size_t(rules.values().find("magic_attack"))])+110;
            check(rules.cast(game,0,cure,0,0,false).empty()&&caster.hp==std::min(w.values[6],10+base)&&caster.mp==had-10,"a cure, by level and magic attack");
            caster.mp=had;
            if(had>=20)check(rules.cast(game,0,life,7,1,false).empty()&&game.characters[1].hp==most/4,"life gives a quarter");
            game.characters[1].hp=1;caster.hp=1;caster.mp=had;
            check(rules.cast(game,0,cure,0,1,true).empty()&&game.characters[1].hp==std::min(most,1+base*2/3)&&caster.hp==std::min(w.values[6],1+base*2/3)&&caster.mp==had-10,"two thirds of it for everybody, paid once");
            check(game.characters[1].mp<=mostMp,"nobody has more than the most");
        }

        // --- The menu: the card's pages, and the two cheats as the card allows them.
        {
            using Key=Menu::Key;
            Menu menu(module);
            const auto first=menu.screen();
            check(menu.page().empty()&&first.left.size()==11&&first.left[0].heading&&first.left[0].text=="Example room"&&first.left[1].text=="Items"&&first.left[1].chosen&&
                  first.left[3].text=="Materia"&&first.left[10].text=="Cheats"&&first.right.size()==5&&has(first.right[1].text,"First")&&has(first.right[3].text,"-"),
                "the first page: the pages the card names, in its order, and the party");
            const auto to=[&](const std::string& page){
                while(!menu.page().empty()||menu.listOpen()||menu.choosing())menu.press(Key::back);
                for(int k=0;k<12&&menu.screen().left[menu.cursor()+1].text!=page;++k)menu.press(Key::down);
                menu.press(Key::ok);
                if(menu.choosing())menu.press(Key::ok); // whose page: the one the hand stands on
            };
            to("Save");
            check(menu.page().empty()&&has(menu.screen().note,"\"Save\" is not built yet")&&menu.event()==Menu::Event::refused,"a page without its code says so, and sounds so");
            // Items: only what the module's table lets be used here, for whom, and one of it gone each time.
            to("Items");
            check(menu.page()=="items"&&menu.event()==Menu::Event::ok&&menu.screen().left.size()==5&&!menu.screen().left[1].dim&&menu.screen().left[2].dim,"the bag, and what of it can be used");
            menu.press(Key::down);
            check(menu.event()==Menu::Event::move,"the hand's move is told");
            menu.press(Key::ok);
            check(!menu.listOpen()&&has(menu.screen().note,"cannot be used here")&&menu.event()==Menu::Event::refused,"a weapon is not used");
            menu.press(Key::up);menu.press(Key::ok);
            check(menu.listOpen()&&!menu.everybody()&&menu.offered()==std::vector<int>({0,1})&&menu.screen().right.size()==3&&has(menu.screen().right[1].text,"HP"),"an item asks for whom");
            {auto& c=menu.game().characters[0];
             const int most=menu.rules().worth(menu.game(),0).values[6];
             check(most>250,"the first character has HP to lose");
             c.hp=most-150;
             menu.press(Key::ok);
             check(c.hp==most-50&&menu.game().bag[0].count==2&&menu.listOpen()&&menu.event()==Menu::Event::used,"it heals, one is gone, and the list stays open");
             menu.press(Key::ok);
             check(c.hp==most&&menu.game().bag[0].count==1,"never above the most");
             menu.press(Key::ok);
             check(menu.game().bag[0].count==1&&has(menu.screen().note,"would do nothing")&&menu.event()==Menu::Event::refused,"what would do nothing is not used up");
             c.hp=1;menu.press(Key::ok);
             check(menu.game().bag[0].number<0&&!menu.listOpen()&&has(menu.screen().note,"the last"),"the last one closes the list");}
            menu.press(Key::back);
            check(menu.event()==Menu::Event::back,"back is told");
            // Magic: the spells the character's stones bring, cast here or refused by name.
            to("Magic");
            check(menu.page()=="magic"&&menu.character()==0&&menu.spells().size()+4==menu.screen().left.size()+std::size_t(menu.spells().empty()?0:1)&&has(menu.screen().left[1].text,"MP"),"the spells of the first of the party");
            for(std::size_t i=0;i<menu.spells().size();++i){
                const auto known=menu.spells()[menu.cursor()];
                menu.press(Key::ok);
                check(menu.listOpen()==menu.rules().uses()->casts(known.row),"exactly the spells of the menu ask for whom");
                if(menu.listOpen()){
                    menu.press(Key::order);
                    check(menu.everybody()==(known.spell.all&&menu.rules().uses()->spreads(known.row)),"it is spread when something lets it");
                    menu.press(Key::back);
                }
                menu.press(Key::down);
            }
            to("Status");
            check(menu.page()=="status"&&menu.character()==0&&has(menu.screen().left[0].text,"(1 of 2)")&&!menu.screen().right.empty(),"the status of the first of the party");
            menu.press(Key::next);
            check(menu.character()==1,"and of the next");
            // Equipment: the list offers what the bag holds for this character, and shows what it would do.
            to("Cheats");
            check(menu.page()=="cheats"&&menu.screen().left.size()==10,"both cheats are offered, and what goes with the first");
            menu.press(Key::ok);
            menu.press(Key::down);menu.press(Key::ok);
            {const auto w=menu.rules().worth(menu.game(),1);
             check(has(menu.screen().note,"halved")&&menu.game().characters[1].hp==w.hp&&w.hp<w.values[6],"the party can be hurt to try healing");}
            menu.press(Key::up);menu.press(Key::ok);
            check(has(menu.screen().note,"Added: ")&&menu.rules().bag()->count(menu.game(),0)==99,"the cheat everything, from the menu");
            to("Equipment");
            const auto who=std::size_t(menu.character());
            menu.press(Key::ok);
            check(menu.page()=="equipment"&&menu.listOpen()&&!menu.offered().empty(),"the list of the bag for the weapon");
            for(const int row:menu.offered())check(menu.rules().equipment()->mayWear(int(who),0,row)&&row!=menu.game().characters[who].worn[0],"only what this character can wear, and not what is worn");
            {const auto shown=menu.screen();
             bool with=false;
             for(const auto& line:shown.left)with|=line.heading&&has(line.text,"With ");
             check(with&&shown.right.size()==menu.offered().size()+1&&shown.right[1].chosen,"what the chosen thing would do is shown beside the list");}
            menu.press(Key::down);
            const int taken=menu.offered()[menu.cursor()];
            menu.press(Key::ok);
            check(!menu.listOpen()&&menu.game().characters[who].worn[0]==taken,"the chosen one is worn");
            menu.press(Key::down);menu.press(Key::down);menu.press(Key::ok);
            check(menu.listOpen(),"the accessory's list");
            menu.press(Key::back);
            check(!menu.listOpen()&&menu.page()=="equipment","back closes the list first");
            // Materia: from the stock into a socket, and its level with the cheat.
            to("Materia");
            const auto sockets=menu.rules().sockets()->sockets(menu.game().characters[who]);
            check(menu.page()=="materia"&&!sockets.empty(),"the page of the stones");
            const auto socket=std::size_t(sockets[0].first);
            menu.press(Key::ok);
            check(menu.listOpen(),"the stock is listed");
            while(menu.offered()[menu.cursor()]<0||menu.rules().stones()->levels(menu.game().stock[std::size_t(menu.offered()[menu.cursor()])].kind)<3)menu.press(Key::down);
            const int place=menu.offered()[menu.cursor()],kind=menu.game().stock[std::size_t(place)].kind;
            menu.press(Key::ok);
            check(!menu.listOpen()&&menu.game().characters[who].stones[socket].kind==kind,"a stone of the stock is put in");
            menu.press(Key::more);
            check(menu.rules().stones()->level(kind,menu.game().characters[who].stones[socket].points)==2,"with the cheat its level is set by hand");
            // Order: with the cheat, anybody.
            to("Order");
            menu.press(Key::down);menu.press(Key::down);menu.press(Key::ok);
            check(menu.page()=="order"&&menu.listOpen()&&menu.offered()==std::vector<int>({0,1,2}),"the third place can take anybody");
            menu.press(Key::ok);
            check(menu.game().party==std::vector<int>({-1,1,0}),"who stands elsewhere changes places");
            // Somebody new joins with a level of their own, once.
            {check(!menu.game().known[2],"the third is not known yet");
             menu.press(Key::ok);
             check(menu.offered()==std::vector<int>({1,2,-1}),"anybody else, or nobody");
             menu.press(Key::down);menu.press(Key::ok);
             const auto& c=menu.game().characters[2];
             const auto w=menu.rules().worth(menu.game(),2);
             check(menu.game().known[2]&&c.level>6&&has(menu.screen().note,"joins at level "+std::to_string(c.level))&&c.hp==w.values[6]&&c.mp==w.values[7],"who joins is brought to a level, with full HP and MP");
             auto again=menu.game();
             check(!menu.rules().join(again,2)&&again.characters[2].experience==c.experience,"and only once");}
            // Limit: a level is set after a question, and the gauge is empty then.
            to("Limit");
            {const auto person=std::size_t(menu.character());
             const auto& limits=menu.game().characters[person].limits;
             const auto* door=menu.rules().limit();
             check(menu.page()=="limit"&&door&&menu.breaks(1).size()==1&&menu.breaks(2).empty(),"the first break is known, none of the second level");
             menu.press(Key::down);menu.press(Key::ok);
             check(!menu.listOpen()&&menu.event()==Menu::Event::refused&&has(menu.screen().note,"No limit break"),"a level without a break cannot be set");
             menu.press(Key::more);
             check(menu.breaks(2).size()==1&&door->knows(menu.game().characters[person],2,0),"with the cheat the next break is learned");
             menu.press(Key::ok);
             check(menu.listOpen()&&menu.offered()==std::vector<int>({2,-1}),"it is asked whether the level shall be set");
             menu.press(Key::down);menu.press(Key::ok);
             check(!menu.listOpen()&&limits.level==1,"leaving it changes nothing");
             menu.press(Key::ok);menu.press(Key::ok);
             check(limits.level==2&&limits.gauge==0&&menu.event()==Menu::Event::worn,"the level is set, the gauge is empty");
             menu.press(Key::less);
             check(menu.breaks(2).empty(),"and with the cheat a break is forgotten");}
            // The cheats of limits, gil and shops.
            const auto cheat=[&](Menu::Cheat which){
                to("Cheats");
                const auto offered=menu.cheats();
                const auto at=std::find(offered.begin(),offered.end(),which);
                check(at!=offered.end()&&menu.stand(std::size_t(at-offered.begin())),"the cheat is offered");
                menu.press(Key::ok);
            };
            cheat(Menu::Cheat::limits);
            for(const auto& c:menu.game().characters){
                check(c.limits.gauge==255,"every gauge is full");
                for(int level=1;level<=4;++level)for(int place=0;place<3;++place)
                    check(menu.rules().limit()->knows(c,level,place)==(menu.rules().limit()->at(c.row,level,place)>=0),"every break is known");
            }
            {auto battle=menu.game().characters[0];
             battle.limits.gauge=0;battle.limits.level=1;
             menu.rules().limit()->struck(battle,1,100000);
             check(battle.limits.gauge==0,"a scratch does not fill the gauge");
             menu.rules().limit()->struck(battle,1000,1000);
             check(battle.limits.gauge>0,"a blow does");}
            check(menu.game().gil==1234,"a new game's gil is the table's");
            {Menu shopper(module);
             check(!shopper.openShop(999)&&shopper.openShop(1)&&shopper.page()=="shop"&&shopper.shopping().bar==0,"a script opens a shop");
             auto& purse=shopper.game();
             purse.gil=100000;
             const auto wares=shopper.wares();
             check(!wares.empty()&&wares.size()==shopper.rules().shops()->goods(1).size(),"it offers what the table says");
             shopper.press(Key::ok);
             check(shopper.shopping().bar==-1&&shopper.cursor()==0,"Buy leads into the list");
             for(std::size_t k=0;k<wares.size();++k){
                 shopper.stand(k);
                 purse.gil=100000;
                 const auto price=shopper.warePrice(wares[k]);
                 const auto stones=[&]{return std::count_if(purse.stock.begin(),purse.stock.end(),[](const Stone& stone){return stone.kind>=0;});};
                 const long long before=wares[k].good.stone?(long long)stones():shopper.rules().bag()->count(purse,wares[k].good.number);
                 const int most=shopper.rules().shops()->most(purse,wares[k].good);
                 shopper.press(Key::ok);
                 check(shopper.shopping().asking==(most>0),"it is asked how many when some can be bought");
                 if(!shopper.shopping().asking)continue;
                 shopper.press(Key::right);shopper.press(Key::up);shopper.press(Key::left);
                 const int many=shopper.shopping().quantity;
                 check(many>=1&&many<=most&&(!wares[k].good.stone||many==1),"never more than there can be");
                 shopper.press(Key::ok);
                 check(!shopper.shopping().asking&&purse.gil==100000-price*many&&(wares[k].good.stone?(long long)stones():shopper.rules().bag()->count(purse,wares[k].good.number))==before+many,"bought and paid");
             }
             purse.gil=0;shopper.stand(0);
             if(shopper.warePrice(wares[0])>0){shopper.press(Key::ok);check(!shopper.shopping().asking&&has(shopper.screen().note,"not enough gil"),"nothing without gil");}
             shopper.press(Key::order);
             check(shopper.shopping().selling,"to the selling side");
             int sold=0;
             for(int k=0;k<200&&!shopper.wares().empty();++k){
                 const auto left=shopper.wares();
                 std::size_t at=0;
                 while(at<left.size()&&shopper.warePrice(left[at])<0)++at;
                 if(at==left.size())break;
                 shopper.stand(at);
                 const auto gil=purse.gil;const auto each=shopper.warePrice(left[at]);
                 shopper.press(Key::ok);
                 for(int more=0;more<12;++more)shopper.press(Key::up);
                 check(shopper.shopping().quantity==left[at].count,"all of them at once");
                 shopper.press(Key::ok);
                 check(purse.gil==gil+each*left[at].count,"paid for");
                 ++sold;
             }
             check(sold>2,"things and stones are sold");
             std::uint32_t throwKey=5;
             bool open=true;
             for(int k=0;k<4000;++k){
                 throwKey=throwKey*1664525u+1013904223u;
                 open=shopper.press(Key((throwKey>>24)%11));
                 if(k%20==0)check(!shopper.screen().left.empty(),"the shop has something to show");
                 if(!open||shopper.page()!="shop"){shopper.openShop((throwKey>>8)%5);purse.gil=std::min<std::uint32_t>(purse.gil+5000,60000);}
             }
             while(shopper.page()=="shop"&&open)open=shopper.press(Key::back);
             check(!open,"and leaving it leaves the menu");}
            cheat(Menu::Cheat::gil);
            check(menu.game().gil>=9999999,"the purse is full");
            cheat(Menu::Cheat::shops);
            check(menu.page()=="shops"&&menu.screen().left.size()==6,"every shop of the game is listed");
            menu.press(Key::down);menu.press(Key::ok);
            check(menu.page()=="shop"&&menu.shopping().shop==1,"and can be opened");
            menu.press(Key::back);
            check(menu.page()=="shops"&&menu.cursor()==1,"leaving it leads back to the list");
            menu.press(Key::back);
            check(menu.page()=="cheats","and from there to the cheats");
            // Whatever the keys do, the rules take the game, and nothing is lost.
            const auto count=[&]{
                long long things=0,stones=0;
                for(const auto& p:menu.game().bag)if(p.number>=0)things+=p.count;
                for(const auto& c:menu.game().characters){
                    for(const int row:c.worn)things+=row>=0;
                    for(const auto& stone:c.stones)stones+=stone.kind>=0;
                }
                for(const auto& stone:menu.game().stock)stones+=stone.kind>=0;
                return std::make_pair(things,stones);
            };
            auto all=count();
            int usedUp=0;
            std::uint32_t dice=4711;
            for(int k=0;k<6000;++k){
                dice=dice*1664525u+1013904223u;
                auto key=Key((dice>>24)%9);
                if(key==Key::back&&(dice>>8)%3)key=Key::ok;
                if(key==Key::ok&&menu.page()=="cheats")key=Key::back; // the cheat makes things: that is what it is for
                if(key==Key::ok&&menu.page()=="items"&&!menu.listOpen()) // to something that can be used, or the keys hardly ever meet one
                    for(int n=0;n<100&&menu.screen().left[menu.cursor()+1].dim;++n)menu.press(Key::down);
                const bool using_=menu.page()=="items"&&menu.listOpen();
                if(!menu.press(key))menu.press(Key::ok);
                else if(using_&&menu.event()==Menu::Event::used){--all.first;++usedUp;}
                if(k%40==0){
                    for(auto& c:menu.game().characters)c.hp=std::max(1,c.hp/2); // so that there is something to heal
                    const auto shown=menu.screen();
                    check(!shown.left.empty()&&!shown.keys.empty(),"every page has something to show");
                    for(const auto& line:shown.left)check(!has(line.text,"rules refuse"),"the rules take what the menu puts together");
                    check(count()==all,"nothing is lost or made in the menu");
                    for(const int who:menu.game().party)check(who<int(menu.game().characters.size()),"the party is of the module's characters");
                }
            }
            check(usedUp>10,"things were used on the way: "+std::to_string(usedUp));
            // A module whose rules have no code here still has its menu: nothing to wear or to put in, and no fault.
            {auto bare=module;
             for(auto& c:bare.ruleset.chosen)if(c.first!="menus")c.second="planned-elsewhere";
             Menu empty(bare);
             check(empty.rules().look()==nullptr&&!empty.rules().equipment()&&!empty.rules().bag(),"rules without code offer nothing");
             std::uint32_t throwDice=99;
             for(int k=0;k<3000;++k){
                 throwDice=throwDice*1664525u+1013904223u;
                 if(!empty.press(Key((throwDice>>24)%9)))empty.press(Key::ok);
                 if(k%25==0)check(!empty.screen().left.empty(),"every page of such a module has something to show");
             }}
            // Without the cheats: the party as it is, no level by hand, nobody from outside.
            auto plain=module;
            plain.ruleset.cheats.clear();
            Menu quiet(plain);
            const auto go=[&](const std::string& page){
                while(!quiet.page().empty()||quiet.listOpen()||quiet.choosing())quiet.press(Key::back);
                for(int k=0;k<12&&quiet.screen().left[quiet.cursor()+1].text!=page;++k)quiet.press(Key::down);
                quiet.press(Key::ok);
                if(quiet.choosing())quiet.press(Key::ok);
            };
            go("Cheats");
            check(quiet.page()=="cheats"&&has(quiet.screen().left[1].text,"no cheat"),"a module without cheats offers none");
            quiet.press(Key::ok);
            check(quiet.rules().bag()->count(quiet.game(),0)==3,"and gives nothing");
            go("Order");
            quiet.press(Key::ok);
            check(quiet.offered()==std::vector<int>({1}),"the party can only change places among itself");
            quiet.press(Key::back);
            go("Materia");
            if(!quiet.rules().sockets()->sockets(quiet.game().characters[0]).empty()){
                const auto at=std::size_t(quiet.rules().sockets()->sockets(quiet.game().characters[0])[0].first);
                const auto was=quiet.game().characters[0].stones[at].points;
                quiet.press(Key::more);
                check(quiet.game().characters[0].stones[at].points==was,"no level by hand");
            }
            check(!quiet.press(Key::back)||!quiet.press(Key::back),"back on the first page leaves the menu");
        }

        // --- The list of modules beside the program.
        {
            const auto shelfRoot=root/"shelf"/"modules";
            check(readShelf(shelfRoot).empty(),"no folder, no list");
            make("shelf/modules/example",card,&packed);
            make("shelf/modules/_to_delete",card,&packed);
            make("shelf/modules/older","",&packed);
            write(shelfRoot/"older"/"module.json","{}");
            {auto bad=packed;bad[0]='X';make("shelf/modules/broken",swapped(swapped(card,"id=module-example","id=module-broken"),"module=example","module=broken"),&bad);}
            fs::create_directories(shelfRoot/"pictures of mine");
            write(shelfRoot/"notes.txt","not a folder");
            const auto shelf=readShelf(shelfRoot);
            check(shelf.size()==3&&shelf[0].name=="broken"&&shelf[1].name=="example"&&shelf[2].name=="older","the list has every module, whole or not, and nothing else");
            check(shelf[1].wrong.empty()&&shelf[1].title==module.title&&!shelf[1].about.empty(),"a module that can be opened has its own title");
            check(has(shelf[0].wrong,"tables are damaged"),"a damaged one says what is wrong");
            check(shelf[2].title=="older"&&has(shelf[2].wrong,"no ffseraph-game.txt")&&has(shelf[2].wrong,"Build the module again"),
                "one from a builder older than the card says that it has to be built again");
        }

        // --- Field dash, minimap, Walk-Through-Walls in Cheats, boosts, and battle QoL.
        {
            // 1. Field dash: on foot with dash=true, each tile takes dashSteps (3) ticks instead of walkSteps (6).
            Walker wWalk(module),wDash(module);
            wWalk.place(1,3,3);wDash.place(1,3,3);
            for(int t=0;t<dashSteps;++t){wWalk.tick(3u,true,false);wDash.tick(3u,true,true);}
            check(wDash.x()==2&&!wDash.walking()&&wDash.steps()==1,"dashing finishes one tile in dashSteps (3) ticks");
            check(wWalk.x()==1&&wWalk.walking()&&wWalk.steps()==0,"normal walking is still mid-tile after 3 ticks");
            // Dash into a wall: blocked identically to walking.
            wDash.place(1,1,0);
            wDash.tick(0u,true,true);
            check(wDash.blocked()&&!wDash.walking()&&wDash.x()==1&&wDash.y()==1,"dashing into a wall stops cleanly");

            // 2. Minimap renderer: produces non-empty RGBA image and updates as the player moves.
            Traveller tMap(module);
            const Rules rules(module.ruleset,module.tables);
            auto game=rules.newGame(11);
            tMap.setGame(&game);
            const auto mm1=renderMinimap(tMap,&game);
            check(mm1.width>8&&mm1.height>8&&mm1.rgba.size()==std::size_t(mm1.width)*std::size_t(mm1.height)*4,"minimap renders RGBA pixels");
            for(int k=0;k<dashSteps;++k)tMap.tick(3u,true);
            check(tMap.walker().x()==2,"traveller dashes on foot in 3 ticks");
            const auto mm2=renderMinimap(tMap,&game);
            check(mm2.width==mm1.width&&mm2.height==mm1.height&&mm2.rgba!=mm1.rgba,"minimap player dot moves with the party");

            // 3. Walk-Through-Walls toggle lives inside Cheats menu.
            Menu m(module,11);
            bool wallPass=false;
            m.throughWalls=[&]{return wallPass;};
            m.setThroughWalls=[&](bool on){wallPass=on;};
            const auto cList=m.cheats();
            const auto wtAt=std::find(cList.begin(),cList.end(),Menu::Cheat::throughWalls);
            check(wtAt!=cList.end(),"Walk through walls appears in Cheats");
            using Key=Menu::Key;
            while(!m.page().empty())m.press(Key::back);
            for(std::size_t i=0;i<m.entries().size();++i)if(m.entries()[i]=="cheats"){m.stand(i);m.press(Key::ok);break;}
            check(m.page()=="cheats","entered Cheats page");
            m.stand(std::size_t(wtAt-cList.begin()));
            m.press(Key::ok);
            check(wallPass&&has(m.said(),"no longer stop"),"Cheats toggles walk-through-walls on");
            m.press(Key::ok);
            check(!wallPass&&has(m.said(),"stop the party again"),"Cheats toggles walk-through-walls off");

            // 4. Encounter rate boosts (Half / Off) & Free Magic boost.
            Game gEnc=rules.newGame(5);
            gEnc.boosts.encounters=2; // Off
            for(int k=0;k<300;++k)check(rules.walked(gEnc,0,5,3).battle<0,"encounters=Off suppresses random battles");
            check(gEnc.assisted,"encounters=Off marks save Assisted");
            Game gHalf=rules.newGame(5);
            gHalf.boosts.encounters=1; // Half
            int halfSteps=0;Met halfMet;
            while(halfMet.battle<0&&halfSteps<1000){halfMet=rules.walked(gHalf,0,5,3);++halfSteps;}
            check(halfMet.battle>=0&&halfSteps>10&&gHalf.assisted,"encounters=Half still triggers encounters at half rate and marks Assisted");

            // 5. Battle boosts (fullGauge, noDamage, oneHit, expRate/apRate/gilRate, healAfter) + BattleScreen Auto-battle & Run toggle.
            if(rules.actions()){
                Game gBase=rules.newGame(17);
                Game gBoost=gBase;
                gBoost.boosts.fullGauge=true;
                gBoost.boosts.noDamage=true;
                gBoost.boosts.oneHit=true;
                gBoost.boosts.expRate=4;
                gBoost.boosts.apRate=3;
                gBoost.boosts.gilRate=2;
                gBoost.boosts.healAfter=true;
                gBoost.characters[0].hp=1;
                BattleScreen bs(rules,gBoost,Met{0,false},{128,true,false});
                bs.setAutoBattle(true);
                check(bs.autoBattle()&&!bs.runToggle(),"auto-battle toggle state");
                for(int step=0;step<4000&&bs.open()!=BattleScreen::Open::results;++step)bs.step(false);
                check(bs.end()==Battle::End::won,"auto-battle with boosts wins cleanly");
                check(gBoost.assisted,"boosted battle stamps Assisted");
                const auto w0=rules.worth(gBoost,0);
                check(gBoost.characters[0].hp==w0.hp&&gBoost.characters[0].mp==w0.mp,"healAfter restores HP and MP after victory");

                // One-press Run toggle in BattleScreen.
                Game gRun=rules.newGame(17);
                BattleScreen bsRun(rules,gRun,Met{0,false},{128,true,false});
                bsRun.setRunToggle(true);
                check(bsRun.runToggle(),"runToggle enabled");
                bsRun.step(false);
                check(bsRun.runs(),"runToggle engages running even when shoulder keys are not held");
            }
        }

        // --- The command line.
        const auto run=[&](std::vector<std::string> words){
            std::vector<char*> args;
            for(auto& word:words)args.push_back(word.data());
            return commandLine(int(args.size()),args.data());
        };
        const auto fixtureText=fixture.u8string();
        check(!run({"game"})&&!run({"game","data"})&&!run({"game","--version"}),"other arguments are not the neutral core's");
        check(run({"game","--list-providers"})==0&&run({"game","--check-module",fixtureText})==0&&
              run({"game","--check-module",(fixture/"nothing").u8string()})==1,"its own are answered");
        std::cout<<"neutral core: tables, ruleset, card, map and module read; "<<refused<<" damaged tables and "<<refusedMaps<<" damaged maps refused; "
                 <<steps<<" steps let pass and "<<stopped<<" stopped by the field's own rule\n";
        return 0;
    }catch(const std::exception& error){
        std::cerr<<"FAILED: "<<error.what()<<'\n';
        return 1;
    }
}
