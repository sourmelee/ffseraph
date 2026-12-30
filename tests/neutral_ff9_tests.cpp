// The providers of Final Fantasy IX (src/neutral/providers/ff9-*) against the
// reference rules of FFSentinel, tools/ff9_module_vectors.py: each line is a
// rule, what goes in, "=", what must come out.
//
//   seraph_neutral_ff9_tests FIXTURE_FOLDER VECTORS          the example with made-up tables, and what is refused
//   seraph_neutral_ff9_tests --vectors MODULE_FOLDER VECTORS  any module (the owner's built one, on his machine)
#include "neutral/module.h"
#include "neutral/rules.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <sstream>
#include <stdexcept>

using namespace seraph::neutral;
namespace {
void check(bool ok,const std::string& what){if(!ok)throw std::runtime_error(what);}
std::string text(const std::string& path){
    std::ifstream in(path,std::ios::binary);
    check(bool(in),"cannot read "+path);
    return {std::istreambuf_iterator<char>(in),{}};
}
template<class F> std::string refusal(F&& f){
    try{f();}catch(const std::exception& e){return e.what();}
    return {};
}
struct Reader {
    const std::vector<long long>& given;
    std::size_t at=0;
    int next(){check(at<given.size(),"a vector is too short");return int(given[at++]);}
};
constexpr std::array<const char*,5> kept{"speed","strength","magic","spirit","magic_stones"};

class Vectors {
public:
    explicit Vectors(const Rules& rules):rules_(rules){
        check(rules.levels()&&rules.equipment()&&rules.abilities()&&rules.uses()&&rules.shops()&&rules.bag(),"the rules lack a door");
        for(std::size_t i=0;i<kept.size();++i)kept_[i]=at(kept[i]);
    }
    std::map<std::string,int> equal(const std::string& lines){
        std::map<std::string,int> done;
        std::istringstream in(lines);
        for(std::string line;std::getline(in,line);){
            if(line.empty()||line[0]=='#')continue;
            std::istringstream words(line);
            std::string provider,rule,word;
            words>>provider>>rule;
            std::vector<long long> given,wanted;
            for(bool after=false;words>>word;){if(word=="=")after=true;else(after?wanted:given).push_back(std::stoll(word));}
            const auto got=answer(provider+" "+rule,given);
            if(got!=wanted){
                std::string said="not what the reference rule gives: "+line+"\n  here:";
                for(const auto v:got)said+=" "+std::to_string(v);
                throw std::runtime_error(said);
            }
            ++done[provider+" "+rule];
        }
        return done;
    }
private:
    std::size_t at(const char* name) const {const int v=rules_.values().find(name);check(v>=0,std::string("the rules bring no value ")+name);return std::size_t(v);}
    Character state(Reader& in) const {
        auto c=rules_.blank();
        c.row=in.next();c.level=in.next();c.hp=in.next();c.mp=in.next();c.mood=in.next();
        for(const auto v:kept_)c.added[v]=in.next();
        for(auto& item:c.worn)item=in.next();
        for(int n=in.next();n>0;--n){const auto place=std::size_t(in.next());c.learned.at(place)=in.next();}
        for(int n=in.next();n>0;--n)c.chosen.at(std::size_t(in.next()))=true;
        return c;
    }
    // A purse and a bag, as a game has them; and back, by the number of the thing.
    Game bag(Reader& in) const {
        auto game=rules_.newGame();
        game.gil=std::uint32_t(in.next());
        std::fill(game.bag.begin(),game.bag.end(),BagPlace{});
        for(int n=in.next();n>0;--n){const int number=in.next();rules_.bag()->add(game,number,in.next());}
        return game;
    }
    static std::vector<long long> told(const Game& game){
        std::map<int,int> there;
        for(const auto& place:game.bag)if(place.number>=0)there[place.number]+=place.count;
        std::vector<long long> got{(long long)game.gil,(long long)there.size()};
        for(const auto& [number,count]:there){got.push_back(number);got.push_back(count);}
        return got;
    }
    static void set(const Character& c,std::vector<long long>& got){
        std::vector<long long> places;
        for(std::size_t i=0;i<c.chosen.size();++i)if(c.chosen[i])places.push_back((long long)i);
        got.push_back((long long)places.size());got.insert(got.end(),places.begin(),places.end());
    }
    std::vector<long long> answer(const std::string& which,const std::vector<long long>& given){
        Reader in{given};
        std::vector<long long> got;
        const auto &levels=*rules_.levels();const auto& equipment=*rules_.equipment();const auto& abilities=*rules_.abilities();const auto& uses=*rules_.uses();
        if(which=="ff9-levels start"){const auto c=rules_.begin(in.next());got={c.level,c.experience,c.hp,c.mp};}
        else if(which=="ff9-levels experience")got={levels.experience(0,in.next())};
        else if(which=="ff9-levels level"){got={levels.levelAt(0,std::uint32_t(given.at(0)))};++in.at;}
        else if(which=="ff9-levels gain"){
            auto c=state(in);
            c.experience=std::uint32_t(in.next());
            const int many=levels.gain(c,std::uint32_t(in.next()),{});
            got={many,c.level,c.experience};
            for(const auto v:kept_)got.push_back(c.added[v]);
        }
        else if(which=="ff9-levels join"){
            auto c=rules_.begin(in.next());
            std::vector<int> known;
            for(int n=in.next();n>0;--n)known.push_back(in.next());
            levels.join(c,known,0,[]{return 0;});
            got={c.level,c.experience};
        }else if(which=="ff9-equipment start"){const auto c=rules_.begin(in.next());got.assign(c.worn.begin(),c.worn.end());}
        else if(which=="ff9-equipment wears"){
            const int who=in.next();const auto place=std::size_t(in.next());
            for(std::size_t row=0;row<equipment.count(place);++row)if(equipment.mayWear(who,place,int(row)))got.push_back((long long)row);
        }else if(which=="ff9 worth"){
            const auto c=state(in);
            const auto w=rules_.worth(c);
            for(const char* name:{"speed","strength","magic","spirit","magic_stones","hp","mp","attack","defence","evade","magic_defence","magic_evade"})got.push_back(w.values[at(name)]);
            for(const auto v:{w.hitsWith,w.halves,w.nothingFrom,w.healedBy,w.weakTo,w.strengthens,w.gives})got.push_back(v);
            got.push_back(abilities.left(c,w));
        }else if(which=="ff9 change"){
            auto c=state(in);
            const auto place=std::size_t(in.next());
            c.worn.at(place)=in.next();
            abilities.changed(c);
            const auto w=rules_.worth(c);
            got={w.hp,w.mp};set(c,got);
        }else if(which=="ff9-abilities turn"){
            auto c=state(in);
            const bool done=abilities.turn(c,in.next(),rules_.worth(c)).empty();
            const auto w=rules_.worth(c);
            got={int(done),w.hp,w.mp};set(c,got);
        }else if(which=="ff9-abilities gain"){
            auto c=state(in);
            const auto learnt=abilities.gain(c,in.next());
            got={0};
            for(std::size_t i=0;i<c.learned.size();++i)if(c.learned[i]){++got[0];got.push_back((long long)i);got.push_back(c.learned[i]);}
            got.push_back((long long)learnt.size());got.insert(got.end(),learnt.begin(),learnt.end());
        }else if(which=="ff9-abilities lists"){
            const auto w=rules_.worth(state(in));
            got.push_back((long long)w.abilities.menu.size());
            for(const auto& command:w.abilities.menu)got.push_back(command?command->number:-1);
            for(const auto& list:w.abilities.lists){
                got.push_back((long long)list.places.size());
                for(const auto& spell:list.places){got.push_back(spell?spell->number:-1);got.push_back(spell?spell->cost:0);got.push_back(spell&&spell->all);}
            }
        }else if(which=="ff9-use offers"){for(int row=0;row<256;++row)if(uses.offers(row))got.push_back(row);}
        else if(which=="ff9-use casts"){for(int n=0;n<256;++n)if(uses.casts(n))got.push_back(n);}
        else if(which=="ff9-use spreads"){for(int n=0;n<256;++n)if(uses.spreads(n))got.push_back(n);}
        else if(which=="ff9-use item"||which=="ff9-use cast"){
            const bool cast=which=="ff9-use cast";
            const int number=in.next(),cost=cast?in.next():0,by=cast?in.next():0,on=cast?in.next():0;
            std::vector<Character> team;
            team.resize(cast?std::size_t(in.next()):1);
            for(auto& c:team)c=state(in);
            std::vector<Worth> worths;
            for(const auto& c:team)worths.push_back(rules_.worth(c));
            std::vector<Someone> party;
            for(std::size_t i=0;i<team.size();++i){Someone one;one.who=&team[i];one.hpMost=worths[i].values[at("hp")];one.mpMost=worths[i].values[at("mp")];one.worth=&worths[i];party.push_back(one);}
            const int a=in.next(),b=in.next();
            int count=0;
            const Throws next=[&]{const int v=(a*(count+1)+b+count*count/3)&255;++count;return v;};
            const auto did=cast?uses.cast(number,cost,party,std::size_t(by),worths.at(std::size_t(by)),std::size_t(on<0?0:on),on<0,next):uses.use(number,party,0,false,next);
            check(did!=Used::unknown,"something the menu offers is unknown to the rule");
            got={int(did==Used::done)};
            for(const auto& c:team){got.push_back(c.hp);got.push_back(c.mp);got.push_back(c.mood);}
            got.push_back(count);
        }else if(which=="ff9-encounters walk"){
            const auto& door=*rules_.encounters();
            Game game=rules_.newGame();
            check(game.road.size()>=5,"a new game keeps nothing between two squares");
            game.road[3]=in.next();game.road[2]=in.next(); // of the throws; the battle before
            for(int n=in.next();n>0;--n){
                const int map=in.next(),x=in.next(),y=in.next();
                const auto met=door.step(game,map,x,y,{});
                got.push_back(met.battle);
                if(met.battle>=0)door.wake(game);
            }
            got.push_back(game.road[0]);got.push_back(game.road[1]);got.push_back(game.road[2]);
        }else if(which=="ff9-shops goods"||which=="ff9-shops made"){
            const auto& shops=*rules_.shops();
            const auto shop=std::size_t(in.next());
            const bool made=which=="ff9-shops made";
            if(made==shops.makes(shop))for(const auto& good:shops.goods(shop)){
                got.push_back(good.number);got.push_back(shops.price(good));
                std::vector<int> takes;
                for(const auto& part:shops.takes(good))takes.insert(takes.end(),std::size_t(part.count),part.number);
                check(made||takes.empty(),"what is sold takes something");
                takes.resize(2,-1);
                if(made)got.insert(got.end(),takes.begin(),takes.end());
            }
        }else if(which=="ff9-shops worth")got={rules_.shops()->worth(in.next())};
        else if(which=="ff9-shops most"||which=="ff9-shops trade"){
            const auto& shops=*rules_.shops();
            const auto shop=std::size_t(in.next()),line=std::size_t(in.next());
            const int many=which=="ff9-shops trade"?in.next():0;
            auto game=bag(in);
            const auto good=shops.goods(shop).at(line);
            const int most=shops.most(game,good);
            check(shops.ready(game,good)==(most>0),"what is written bright is not what can be had");
            if(!many){ // the rules refuse one more in words and change nothing
                got={most};
                const auto before=told(game);
                check(!rules_.buy(game,good,most+1).empty()&&told(game)==before,"more was sold than can be had");
            }else{check(rules_.buy(game,good,many).empty(),"a trade was refused");got=told(game);}
        }else if(which=="ff9-shops sell"){
            const int item=in.next(),many=in.next();
            auto game=bag(in);
            check(rules_.sell(game,item,many).empty(),"a sale was refused");
            got=told(game);
        }else if(which=="ff9-shops compared"){
            const int item=in.next();
            auto c=state(in);
            std::size_t place=0;
            while(place<equipment.places().size()&&!equipment.mayWear(c.row,place,item))++place;
            got={0};
            if(place<equipment.places().size()){
                const int by=rules_.shops()->compares({false,item});
                const auto now=rules_.worth(c);
                c.worn[place]=item;
                const auto then=rules_.worth(c);
                got={1,by<0?0:now.values[std::size_t(by)],by<0?0:then.values[std::size_t(by)]};
            }
        }else check(false,"a rule these tests do not know: "+which);
        check(in.at==given.size(),"a vector of "+which+" is longer than its rule");
        return got;
    }
    const Rules& rules_;
    std::array<std::size_t,5> kept_{};
};

// A game played with these rules: what the menus do, through the one door the menus have.
void played(const Module& module,const Rules& rules){
    auto game=rules.newGame();
    check(game.party.size()==4&&game.party[0]==0&&game.party[2]==6,"the party of the example is not the card's");
    rules.everything(game);
    const auto& abilities=*rules.abilities();
    int worn=0,set=0,refused=0;
    for(int who=0;who<int(game.characters.size());++who){
        for(std::size_t place=0;place<rules.equipment()->places().size();++place)for(std::size_t row=0;row<rules.equipment()->count(place);row+=7){
            if(!rules.equipment()->mayWear(who,place,int(row)))continue;
            check(rules.wear(game,who,place,int(row)).empty(),"something that may be worn was refused");
            ++worn;
            auto& c=game.characters[std::size_t(who)];
            for(const auto& [at,ability]:abilities.list(c)){ // everything it teaches can be set while it is worn
                if(!ability.settable||ability.set)continue;
                const auto before=abilities.left(c,rules.worth(c));
                const auto said=rules.turn(game,who,at);
                check(said.empty()==(ability.here()&&ability.cost<=before),"an ability was set or refused against its own list: "+said);
                said.empty()?++set:++refused;
                check(abilities.left(c,rules.worth(c))==before-(said.empty()?ability.cost:0),"the magic stones do not add up");
            }
            const auto w=rules.worth(c);
            check(abilities.left(c,w)>=0,"more is set than there are magic stones");
            check(c.hp<=w.values[std::size_t(rules.values().find("hp"))]&&c.mp<=w.values[std::size_t(rules.values().find("mp"))],"more HP or MP than the most");
            check(!w.abilities.support.empty()||std::none_of(c.chosen.begin(),c.chosen.end(),[](bool b){return b;}),"what is set is not told to who asks");
        }
        for(const auto& [at,ability]:abilities.list(game.characters[std::size_t(who)]))if(!ability.settable){check(!rules.turn(game,who,at).empty(),"something that acts was set");break;}
    }
    check(worn>100&&set>10&&refused>50,"too little happened in the example: "+std::to_string(worn)+" worn, "+std::to_string(set)+" set, "+std::to_string(refused)+" refused");
    check(!rules.wear(game,0,0,-1).empty(),"a weapon was taken out of the hand");
    // Petrified or silent: no spell; the menu says why.
    auto& caster=game.characters[0];
    {   // a spring: 1 HP, 2 MP, 4 what ails them; whom the player has not met stays as they are
        auto hurt=game;
        int stranger=-1;
        for(std::size_t i=0;i<hurt.characters.size();++i){auto& c=hurt.characters[i];c.hp=1;c.mp=0;c.mood=8;if(!hurt.known[i])stranger=int(i);}
        const auto who=hurt.party[0];
        const auto one=[&](int what){auto g=hurt;rules.heal(g,what);const auto& c=g.characters[std::size_t(who)];const auto w=rules.worth(g,who);
            return std::array<bool,3>{c.hp==w.values[std::size_t(rules.values().find("hp"))]&&c.hp>1,c.mp==w.values[std::size_t(rules.values().find("mp"))]&&c.mp>0,c.mood==0};};
        check(one(0)==std::array<bool,3>{false,false,false}&&one(1)==std::array<bool,3>{true,false,false}&&one(2)==std::array<bool,3>{false,true,false}&&one(4)==std::array<bool,3>{false,false,true}&&
              one(7)==std::array<bool,3>{true,true,true},"what heals");
        rules.heal(hurt,7);
        check(stranger<0||hurt.characters[std::size_t(stranger)].hp==1,"a stranger is not there");
    }
    caster.hp=1;caster.mood=8;
    Spell spell;spell.number=0;spell.cost=0;
    int number=0;
    while(number<256&&!rules.uses()->casts(number))++number;
    check(rules.cast(game,0,spell,number,0,false).find("silenced")!=std::string::npos,"who is silenced cast a spell");
    // Synthesis by the one door the menu has: everything there is made once, out of what it takes; without that it is refused in words.
    const auto& shops=*rules.shops();
    int made=0;
    for(std::size_t shop=0;shop<shops.count();++shop)for(const auto& good:shops.goods(shop)){
        if(good.recipe<0)continue;
        auto one=rules.newGame();
        one.gil=9999999;
        check(rules.buy(one,good,1).find("made of")!=std::string::npos,"something was made out of nothing");
        for(const auto& part:shops.takes(good))rules.bag()->add(one,part.number,part.count);
        const int had=rules.bag()->count(one,good.number);
        check(rules.buy(one,good,1).empty()&&rules.bag()->count(one,good.number)==had+1&&one.gil==9999999-shops.price(good),"synthesis does not add up");
        ++made;
    }
    check(made>100&&!shops.there(23)&&shops.there(0),"the example makes too little, or has shops nobody opens");
    // The look: the first row at first, the others to choose from, each with its pattern.
    const auto* look=rules.look();
    check(look&&look->fill=="fill"&&look->others.size()==1&&look->others[0].fill=="fill-2"&&!look->sounds.empty(),"the looks of the example are not there");
    // A row that is not there is refused in words.
    auto broken=module.tables;
    for(const auto& table:broken.all())if(table.name=="items")const_cast<Column*>(table.find("bonus"))->numbers[3]=255;
    check(refusal([&]{Rules r(module.ruleset,broken);}).find("item 3")!=std::string::npos,"an item whose bonus is not there was not refused by name");
    broken=module.tables;
    for(const auto& table:broken.all())if(table.name=="starting_characters")const_cast<Column*>(table.find("set"))->numbers[2]=99;
    check(refusal([&]{Rules r(module.ruleset,broken);}).find("starting_characters")!=std::string::npos,"a set of commands that is not there was not refused by name");
}
}

