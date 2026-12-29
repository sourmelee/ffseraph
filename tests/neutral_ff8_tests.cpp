// Game modules (docs/MODULES.md): the providers ff8-* against the reference
// rules of FFSentinel (tools/ff8_module_vectors.py, which says what each line
// holds; those rules are equal to the game's own program on its bench). The
// module here is made up; with a built module and vectors cut from it the same
// test runs on the owner's machine: seraph_neutral_ff8_tests MODULE FILE.
#include "neutral/menu.h"
#include "neutral/module.h"
#include "neutral/rules.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace seraph::neutral;
namespace {
void check(bool ok,const std::string& why){if(!ok)throw std::runtime_error(why);}
using Numbers=std::vector<long long>;
struct Reader {
    const Numbers& all;std::size_t at=0;
    long long next(){check(at<all.size(),"a line of the vectors is too short");return all[at++];}
    int some(){const auto v=next();return v?int(v):-1;} // number 0 is none
};
const char* const valueOrder[]={"strength","vitality","magic","spirit","speed","luck"};
class Bench {
public:
    explicit Bench(const Module& module):rules_(module.ruleset,module.tables){}
    // A saved game with one character laid down (docstring of the vectors), or two.
    Game game(Reader& in,std::vector<int>& who,int many=1){
        Game game=rules_.newGame(1);
        for(auto& c:game.characters){c.guardians=0;c.heldSpells.assign(c.heldSpells.size(),HeldSpell{});std::fill(c.junctions.begin(),c.junctions.end(),-1);}
        for(int k=0;k<many;++k){
            who.push_back(int(in.next()));
            auto& c=game.characters.at(std::size_t(who.back()));
            c.hp=int(in.next());c.added[value("hp")]=int(in.next());c.experience=std::uint32_t(in.next());c.worn[0]=int(in.next());
            for(const auto* name:valueOrder)c.added[value(name)]=int(in.next());
            c.mood=int(in.next());c.guardians=std::uint32_t(in.next());
            for(auto& h:c.heldSpells){h.spell=in.some();h.count=int(in.next());if(h.spell<0)h={};}
            for(auto& v:c.setCommands)v=in.some();
            for(auto& v:c.setAbilities)v=in.some();
            for(auto& v:c.junctions)v=in.some();
            for(auto& v:c.bonds)v=int(in.next());
            c.level=rules_.levels()->levelAt(c.row,c.experience);
            for(auto& g:game.guardians){
                g.here=in.next()!=0;g.experience=std::uint32_t(in.next());g.hp=int(in.next());g.learning=in.some();
                g.knows.reset();
                for(auto n=in.next();n>0;--n)g.knows.set(std::size_t(in.next()));
                g.forgotten=std::uint32_t(in.next());
            }
        }
        for(std::size_t i=0;i<game.known.size();++i)game.known[i]=true;
        return game;
    }
    void say(const Character& c,Numbers& out) const {
        const auto some=[&](int v){out.push_back(v<0?0:v);};
        out.push_back(c.hp);out.push_back(c.added[value("hp")]);out.push_back(c.experience);out.push_back(c.worn[0]);
        for(const auto* name:valueOrder)out.push_back(c.added[value(name)]);
        out.push_back(c.mood);out.push_back(c.guardians);
        for(const auto& h:c.heldSpells){some(h.spell);out.push_back(h.count);}
        for(const int v:c.setCommands)some(v);
        for(const int v:c.setAbilities)some(v);
        for(const int v:c.junctions)some(v);
        for(const int v:c.bonds)out.push_back(v);
    }
    // What is traded, beside it: then the player knows only the one looked at.
    void purse(Reader& in,Game& game,int who) const {
        std::fill(game.known.begin(),game.known.end(),false);game.known.at(std::size_t(who))=true;
        game.gil=std::uint32_t(in.next());
        for(auto& p:game.bag)p={};
        std::size_t at=0;
        for(auto n=in.next();n>0;--n){const auto row=int(in.next());game.bag.at(at++)={rules_.bag()->number("items",row),int(in.next())};}
        check(std::size_t(in.next())==game.cards.size(),"the vectors have other cards than the module");
        for(auto& c:game.cards)c=int(in.next());
        bits(game.designs,in.next());
    }
    static void bits(std::vector<bool>& to,long long from){for(std::size_t i=0;i<to.size();++i)to[i]=from>>i&1;}
    static long long bits(const std::vector<bool>& from){long long out=0;for(std::size_t i=0;i<from.size();++i)out|=(long long)from[i]<<i;return out;}
    int item(int number) const {return number-rules_.bag()->number("items",0);}
    void sayPurse(const Game& game,Numbers& out) const {
        std::map<int,int> held;
        for(const auto& p:game.bag)if(p.number>=0&&p.count>0)held[item(p.number)]+=p.count;
        out.push_back(game.gil);out.push_back((long long)held.size());
        for(const auto& [row,count]:held){out.push_back(row);out.push_back(count);}
        out.push_back((long long)game.cards.size());out.insert(out.end(),game.cards.begin(),game.cards.end());
        out.push_back(bits(game.designs));
    }
    // Refining, shops and the junk shop.
    Numbers trade(const std::string& word,Reader& in){
        Numbers out;
        std::vector<int> whom;
        if(word=="read"){
            Game game=rules_.newGame(1);
            const int number=rules_.bag()->number("items",int(in.next()));
            for(auto& p:game.bag)p={};
            game.bag[0]={number,1};bits(game.designs,in.next());
            const int fresh=rules_.read(game,number);
            return {fresh<0?255:fresh,bits(game.designs)};
        }
        Game g=game(in,whom);
        const int who=whom[0];
        purse(in,g,who);
        const auto& refining=*rules_.refining();const auto& shops=*rules_.shops();const auto& remodel=*rules_.remodel();
        if(word=="services"){
            bits(g.visited,in.next());
            const auto all=refining.services(g);
            out.push_back((long long)all.size());for(const auto& one:all)out.push_back(one.ability);
            Numbers called;for(std::size_t i=0;i<shops.count();++i)if(shops.calls(g,i))called.push_back((long long)i);
            out.push_back((long long)called.size());out.insert(out.end(),called.begin(),called.end());
            return out;
        }
        if(word=="refine"){
            const int ability=int(in.next()),thing=int(in.next()),times=int(in.next()),level=refining.level(g,ability);
            const auto& all=refining.recipes(ability);
            const auto found=std::find_if(all.begin(),all.end(),[&](const Recipe& r){return (r.from.kind==Stuff::Kind::thing?item(r.from.number):r.from.number)==thing;});
            const bool works=level&&found!=all.end()&&level>=found->level,enough=works&&refining.held(g,found->from,who)>=found->need;
            out={level,works?1+enough:0,enough?refining.times(g,*found,who):0};
            out.push_back(found!=all.end()&&rules_.refine(g,ability,std::size_t(found-all.begin()),times,who).empty());
            say(g.characters[std::size_t(who)],out);sayPurse(g,out);
            return out;
        }
        if(word=="shop"){
            const auto goods=shops.goods(g,std::size_t(in.next()));
            out.push_back((long long)goods.size());
            for(const auto& good:goods){out.push_back(item(good.number));out.push_back(shops.price(g,good));out.push_back(shops.most(g,good));}
            const int many=rules_.bag()->kindOf(rules_.bag()->number("items",0))->many;
            out.push_back(many-1);for(int row=1;row<many;++row)out.push_back(shops.worth(g,rules_.bag()->number("items",row)));
            return out;
        }
        if(word=="buy"||word=="sell"){
            const int number=rules_.bag()->number("items",int(in.next())),count=int(in.next());
            out.push_back((word=="buy"?rules_.buy(g,{false,number},count):rules_.sell(g,number,count)).empty());sayPurse(g,out);
            return out;
        }
        if(word=="weapons"){
            const auto all=remodel.offers(g,who);
            out.push_back((long long)all.size());for(const auto& one:all){out.push_back(one.row);out.push_back(one.now);}
            remodel.learn(g);out.push_back(bits(g.designs));
            return out;
        }
        out.push_back(rules_.remodel(g,who,int(in.next())).empty());say(g.characters[std::size_t(who)],out);sayPurse(g,out);
        return out;
    }
    Someone someone(Game& game,int who) const {
        Someone s;
        s.who=&game.characters[std::size_t(who)];s.game=&game;s.hpMost=rules_.worth(game,who).values[value("hp")];
        return s;
    }
    Numbers run(const std::string& word,const Numbers& given){
        Reader in{given};
        Numbers out;
        std::vector<int> who;
        const auto& levels=*rules_.levels();const auto& gf=*rules_.guardians();const auto& door=*rules_.junction();const auto& stocks=*rules_.stocks();const auto& uses=*rules_.uses();
        if(word=="exp"){const int c=int(in.next());out.push_back(levels.experience(c,int(in.next())));return out;}
        if(word=="level"){
            const int c=int(in.next());const auto e=std::uint32_t(in.next());const int level=levels.levelAt(c,e);
            return {level,level==levels.topLevel()?0:(long long)levels.experience(c,level)-(long long)e};
        }
        if(word=="gf"){
            Game game=rules_.newGame(1);const int i=int(in.next());auto& g=game.guardians.at(std::size_t(i));
            g.experience=std::uint32_t(in.next());g.knows.reset();
            return {gf.level(i,g.experience),gf.hpMost(game,i)};
        }
        if(word=="gain"){
            auto c=rules_.begin(int(in.next()));
            c.experience=std::uint32_t(in.next());c.level=levels.levelAt(c.row,c.experience);
            const auto won=std::uint32_t(in.next());
            for(auto& v:c.setAbilities)v=in.some();
            c.added[value("hp")]=int(in.next());for(const auto* name:valueOrder)c.added[value(name)]=int(in.next());
            levels.gain(c,won,{});
            out={c.experience,c.level,c.added[value("hp")]};for(const auto* name:valueOrder)out.push_back(c.added[value(name)]);
            return out;
        }
        for(const char* one:{"services","refine","shop","buy","sell","weapons","remodel","read"})if(word==one)return trade(word,in);
        Game g=game(in,who,word=="exchange"||word=="every"?2:1);
        auto& c=g.characters[std::size_t(who[0])];
        const auto told=[&](long long done){out.push_back(done);say(c,out);return out;};
        if(word=="worth"){
            const auto w=rules_.worth(g,who[0]);
            out={c.level,w.hp,w.values[value("hp")]};
            for(const char* name:{"strength","vitality","magic","spirit","speed","luck","evade","hit"})out.push_back(w.values[value(name)]);
            out.push_back(w.hitsWith);out.push_back(w.hitsShare);
            for(const int v:w.elements)out.push_back(800+v);
            out.push_back(w.gives);out.push_back(w.givesChance);
            for(const int v:w.statuses)out.push_back(100+v);
            out.push_back((long long)w.abilities.menu.size());
            for(const auto& command:w.abilities.menu)out.push_back(command?command->number:0);
            return out;
        }
        if(word=="learnable"){
            const int i=int(in.next());const auto all=gf.list(g,i);
            out={gf.hpMost(g,i),(long long)all.size()};
            for(const auto& one:all){out.push_back(one.ability);out.push_back(one.known);}
            return out;
        }
        if(word=="opened"){
            const auto open=door.opened(g,who[0]);
            for(const bool v:open.places)out.push_back(v);
            out.push_back((long long)open.abilities);
            return out;
        }
        if(word=="give"){
            const int i=int(in.next());const bool there=in.next()!=0;
            Character before=c;for(auto& v:before.setCommands)v=in.some();for(auto& v:before.setAbilities)v=in.some();
            return told(door.give(g,who[0],i,there?&before:nullptr));
        }
        if(word=="take")return told(door.take(g,who[0],int(in.next())));
        if(word=="place"){const auto p=std::size_t(in.next());return told(door.junction(g,who[0],p,in.some()));}
        if(word=="auto"){door.automatic(g,who[0],std::size_t(in.next()));return told(1);}
        if(word=="set"){const auto slot=std::size_t(in.next());return told(door.set(g,who[0],slot,in.some()));}
        if(word=="leave"){door.leave(g,who[0]);return told(1);}
        if(word=="put"){const int spell=in.some();return told(stocks.add(c,spell,int(in.next())));}
        if(word=="draw"){const int spell=in.some();stocks.take(c,spell,int(in.next()));return told(1);}
        if(word=="cast"){
            g.party.assign(g.party.size(),-1);g.party[0]=who[0];
            Spell spell;spell.number=in.some();
            return told(rules_.cast(g,0,spell,spell.number,0,false).empty());
        }
        const auto answer=[](Used used){return used==Used::done?1:used==Used::unknown?2:0;};
        if(word=="item"){const int row=int(in.next());return told(answer(uses.use(row,{someone(g,who[0])},0,true)));}
        if(word=="itemgf"){
            const int row=int(in.next()),i=int(in.next());
            auto& on=g.guardians[std::size_t(i)];
            out.push_back(on.here?answer(uses.useOnGuardian(g,row,i)):0);
            out.push_back(on.hp);out.push_back(on.forgotten);out.push_back((long long)on.knows.count());
            for(std::size_t a=0;a<on.knows.size();++a)if(on.knows[a])out.push_back((long long)a);
            return out;
        }
        if(word=="exchange"){
            const auto at=std::size_t(in.next()),there=std::size_t(in.next());
            told(rules_.exchange(g,who[0],at,who[1],there).empty());say(g.characters[std::size_t(who[1])],out);
            return out;
        }
        if(word=="every"){told(rules_.giveAll(g,who[0],who[1]).empty());say(g.characters[std::size_t(who[1])],out);return out;}
        throw std::runtime_error("the vectors ask for \""+word+"\", which this test does not know");
    }
    const Rules& rules() const {return rules_;}
private:
    std::size_t value(const char* name) const {return std::size_t(rules_.values().need(name,"the test"));}
    Rules rules_;
};
}
int main(int argc,char** argv){
    try{
        check(argc==3,"usage: seraph_neutral_ff8_tests MODULE_FOLDER VECTORS");
        const auto module=loadModule(argv[1]);
        Bench bench(module);
        for(const auto& name:bench.rules().waiting())check(name.substr(0,4)!="ff8-"||name=="ff8-atb"||name=="ff8-battle"||name=="ff8-limits"||name=="ff8-ai","no code for "+name);
        std::ifstream file(argv[2]);
        check(bool(file),"the vectors are not there");
        std::map<std::string,int> cases,wrong;
        for(std::string line;std::getline(file,line);){
            if(line.empty()||line[0]=='#')continue;
            std::istringstream words(line);
            std::string word,one;words>>word;
            Numbers given,due;bool after=false;
            while(words>>one)if(one=="=")after=true;else (after?due:given).push_back(std::stoll(one));
            const auto got=bench.run(word,given);
            ++cases[word];
            if(got!=due&&++wrong[word]<=2){
                std::size_t at=0;while(at<got.size()&&at<due.size()&&got[at]==due[at])++at;
                std::cerr<<word<<" "<<cases[word]<<": number "<<at<<" of what comes out is "<<(at<got.size()?std::to_string(got[at]):"missing")<<", not "<<(at<due.size()?std::to_string(due[at]):"there")<<"\n";
            }
        }
        check(cases.size()==28,"the vectors have "+std::to_string(cases.size())+" kinds of cases, not 28");
        int all=0,bad=0;
        for(const auto& [word,n]:cases){all+=n;bad+=wrong[word];}
        check(!bad,std::to_string(bad)+" of "+std::to_string(all)+" cases differ");
        std::cout<<"ff8 providers: "<<all<<" cases equal\n";
        return 0;
    }catch(const std::exception& error){std::cerr<<error.what()<<"\n";return 1;}
}