int main(int argc,char** argv){
    try{
        const bool any=argc==4&&std::string(argv[1])=="--vectors";
        check(any||argc==3,"usage: seraph_neutral_ff9_tests FIXTURE_FOLDER VECTORS   or   --vectors MODULE_FOLDER VECTORS");
        const auto module=loadModule(argv[any?2:1]);
        const Rules rules(module.ruleset,module.tables);
        const auto equal=Vectors(rules).equal(text(argv[any?3:2]));
        for(const auto& [rule,cases]:equal)std::cout<<rule<<": "<<cases<<" cases equal\n";
        if(any)return 0;
        for(const char* rule:{"ff9-levels start","ff9-levels experience","ff9-levels level","ff9-levels gain","ff9-levels join","ff9-equipment start","ff9-equipment wears","ff9 worth","ff9 change",
                              "ff9-abilities turn","ff9-abilities gain","ff9-abilities lists","ff9-use offers","ff9-use casts","ff9-use spreads","ff9-use item","ff9-use cast",
                              "ff9-shops goods","ff9-shops made","ff9-shops worth","ff9-shops most","ff9-shops trade","ff9-shops sell","ff9-shops compared","ff9-encounters walk"})
            check(equal.count(rule)==1,std::string("no vectors for ")+rule);
        played(module,rules);
        std::cout<<"the providers of Final Fantasy IX are what their reference rules say\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
