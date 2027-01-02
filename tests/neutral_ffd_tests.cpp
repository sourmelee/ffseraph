// The providers of Final Fantasy Dimensions (src/neutral/providers/ffd-*)
// against FFOracle, tools/ffd_module_vectors.py: each line is a rule, what
// goes in, "=", what must come out. Lines that begin with "program" are the
// original program's own answers on made-up tables (its ARM oracle); the
// others are those of FFOracle's reference, equal to the program on them.
//
//   seraph_neutral_ffd_tests FIXTURE_FOLDER VECTORS PROGRAM   the example with made-up tables, and what is refused
//   seraph_neutral_ffd_tests --vectors MODULE_FOLDER VECTORS   any module (the owner's built one, on his machine)
#include "neutral/core/parties.h"
#include "neutral/module.h"
#include "neutral/providers/ffd-abilities/rules.h"
#include "neutral/providers/ffd-equipment/rules.h"
#include "neutral/providers/ffd-jobs/rules.h"
#include "neutral/providers/ffd-levels/rules.h"
#include "neutral/providers/ffd-magic/rules.h"
#include "neutral/providers/ffd-parties/rules.h"
#include "neutral/providers/ffd-use/rules.h"
#include "neutral/rules.h"
#include "neutral/save.h"
#include <algorithm>
#include <array>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <set>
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
using Numbers=std::vector<long long>;
struct Reader {
    const Numbers& given;
    std::size_t at=0;
    long long wide(){check(at<given.size(),"a vector is too short");return given[at++];}
    int next(){return int(wide());}
    std::uint32_t bits(){return std::uint32_t(wide());}
    std::vector<int> some(std::size_t n){std::vector<int> v(n);for(auto& x:v)x=next();return v;}
    std::vector<int> row(){return some(std::size_t(next()));}
    std::set<int> set(){const auto v=row();return {v.begin(),v.end()};}
    void lessons(ffd::Job& job){for(auto& l:job.lessons){l.cost=next();l.kind=next();l.what=next();}}
};
struct Writer {
    Numbers& got;
    void number(long long v){got.push_back(v);}
    template<class T> void all(const T& v){for(const auto x:v)got.push_back(x);}
    template<class T> void row(const T& v){got.push_back((long long)v.size());all(v);}
    void row(const std::vector<bool>& v){Numbers there;for(std::size_t i=0;i<v.size();++i)if(v[i])there.push_back((long long)i);row(there);}
};
const std::array<const char*,7> valueNames{"hp","mp","strength","speed","vitality","intellect","mind"};
constexpr std::array<int,7> most{9999,999,255,255,255,255,255};

// The plain functions, asked what the original program was asked.
ffdset::Abilities abilityTable(Reader& in){
    ffdset::Abilities all;
    for(int left=in.next();left>0;left-=7){ffdset::Ability a;a.cost=in.next();a.family=in.next();a.step=in.next();a.command=in.next();a.flags=in.next();a.group=in.next();a.kind=in.next();all.push_back(a);}
    return all;
}
bool cells(const std::string& rule,Reader& in,Writer out){
    using namespace ffdset;
    if(rule=="sets"||rule=="joins"||rule=="above"){
        const int count=in.next();
        auto cells=in.some(mostCells);
        const int at=rule=="joins"?0:in.next(),ability=in.next();
        const auto all=abilityTable(in);
        out.number(rule=="sets"?int(put(cells,count,at,ability,all)):rule=="joins"?int(add(cells,count,ability,all)):above(cells,count,at,ability,all));
        out.all(cells);
    }else if(rule=="releases"){
        const int count=in.next();
        auto cells=in.some(mostCells);
        release(cells,count,in.next());
        out.all(cells);
    }else if(rule=="fits"){
        const int count=in.next(),at=in.next(),ability=in.next();
        out.number(fits(count,at,ability,abilityTable(in)));
    }else if(rule=="lists"){
        const bool commandsOnly=in.next();
        const auto all=abilityTable(in);
        const auto learned=in.set();
        out.row(list(all,[&](int i){return learned.count(i)>0;},commandsOnly));
    }else if(rule=="sorts"){
        const int order=in.next();
        const auto all=abilityTable(in);
        std::vector<std::vector<int>> taught;
        for(int job=0;job<20;++job)taught.push_back(in.some(20));
        auto listed=in.row();
        sort(listed,order,all,taught);
        out.row(listed);
    }else if(rule=="covers"){
        const auto innate=in.row();
        const int count=in.next();
        const auto cells=in.some(mostCells);
        const auto all=abilityTable(in);
        for(const int asked:in.row())out.number(covered(asked,innate,cells,count,all));
    }else return false;
    return true;
}
// The bag as the program keeps it: a count for every item and a list of places, in which the first empty one is taken.
struct ProgramsBag {
    std::vector<int> places;
    std::map<int,int> counts;
    ffdwear::Bag door(const ffdwear::Items& all){
        return {[this](int item){return counts[item];},
            [this,&all](int item){
                if(all.at(std::size_t(item)).kind==ffdwear::keepsake||counts[item]>=ffdwear::mostOfOne)return false;
                if(!counts[item]++){
                    const auto free=std::find(places.begin(),places.end(),0);
                    if(free==places.end())places.push_back(item);else *free=item;
                }
                return true;
            },
            [this](int item){if(!--counts[item])if(const auto there=std::find(places.begin(),places.end(),item);there!=places.end())*there=0;},
            [this]{std::vector<int> out;for(const int item:places)if(item)out.push_back(item);return out;}};
    }
    void read(Reader& in){places=in.row();for(int left=in.next();left>0;left-=2){const int item=in.next();counts[item]=in.next();}}
    void write(Writer out)const{
        auto lie=places;
        while(!lie.empty()&&!lie.back())lie.pop_back();
        out.row(lie);
        out.number((long long)counts.size()*2);
        for(const auto& [item,count]:counts){out.number(item);out.number(count);}
    }
};
bool wearing(const std::string& rule,Reader& in,Writer out){
    using namespace ffdwear;
    if(rule=="shown"){const int attack=in.next(),strength=in.next();out.number(shownAttack(attack,strength,in.next()));return true;}
    for(const char* one:{"maywear","open","holdsboth","wears","takesoff","strips","canstrip","arranges","strongest","counts"})if(rule==one){
        Wearer who;
        who.kinds=in.bits();who.jobClass=in.next();
        const auto lets=[](Wearer& to,int marks){to.bothHands=marks&ffdset::bothHands;to.twoWeapons=marks&ffdset::twoWeapons;};
        const int marks=in.next();
        lets(who,marks);
        who.fixed=in.bits();who.leftHanded=in.next();
        Items all(640);
        std::map<int,int> given; // what the ability an item brings says
        for(int left=in.next();left>0;left-=23){
            const int number=in.next();
            auto& it=all.at(std::size_t(number));
            it.kind=in.next();it.marks=in.next();it.jobs=in.bits();
            for(auto& v:it.strength)v=in.next();
            for(auto& v:it.lifts)v=in.next();
            it.element=in.next();it.half=in.next();it.none=in.next();it.absorbed=in.next();it.race=in.next();it.status=in.next();it.always=in.bits();it.effect=in.next();it.much=in.next();
            given[number]=in.next();
        }
        if(rule=="holdsboth"){out.number(holdsBoth(all,who,in.next()));return true;}
        Worn worn{};
        for(auto& item:worn)item=in.next();
        if(rule=="counts"){
            const int level=in.next();
            std::array<int,7> values{};
            for(auto& v:values)v=in.next();
            const auto remembered=in.some(5);
            if(marks&ffdset::recollects)for(std::size_t k=0;k<5;++k)values[k+2]=std::min(255,remembered[k]);
            ffdset::Abilities abilities(1);
            std::vector<int> chosen;
            for(int left=in.next();left>0;left-=3){ffdset::Ability a;a.lifts=in.next();a.plain=in.next();a.hundredths=in.next();chosen.push_back(int(abilities.size()));abilities.push_back(a);}
            const auto more=ffdset::gains(values,chosen,abilities);
            for(std::size_t k=0;k<7;++k)values[k]+=more[k];
            const auto never=in.bits();
            std::array<int,32> effects{};
            for(auto& v:effects)v=in.next();
            const auto t=totals({values[2],values[3],values[4],values[5],values[6]},level,who,worn,all,never,effects);
            out.number(std::min(9999,values[0]));out.number(std::min(999,values[1]));out.all(t.values);
            out.number(t.attack);out.number(t.accuracy);out.all(t.guards);
            for(const int v:{t.hitsWith,t.weakTo,t.halves,t.nothingFrom,t.healedBy,t.strongAgainst,t.guardsAgainst})out.number(v);
            for(const auto v:{t.gives,t.keepsOut,t.always})out.number(v);
            out.all(t.effects);
            for(const auto& hand:t.hand){out.number(hand.kind);out.number(hand.attack);out.number(hand.accuracy);}
            return true;
        }
        if(rule=="maywear"){const int part=in.next(),item=in.next();out.number(mayWear(all,who,worn,part,item,in.next()));return true;}
        if(rule=="open"){out.number(open(all,who,worn,in.next()));return true;}
        ProgramsBag kept;
        kept.read(in);
        auto bag=kept.door(all);
        if(rule=="canstrip"){out.number(canTakeAllOff(worn,bag));return true;}
        if(rule=="arranges"){
            const int part=in.next(),how=in.next();
            std::vector<int> can;
            for(const int item:bag.items())if(mayWear(all,who,worn,part,item))can.push_back(item);
            sort(can,how,all);
            out.row(can);
            return true;
        }
        if(rule=="wears"){const int part=in.next();out.number(wear(all,who,worn,bag,part,in.next())==Done::yes);}
        else if(rule=="takesoff")out.number(takeOff(all,worn,bag,in.next()));
        else if(rule=="strips")out.number(takeAllOff(all,who,worn,bag));
        else out.number(strongest(all,[&](const Worn& now){auto then=who;int sum=marks;for(const int item:now)if(item)sum|=given[item];lets(then,sum);return then;},worn,bag));
        out.all(worn);kept.write(out);
        return true;
    }
    return false;
}
// The Magic screen's lists, a spell cast from the menu, a thing used there.
ffduse::Spell spellIn(Reader& in){
    ffduse::Spell s;
    for(int* v:{&s.cost,&s.fills,&s.way,&s.basis,&s.formula,&s.power,&s.factor,&s.flags,&s.special,&s.event,&s.states,&s.mask})*v=in.next();
    return s;
}
bool magic(const std::string& rule,Reader& in,Writer out){
    if(rule=="commands"){
        const int side=in.next();
        const auto known=in.bits();
        const auto innate=in.row(),cells=in.row();
        const auto learned=in.set();
        ffdset::Abilities all;
        for(int left=in.next();left>0;left-=3){ffdset::Ability a;a.command=in.next();a.ranks=in.next();a.flags=in.next();all.push_back(a);}
        std::vector<ffdcast::Command> commands;
        std::vector<std::uint32_t> families;
        for(int left=in.next();left>0;left-=5){ffdcast::Command c;c.families=in.bits();c.lists=in.next();c.side=in.next();c.order=in.next();c.menu=in.next();commands.push_back(c);families.push_back(c.families);}
        const auto have=ffdset::families(innate,cells,int(cells.size()),all,families,[&](int id){return learned.count(id)>0;});
        const auto listed=ffdcast::commands(commands,side,have.set,have.learned,known);
        out.number((long long)listed.size()*2);
        for(const auto& c:listed){out.number(c.command);out.number(c.on);}
    }else if(rule=="spells"){
        ffdcast::Command c;
        c.families=in.bits();c.lists=in.next();c.menu=in.next();
        ffduse::Body who;
        who.states=in.bits();who.mp=in.next();
        const bool gate=in.next();
        std::vector<ffdcast::Spell> spells;
        std::vector<ffduse::Spell> does;
        for(int left=in.next();left>0;left-=7){
            ffdcast::Spell s;s.family=in.next();s.level=in.next();spells.push_back(s);
            ffduse::Spell d;d.marks=in.next();d.cost=in.next();d.special=in.next();d.states=in.next();d.mask=in.next();does.push_back(d);
        }
        const auto known=in.set(),open=in.set();
        const auto shown=ffdcast::list(c,spells,[&](int s){return known.count(s)>0;});
        out.number(shown.empty()?2:ffdcast::columns(c));
        out.row(shown);
        std::vector<int> can;
        for(std::size_t i=0;i<shown.size();++i)if(const int s=shown[i];s&&open.count(s)&&ffduse::able(does[std::size_t(s)],who)&&(does[std::size_t(s)].special!=ffduse::teleports||gate))can.push_back(int(i));
        out.row(can);
    }else if(rule=="opens"){
        ffdcast::Spell s;s.family=in.next();s.level=in.next();
        std::vector<std::uint32_t> levels;
        for(int left=in.next();left>0;--left)levels.push_back(in.bits());
        out.number(ffdcast::open(s,levels));
    }else if(rule=="chooses"){
        ffduse::Item i;
        for(int* v:{&i.kind,&i.use,&i.event,&i.spell,&i.marks,&i.much})*v=in.next();
        const bool save=in.next();
        out.number(ffduse::chosen(i,save,in.next()));
    }else if(rule=="casts"||rule=="uses"){
        const bool thing=rule=="uses";
        ffduse::Item i;
        if(thing)for(int* v:{&i.kind,&i.use,&i.event,&i.spell,&i.marks,&i.much})*v=in.next();
        const auto spell=spellIn(in);
        const bool pays=!thing&&in.next();
        const auto caster=std::size_t(in.next()),target=std::size_t(in.next());
        const bool all=in.next();
        std::array<int,2> own{};
        if(thing)for(auto& v:own)v=in.next();
        std::vector<ffduse::Body> party;
        for(int left=in.next();left>0;left-=9){
            ffduse::Body b;
            b.here=in.next();b.hp=in.next();b.mp=in.next();b.hpMost=in.next();b.mpMost=in.next();b.states=in.bits();b.level=in.next();b.intellect=in.next();b.mind=in.next();
            party.push_back(b);
        }
        std::vector<std::uint32_t> dice;
        for(int left=in.next();left>0;--left)dice.push_back(in.bits());
        std::size_t thrown=0;
        bool done=false;
        if(thing&&(i.use==ffduse::moreHp||i.use==ffduse::moreMp)){
            auto& mine=own[i.use==ffduse::moreMp];
            if(const auto more=ffduse::raises(i,party.at(target),mine)){mine+=*more;done=true;}
        }else done=ffduse::cast(spell,party,caster,target,all,[&]{return dice.at(thrown++);});
        if(done&&pays)ffduse::pay(party.at(caster),spell.cost);
        out.number(done);
        out.number((long long)party.size()*3);
        for(const auto& b:party){out.number(b.hp);out.number(b.mp);out.number(b.states);}
        if(thing)out.all(own);
        out.number((long long)thrown);
    }else return false;
    return true;
}
// Who stands where after a script has sent somebody, and what becomes of three bags.
bool story(const std::string& rule,Reader& in,Writer out){
    using namespace ffdparty;
    if(rule=="linesup"||rule=="comes"){
        auto places=in.some(8);
        Members members(24);
        for(auto& m:members){m.hp=in.next();m.states=in.bits();m.row=in.next();}
        if(rule=="linesup"){
            std::vector<std::pair<int,int>> line(5);
            for(auto& [who,row]:line){who=in.next();row=in.next();}
            lineUp(places,members,line);
        }else{
            Coming c;
            c.who=in.next();c.comes=in.next();c.keepsRow=in.next();c.row=in.next();c.named=in.next();c.place=in.next();c.insists=in.next();
            join(places,members,c);
        }
        out.all(places);
        for(const auto& m:members){out.number(m.hp);out.number(m.states);out.number(m.row);}
    }else if(rule=="leads"){ // the core's own part: the party and the bag in use change places with those that wait
        Game game;
        game.led=in.next();game.carried=in.next();
        for(int i=0;i<3;++i)game.parties.push_back(in.some(8));
        for(int i=0;i<3;++i){game.packs.emplace_back();game.packs.back().gil=std::uint32_t(100+i);}
        game.party.swap(game.parties[std::size_t(game.led)]);
        std::swap(game.gil,game.packs[std::size_t(game.carried)].gil);
        const bool party=in.next();const int to=in.next();
        const bool bag=in.next();const int with=in.next();
        if(party)lead(game,std::size_t(to));
        if(bag)carry(game,std::size_t(with));
        out.number(game.led);out.number(game.carried);
        for(int i=0;i<3;++i){
            check(i==game.led?game.parties[std::size_t(i)].empty():game.parties[std::size_t(i)].size()==8,"the party that is led lies among those that wait");
            check(i==game.carried?!game.packs[std::size_t(i)].gil&&game.gil==std::uint32_t(100+i):game.packs[std::size_t(i)].gil==std::uint32_t(100+i),"a bag lost its gil");
            out.all(i==game.led?game.party:game.parties[std::size_t(i)]);
        }
        const int seen=leader(game);
        out.number(!party?-1:seen<0?0:placeOf(game.party,seen)); // the original looks at the first place when nobody is there
    }else if(rule=="unites"){
        const auto gil=in.some(3);
        const int turned=in.next();
        std::array<int,18> uses{};
        for(auto& u:uses)u=in.next();
        std::vector<Thing> things(640);
        for(int left=in.next();left>0;left-=6){auto& t=things.at(std::size_t(in.next()));t.kind=in.next();t.use=in.next();t.marks=in.next();t.first=in.next();t.second=in.next();}
        std::array<Counts,3> bags;
        for(auto& bag:bags){
            bag.assign(640,0);
            for(int left=in.next();left>0;left-=2){const auto at=std::size_t(in.next());bag.at(at)=in.next();}
        }
        std::set<int> abilities,spells;
        for(auto* known:{&abilities,&spells})for(int i=0;i<3;++i)for(const int one:in.row())known->insert(one);
        merge(bags,things);
        const auto order=arranged(bags[0],things,uses,turned);
        out.number(together(gil[0],gil[1],gil[2]));
        out.number((long long)order.size()*2);
        for(const int one:order){out.number(one);out.number(bags[0][std::size_t(one)]);}
        out.row(abilities);out.row(spells);
        for(std::size_t i=1;i<3;++i)for(const int left:bags[i])check(left<=0,"a bag that was emptied has something left");
    }else return false;
    return true;
}
void program(const std::string& rule,Reader& in,Writer out){
    using namespace ffd;
    if(cells(rule,in,out)||wearing(rule,in,out)||magic(rule,in,out)||story(rule,in,out))return;
    const auto knows=[](const std::set<int>& known){return [&known](int i){return known.count(i)>0;};};
    if(rule=="gains"){
        Job job;job.flags=in.next();in.lessons(job);
        Progress now;now.level=in.next();now.most=in.next();now.points=in.next();
        const int more=in.next();
        const auto shared=in.set();
        auto abilities=in.set(),spells=in.set();
        const Learned learned{[&](int a){return shared.count(a)||abilities.count(a);},[&](int s){return spells.count(s)>0;},
            [&](int a){if(a>=0&&a<128)abilities.insert(a);},[&](int s){if(s>=0&&s<256)spells.insert(s);}};
        const auto gained=ffd::gain(job,now,more,learned);
        out.number(gained.rose);out.number(now.level);out.number(now.points);
        out.number((long long)gained.learned.size()*2);
        for(const auto& [kind,what]:gained.learned){out.number(kind);out.number(what);}
        out.row(abilities);out.row(spells);
    }else if(rule=="may"){
        Job job;job.flags=in.next();in.lessons(job);
        Progress now;now.level=in.next();now.most=in.next();
        out.number(canGain(job,now));
    }else if(rule=="worth"){
        const auto rows=in.some(3),shares=in.some(7);
        const int level=in.next();
        const auto own=in.some(7);
        for(std::size_t i=0;i<7;++i)out.number(worth(rows[std::min<std::size_t>(i,2)],shares[i],level,own[i],most[i]));
    }else if(rule=="slots"){
        const int number=in.next();
        Job job;job.slots=in.next();job.flags=in.next();in.lessons(job);
        out.number(slotsOf(job,number,in.next()));
    }else if(rule=="innate"){
        Job job;
        for(auto& a:job.innate)a=in.next();
        std::vector<Ability> abilities;
        for(int left=in.next();left>0;left-=3){Ability a;a.family=in.next();a.step=in.next();a.flags=in.next();abilities.push_back(a);}
        const auto learned=in.set();
        out.row(innate(job,abilities,knows(learned)));
    }else if(rule=="selects"){
        ffdset::Abilities abilities;
        for(int left=in.next();left>0;left-=6){ffdset::Ability a;a.cost=in.next();a.family=in.next();a.step=in.next();a.command=in.next();a.ranks=in.next();a.flags=in.next();abilities.push_back(a);}
        std::vector<std::uint32_t> families;
        for(auto left=in.next();left>0;--left)families.push_back(std::uint32_t(in.given.at(in.at++)));
        const auto learned=in.set();
        ffdset::Selection chosen;
        for(const int a:in.row())ffdset::take(chosen,a,abilities,families,knows(learned));
        out.row(chosen.chosen);out.all(chosen.opens);out.row(ffdset::commands(chosen,abilities));
    }else if(rule=="mastered"){
        const int side=in.next();
        std::vector<Job> jobs;std::vector<int> levels;
        for(int left=in.next();left>0;left-=3){Job j;j.flags=in.next();j.side=in.next();jobs.push_back(j);levels.push_back(in.next());}
        out.number(allMastered(jobs,[&](int i){return levels.at(std::size_t(i));},side));
    }else if(rule=="level"||rule=="adds"){
        std::vector<std::int32_t> totals;
        for(const int v:in.row())totals.push_back(v);
        const int experience=in.next();
        out.number(rule=="level"?levelOf(totals,experience):gained(totals,experience,in.next()));
    }else check(false,"a rule these tests do not know: "+rule);
}

// The providers, asked through the doors of the core.
void provider(const Rules& rules,const Rules& jobsAlone,const std::string& which,Reader& in,Writer out){
    const auto *levels=rules.levels();const auto* jobs=rules.jobs();const auto* set=rules.cells();
    check(levels&&jobs&&set,"the rules lack the door levels, jobs or cells");
    const auto at=[&](std::size_t i){const int v=rules.values().find(valueNames[i]);check(v>=0,std::string("the rules bring no value ")+valueNames[i]);return std::size_t(v);};
    const auto mark=[](std::vector<bool>& to,const std::vector<int>& what){to.assign(to.size(),false);for(const int i:what)to.at(std::size_t(i))=true;};
    const auto kinds=[&](const std::vector<Lesson>& learned){
        out.number((long long)learned.size()*2);
        for(const auto& l:learned){out.number(l.kind==Lesson::Kind::ability?1:l.kind==Lesson::Kind::spell?2:l.kind==Lesson::Kind::nothing?0:3);out.number(l.row);}
    };
    const auto states=[&](Game& game,int count){ // some of the characters, in the places of the party, and how they are
        for(auto& place:game.party)place=-1;
        for(int k=0;k<count;++k){
            auto& c=game.characters.at(std::size_t(game.party.at(std::size_t(k))=in.next()));
            c.level=in.next();c.job=in.next();
            const int at=in.next();
            if(std::size_t(c.job)<c.jobs.size())c.jobs[std::size_t(c.job)].level=at;
            c.hp=in.next();c.mp=in.next();c.mood=int(in.bits());
            mark(c.abilities,{});mark(c.spells,{});set->clear(c);
            for(auto& item:c.worn)item=-1;
        }
    };
    if(which=="ffd-use cast"||which=="ffd-use use"){
        auto game=rules.newGame();
        game.chance=in.bits();
        const int count=in.next();
        states(game,count);
        const auto* bag=rules.bag();
        int thing=0,who=0;
        std::string refused;
        if(which=="ffd-use cast"){
            const auto caster=std::size_t(in.next());
            Spell one;one.number=in.next();one.cost=in.next();one.all=1;
            const int spell=one.number;
            const auto target=std::size_t(in.next());
            refused=rules.cast(game,caster,one,spell,target,in.next());
        }else{
            thing=bag->number("items",in.next());
            const int target=in.next();
            who=game.party.at(std::size_t(target));
            for(auto& place:game.bag)place=BagPlace{};
            game.bag.at(0)={thing,2};
            refused=rules.use(game,thing,std::size_t(target));
        }
        out.number(refused.empty());
        for(int k=0;k<count;++k){const auto& c=game.characters[std::size_t(game.party[std::size_t(k)])];out.number(c.hp);out.number(c.mp);out.number(std::uint32_t(c.mood));}
        if(thing){const auto& c=game.characters[std::size_t(who)];out.number(c.added[at(0)]);out.number(c.added[at(1)]);out.number(bag->count(game,thing));}
        out.number(game.chance);
        return;
    }
    if(which=="ffd-use offers"||which=="ffd-use casts"){
        const auto* uses=rules.uses();
        std::vector<int> can;
        for(int i=0,many=in.next();i<many;++i)if(which=="ffd-use casts"?uses->casts(i):uses->offers(i))can.push_back(i);
        out.row(can);
        return;
    }
    if(which=="ffd-parties start"){
        const auto game=rules.newGame();
        const auto told=[&](std::vector<int> party){while(!party.empty()&&party.back()<0)party.pop_back();out.row(party);};
        for(std::size_t i=0;i<game.parties.size();++i)told(int(i)==game.led?game.party:game.parties[i]);
        std::set<int> back;
        for(const auto& one:game.characters)if(one.back)back.insert(one.row);
        out.row(back);
        return;
    }
    if(which=="ffd-parties story"){
        const auto& door=*rules.parties();const auto& bag=*rules.bag();
        auto game=rules.newGame();
        for(auto& one:game.characters){one.hp=1;one.mood=0;}
        game.known.assign(game.characters.size(),true); // whom the player has not met comes with full HP
        for(auto& place:game.bag)place=BagPlace{};
        game.gil=0;
        bool united=false;
        for(int left=in.next();left>0;left-=5){
            const int op=in.next(),a=in.next(),b=in.next(),k=in.next(),d=in.next();
            united=false;
            switch(op){
            case 0:rules.lead(game,std::size_t(a));break;
            case 1:rules.carry(game,std::size_t(a));break;
            case 2:{const bool in_=door.join(game,{a,k},b,d);check(in_==(std::find(game.party.begin(),game.party.end(),a)!=game.party.end()),"who came is not there, or who did not is");break;}
            case 3:door.leave(game,a);break;
            case 4:door.lineUp(game,{{a,b}});break;
            case 5:{auto& one=game.characters.at(std::size_t(a));one.hp=b;one.mood=k;break;}
            case 6:{const int number=bag.number("items",a);bag.take(game,number,bag.count(game,number));bag.add(game,number,b);break;}
            case 7:game.gil=std::uint32_t(a);break;
            case 8:rules.learnTogether(game,a?Lesson::Kind::spell:Lesson::Kind::ability,b);break;
            default:rules.unite(game);united=true;
            }
            for(const auto& one:game.characters)check(one.together.spells==game.together.spells&&one.together.abilities==game.together.abilities,"somebody does not know what all know who carry the bag");
        }
        out.number(game.led);out.number(game.carried);
        for(std::size_t i=0;i<game.parties.size();++i)out.all(int(i)==game.led?game.party:game.parties[i]);
        for(const auto& one:game.characters){out.number(one.hp);out.number(std::uint32_t(one.mood));out.number(one.back);}
        for(std::size_t i=0;i<game.packs.size();++i){
            const bool here=int(i)==game.carried;
            out.number(here?game.gil:game.packs[i].gil);
            std::map<int,int> there;
            for(const auto& place:here?game.bag:game.packs[i].bag)if(place.number>=0)there[place.number]=place.count;
            out.number((long long)there.size()*2);
            for(const auto& [number,count]:there){out.number(number-bag.kindOf(number)->first);out.number(count);}
            const auto& known=here?game.together:game.packs[i].together;
            out.row(known.abilities);out.row(known.spells);
        }
        Numbers order;
        if(united)for(const auto& place:game.bag)if(place.number>=0)order.push_back(place.number-bag.kindOf(place.number)->first);
        out.row(order);
        return;
    }
    auto c=rules.begin(in.next());
    const auto together=[&]{c.together.abilities=c.abilities;c.together.spells=c.spells;mark(c.together.abilities,in.row());mark(c.together.spells,in.row());}; // what all know who carry the bag
    const auto reaches=[&](int job,int level){c.job=job;if(std::size_t(job)<c.jobs.size())c.jobs[std::size_t(job)].level=level;}; // a job, at a level of it
    const auto commands=[&](const Worth& w){std::vector<int> menu;for(const auto& command:w.abilities.menu)if(command)menu.push_back(command->number);return menu;};
    if(which=="ffd-levels start"){
        out.number(c.level);out.number(c.experience);
        for(std::size_t i=0;i<7;++i)out.number(c.own[at(i)]);
    }else if(which=="ffd-levels experience")out.number(levels->experience(c.row,in.next()));
    else if(which=="ffd-levels level")out.number(levels->levelAt(c.row,std::uint32_t(in.next())));
    else if(which=="ffd-levels gain"){
        c.experience=std::uint32_t(in.next());c.level=levels->levelAt(c.row,c.experience);
        const int rose=levels->gain(c,std::uint32_t(in.next()),{});
        out.number(c.experience);out.number(c.level);out.number(rose);
    }else if(which=="ffd-jobs start"){
        out.number(c.job);out.number(c.jobs.at(0).most);out.number(jobs->changes(c));out.row(c.abilities);out.row(c.spells);
        for(const auto& j:c.jobs)check(!j.level&&!j.points&&j.most==c.jobs[0].most,"a job does not begin at nothing");
        check(!c.jobPoints,"JP at the beginning");
    }else if(which=="ffd-jobs offers"){
        auto game=rules.newGame();
        mark(game.jobs,in.row());
        out.row(jobs->offers(game,c));
    }else if(which=="ffd-jobs worth"){
        c.level=in.next();
        const int job=in.next();
        reaches(job,in.next());
        for(std::size_t i=0;i<7;++i)c.added[at(i)]=in.next();
        auto alone=c; // without what abilities and worn things add
        alone.worn.clear();
        alone.own.resize(jobsAlone.values().size());alone.added.resize(jobsAlone.values().size());
        const auto w=jobsAlone.worth(alone);
        for(std::size_t i=0;i<7;++i)out.number(w.values[at(i)]);
        out.number(jobs->slots(c));
    }else if(which=="ffd-jobs gain"||which=="ffd-parties gain"){
        c.job=in.next();
        auto& state=c.jobs.at(std::size_t(c.job));
        state.level=in.next();state.most=in.next();state.points=in.next();
        const int more=in.next();
        mark(c.abilities,in.row());mark(c.spells,in.row());
        if(which=="ffd-parties gain")together();
        const auto got=jobs->gain(c,more);
        out.number(state.level);out.number(state.points);out.number(got.levels);kinds(got.learned);out.row(c.abilities);out.row(c.spells);
    }else if(which=="ffd-jobs takes"||which=="ffd-parties takes"){
        const int job=in.next();
        const auto reached=in.some(ffd::heldJobs);
        for(std::size_t i=0;i<c.jobs.size();++i)c.jobs[i].level=reached[i];
        auto game=rules.newGame();
        mark(game.jobs,in.row());mark(c.abilities,in.row());mark(c.spells,in.row());
        if(which=="ffd-parties takes")together();
        jobs->take(game,c,job);
        check(c.job==job,"the job was not taken");
        out.row(c.abilities);out.row(c.spells);
    }else if(which=="ffd-jobs innate"){
        c.job=in.next();
        mark(c.abilities,in.row());
        out.row(jobs->innate(c));
    }else if(which=="ffd-abilities start")out.all(c.cells);
    else if(which=="ffd-abilities offers"){
        const int order=in.next();
        mark(c.abilities,in.row());
        out.row(set->offers(c,order));
    }else if(which=="ffd-abilities sets"){
        const int job=in.next();
        reaches(job,in.next());
        mark(c.abilities,in.row());
        set->clear(c);
        std::vector<int> begins;
        for(int left=in.next();left>0;left-=2){const int place=in.next();begins.push_back(set->set(c,std::size_t(place),in.next()));}
        out.all(c.cells);out.all(begins);
    }else if(which=="ffd-abilities active"){
        const int job=in.next();
        reaches(job,in.next());
        mark(c.abilities,in.row());
        c.cells=in.some(ffdset::mostCells);
        for(const int asked:in.row())out.number(set->active(c,asked));
    }else if(which=="ffd-abilities worth"||which=="ffd-parties worth"){
        c.level=in.next();
        const int job=in.next();
        reaches(job,in.next());
        mark(c.abilities,in.row());mark(c.spells,in.row());
        c.cells=in.some(ffdset::mostCells);
        for(auto& item:c.worn)item=-1;
        if(which=="ffd-parties worth")together();
        const auto w=rules.worth(c);
        for(std::size_t i=0;i<7;++i)out.number(w.values[at(i)]);
        out.row(commands(w));
        if(which=="ffd-parties worth")out.row(set->offers(c,0));
    }else if(which=="ffd-magic lists"){
        const int job=in.next();
        reaches(job,in.next());
        mark(c.abilities,in.row());mark(c.spells,in.row());
        c.cells=in.some(ffdset::mostCells);
        for(auto& item:c.worn)if(const int there=in.next();true)item=there?there:-1;
        const auto w=rules.worth(c);
        check(w.abilities.listsByCommand,"the lists do not say that they are a command's");
        out.number((long long)w.abilities.lists.size());
        for(const auto& list:w.abilities.lists){
            check(list.table=="magic"&&!list.first&&list.name==rules.name("commands",list.command),"a list says nothing of its table or command");
            out.number(list.command);out.number(list.on);out.number(list.columns);out.number((long long)list.places.size());
            for(const auto& s:list.places){out.number(s?s->number:0);out.number(s?s->cost:0);out.number(s?s->all:0);out.number(s?s->closed:0);}
        }
    }else if(which=="ffd-equipment start"){for(const int item:c.worn)out.number(std::max(0,item));
    }else if(which.rfind("ffd-equipment ",0)==0){
        const auto* door=rules.equipment();const auto* bag=rules.bag();
        check(door&&bag,"the rules lack the door equipment or items");
        const bool worth=which=="ffd-equipment worth";
        mark(c.abilities,{});mark(c.spells,{});
        if(worth)c.level=in.next();
        const int job=in.next();
        reaches(job,worth?in.next():0);
        if(worth){mark(c.abilities,in.row());mark(c.spells,in.row());}
        c.cells=in.some(ffdset::mostCells);
        for(auto& item:c.worn)if(const int there=in.next();true)item=there?there:-1;
        if(worth){
            const auto w=rules.worth(c);
            for(std::size_t i=0;i<7;++i)out.number(w.values[at(i)]);
            for(const char* name:{"attack","accuracy","defence","evasion","magic_defence","magic_evasion"})out.number(w.values[std::size_t(rules.values().need(name,"the test"))]);
            out.row(commands(w));
            return;
        }
        if(which=="ffd-equipment offers"){
            const auto place=std::size_t(in.next());
            const int order=in.next();
            auto can=door->among(c,place,in.row());
            for(const int item:can)check(door->mayWearNow(c,place,item),"one of many may be worn, and alone it may not");
            door->sort(can,place,order);
            out.row(can);
            return;
        }
        auto game=rules.newGame();
        for(auto& place:game.bag)place=BagPlace{};
        std::size_t next=0;
        for(int left=in.next();left>0;left-=2){const int item=in.next();game.bag.at(next++)={bag->number("items",item),in.next()};}
        const auto who=std::size_t(c.row);
        game.characters[who]=c;
        std::string refused;
        if(which=="ffd-equipment wear"){
            const auto place=std::size_t(in.next());
            const int item=in.next();
            const bool closed=!door->closed(c,place).empty();
            if(item&&item==c.worn[place])refused=door->mayWearNow(c,place,item)&&bag->count(game,bag->number("items",item))>0?"":"no"; // the core has nothing to do then
            else refused=rules.wear(game,int(who),place,item?item:-1);
            if(!item&&c.worn[place]<0&&closed)refused="no";
        }else if(which=="ffd-equipment strongest")refused=rules.strongest(game,int(who));
        else check(false,"a rule these tests do not know: "+which);
        out.number(refused.empty());
        for(const int item:game.characters[who].worn)out.number(std::max(0,item));
        Numbers there;
        for(const auto& place:game.bag)if(place.number>=0){there.push_back(place.number);there.push_back(place.count);}
        out.row(there);
    }else check(false,"a rule these tests do not know: "+which);
}
std::map<std::string,int> equalToVectors(const Rules& rules,const Rules& jobsAlone,const std::string& lines){
    std::map<std::string,int> equal;
    std::istringstream in(lines);
    for(std::string line;std::getline(in,line);){
        if(line.empty()||line[0]=='#')continue;
        std::istringstream words(line);
        std::string who,rule,word;
        words>>who>>rule;
        Numbers given,wanted,got;
        for(bool after=false;words>>word;){if(word=="=")after=true;else(after?wanted:given).push_back(std::stoll(word));}
        Reader read{given};
        if(who=="program")program(rule,read,{got});
        else if(rule=="lessons"){ // of a job, nobody's
            const int job=read.next();
            const auto taught=rules.jobs()->lessons(job);
            for(std::size_t i=0;i<taught.size();++i){
                const auto kind=taught[i].kind;
                check(taught[i].level==int(i)+1,"a lesson has another level than its place");
                got.insert(got.end(),{rules.jobs()->cost(job,int(i)),kind==Lesson::Kind::nothing?0:kind==Lesson::Kind::ability?1:kind==Lesson::Kind::spell?2:3,taught[i].row});
            }
        }else provider(rules,jobsAlone,who+" "+rule,read,{got});
        check(read.at==given.size(),"a vector is longer than its rule: "+line);
        if(got!=wanted){
            std::string said="not what the reference gives: "+line+"\n  here:";
            for(const auto v:got)said+=" "+std::to_string(v);
            throw std::runtime_error(said);
        }
        ++equal[who+" "+rule];
    }
    return equal;
}
}

// Battles of a field on made-up monsters: what cannot be fought to its end is refused before it begins, in words, and nothing of the game has changed.
void battles(const Module& module){
    auto all=module.tables.all();
    const int monsters=int(all.size()); // where the table of the monsters will stand
    const auto kindOf=[](const std::string& column){ // as providers.def lists them
        using K=ColumnKind;
        static const std::map<std::string,K> kinds{{"max_hp",K::u32},{"exp",K::u32},{"gil",K::u32},{"auto_timed",K::u32},{"add_status",K::u16},{"script",K::u16},{"main",K::i32},{"init",K::i32},{"counter",K::i32},{"monster",K::ref}};
        const auto at=kinds.find(column);
        return at==kinds.end()?K::u8:at->second;
    };
    const auto made=[&](const char* name,std::vector<std::pair<const char*,std::vector<long long>>> numbers,std::vector<std::string> names={}){
        Table t;t.name=name;t.rows=numbers.front().second.size();
        for(auto& [column,values]:numbers){Column c;c.name=column;c.kind=kindOf(column);if(c.kind==ColumnKind::ref)c.target=monsters;c.numbers.assign(values.begin(),values.end());t.columns.push_back(std::move(c));}
        if(!names.empty()){Column c;c.name="name";c.kind=ColumnKind::text;c.texts=std::move(names);t.columns.push_back(std::move(c));}
        return t;
    };
    const auto scripts=[&](const char* name,const char* key,const std::vector<std::pair<long long,std::vector<long long>>>& rows){
        std::vector<long long> who,none(rows.size(),-1);
        Column code;code.name="code";code.kind=ColumnKind::list;code.element=ColumnKind::i32;code.starts={0};
        for(const auto& [n,c]:rows){who.push_back(n);code.numbers.insert(code.numbers.end(),c.begin(),c.end());code.starts.push_back(std::uint32_t(code.numbers.size()));}
        auto t=made(name,{{key,who},{"main",std::vector<long long>(rows.size(),0)},{"init",none},{"counter",none}});
        t.columns.push_back(std::move(code));
        return t;
    };
    // What the example lacks for battles is filled with nothing, in the kinds providers.def lists.
    std::istringstream listed(listColumns());
    for(std::string provider,table,column,kind;listed>>provider>>table>>column>>kind;){
        const auto at=std::find_if(all.begin(),all.end(),[&](const Table& t){return t.name==table;});
        if(provider!="ffd-battle"||at==all.end()||at->find(column))continue;
        Column c;c.name=column;c.kind=kind=="u8"?ColumnKind::u8:kind=="u16"?ColumnKind::u16:ColumnKind::u32;c.numbers.assign(at->rows,0);
        check(kind=="u8"||kind=="u16"||kind=="u32","a column of another kind is missing: "+table+"."+column);
        at->columns.push_back(std::move(c));
    }
    // Two spells: one that hurts, which the rules know, and one that does what they do not.
    constexpr int known=1,strange=2;
    for(auto& t:all)if(t.name=="magic")for(auto& c:t.columns){
        for(const auto& [name,value]:std::map<std::string,int>{{"effect_kind",1},{"effect_cat",1},{"formula",1},{"power",10},{"hit",100},{"factor",1}})if(c.name==name)c.numbers.at(known)=value;
        for(const char* name:{"effect_kind","status_mode"})if(c.name==name)c.numbers.at(strange)=0;
    }
    // Monsters: 0 strikes and gives the battle up, 1 has no script, 2 begins with a status, 3 may cast what is not supported, 4 casts what is and has won.
    const std::vector<long long> ones(5,1),hundred(5,100),nought(5,0);
    std::vector<std::pair<const char*,std::vector<long long>>> columns;
    for(const char* c:{"spd_min","spd_max","level","max_hp"})columns.push_back({c,ones});
    for(const char* c:{"weapon_atk","power","hit"})columns.push_back({c,hundred});
    for(const char* c:{"phys_taken_pct","mag_taken_pct"})columns.push_back({c,hundred});
    for(const char* c:{"defense","evade","mdef","mevade","magic_stat","elem_weak","elem_half","elem_null","elem_absorb","race","exp","gil","ap","auto_timed","flags"})columns.push_back({c,nought});
    columns.push_back({"add_status",{0,0,4,0,0}});
    all.push_back(made("monsters",columns,{"Striker","Silent","Cursed","Strange","Caster"}));
    const auto casts=[](long long n){return std::vector<long long>{10,2,0,0,-1,100,1,n,0,-1,70,4105,0,0,-1,240,0,0,0,-1};};
    const std::vector<long long> strikes{10,2,0,0,-1,100,0,1,0,-1,70,4104,0,0,-1,240,0,0,0,-1};
    all.push_back(scripts("monster_scripts","monster",{{0,strikes},{2,strikes},{3,casts(strange)},{4,casts(known)}}));
    all.push_back(scripts("formation_scripts","script",{{1000,{255,0,0,0,-1}}}));
    const Tables tables(std::move(all));
    const Rules rules(module.ruleset,tables);
    check(rules.actions(),"the made-up monsters bring no battles");
    check(!rules.actions()->roams(),"battles on the way come before all of them can be fought");
    auto game=rules.newGame();
    const auto met=[&](std::vector<Met::Enemy> enemies,int script=0){Met m;m.battle=77;m.enemies=std::move(enemies);m.script=script;m.initiative=1;return m;};
    const auto refused=[&](const Met& m){
        const auto before=game;
        const auto why=refusal([&]{rules.fight(game,m,128);});
        check(sameGame(before,game)&&before.chance==game.chance,"a battle that is refused or only begun has changed the game");
        return why;
    };
    const auto says=[&](const Met& m,const std::string& words){const auto why=refused(m);check(why.find("Battle 77 cannot be fought: ")==0&&why.find(words)!=std::string::npos,"\""+words+"\" was expected: "+why);};
    says(met({}),"it has 0 monsters");
    says(met(std::vector<Met::Enemy>(9,{0,0,0,0})),"it has 9 monsters");
    says(met({{0,0,0,0}},5),"its own script 5");
    says(met({{5,0,0,0}}),"monster 5 is not in the module");
    says(met({{0,0,0,0},{1,0,0,0}}),"the script of monster 1");
    says(met({{0,0,0,1}}),"monster 0 stands");
    says(met({{2,0,0,0}}),"monster 2 has statuses");
    says(met({{4,0,0,0},{3,0,0,0}}),"monster 3 may cast ");
    // What is supported is fought to its end.
    for(const auto& [m,how]:{std::pair{met({{0,0,0,0}},1000),Battle::End::won},std::pair{met({{4,0,0,0}}),Battle::End::lost}}){
        auto fight=rules.fight(game,m,128);
        for(int i=0;i<20000&&fight->end()==Battle::End::no;++i){fight->tick(false);while(fight->act()){}}
        check(fight->end()==how,"a battle that can be fought does not end as its monster's script says");
    }
    std::cout<<"battles of a field: 8 refused in words, 2 fought to their end\n";
}
int main(int argc,char** argv){
    try{
        const bool any=argc==4&&std::string(argv[1])=="--vectors";
        check(argc==4,"usage: seraph_neutral_ffd_tests FIXTURE_FOLDER VECTORS PROGRAM   or   --vectors MODULE_FOLDER VECTORS");
        const auto module=loadModule(argv[any?2:1]);
        const Rules rules(module.ruleset,module.tables);
        auto fewer=module.ruleset;
        fewer.chosen.erase(std::remove_if(fewer.chosen.begin(),fewer.chosen.end(),[](const auto& c){return c.second=="ffd-abilities"||c.second=="ffd-equipment"||c.second=="ffd-magic";}),fewer.chosen.end());
        const Rules jobsAlone(fewer,module.tables);
        auto equal=equalToVectors(rules,jobsAlone,text(argv[any?3:2]));
        if(!any)for(const auto& [rule,cases]:equalToVectors(rules,jobsAlone,text(argv[3])))equal[rule]+=cases;
        for(const auto& [rule,cases]:equal)std::cout<<rule<<": "<<cases<<" cases equal\n";
        if(any)return 0;
        for(const char* rule:{"program gains","program may","program worth","program slots","program innate","program selects","program mastered","program level","program adds",
                              "ffd-levels start","ffd-levels experience","ffd-levels level","ffd-levels gain","ffd-jobs start","ffd-jobs offers","ffd-jobs lessons","ffd-jobs worth","ffd-jobs gain","ffd-jobs takes","ffd-jobs innate",
                              "program sets","program joins","program releases","program fits","program above","program lists","program sorts","program covers",
                              "program maywear","program open","program holdsboth","program shown","program wears","program takesoff","program strips","program canstrip","program arranges","program strongest","program counts",
                              "ffd-abilities start","ffd-abilities offers","ffd-abilities sets","ffd-abilities active","ffd-abilities worth",
                              "ffd-equipment start","ffd-equipment offers","ffd-equipment wear","ffd-equipment strongest","ffd-equipment worth",
                              "program commands","program spells","program opens","program casts","program uses","program chooses","ffd-magic lists","ffd-use casts","ffd-use offers","ffd-use cast","ffd-use use",
                              "program linesup","program comes","program leads","program unites","ffd-parties start","ffd-parties story","ffd-parties gain","ffd-parties takes","ffd-parties worth"})
            check(equal.count(rule)==1,std::string("no vectors for ")+rule);

        // A new game: nobody has a job but Jobless, and the menu offers no other until the story, or the cheat, brings them.
        const auto& jobs=*rules.jobs();
        const auto hp=std::size_t(rules.values().need("hp","the test"));
        auto game=rules.newGame();
        check(game.party.size()==6&&rules.fighting(game)==4&&game.party[2]==2&&game.party[3]==-1&&game.characters[0].job==1,"the party of the example is not the card's");
        for(const auto& c:game.characters){const auto w=rules.worth(c);check(c.hp==w.values[hp]&&c.hp>0,"a character does not begin with full HP");}
        check(jobs.offers(game,game.characters[0])==std::vector<int>{1},"a new game offers more than being without a job");
        check(rules.change(game,0,2)=="That job cannot be taken."&&rules.change(game,0,1)=="This character already has that job."&&rules.change(game,5,2)=="This character cannot change jobs.","a job was not refused in words");
        rules.everything(game);
        const auto ann=[&]()->Character&{return game.characters[0];}; // asked anew: a change puts another game in its place
        check(jobs.offers(game,ann()).size()>5&&jobs.offers(game,game.characters[5]).empty(),"the cheat's jobs are not offered");
        const int before=ann().hp;
        const auto refused=rules.change(game,0,2);
        check(refused.empty()&&ann().job==2,"a job that is offered was refused: "+refused);
        const int more=rules.worth(ann()).values[hp];
        check(more>before&&ann().hp==before,"another job changed the HP there are, or not the most");
        ann().hp=more;
        check(rules.change(game,0,1).empty()&&ann().hp==before,"more HP than the most there is were kept");
        // A level more for a point, to twenty; what every job mastered brings comes once.
        const int start=ann().jobs[2].most,points=ann().jobPoints;
        while(jobs.raise(ann(),2)){}
        check(ann().jobs[2].most==jobs.topLevel()&&ann().jobPoints==points-(jobs.topLevel()-start)&&!jobs.raise(ann(),1),"a job is raised further than it goes, or for nothing");
        check(jobs.mastered(ann()).empty(),"every job was mastered at once");
        const int slots=jobs.slots(ann());
        for(std::size_t i=2;i<ann().jobs.size();++i)ann().jobs[i].level=jobs.topLevel();
        check(!jobs.mastered(ann()).empty()&&jobs.mastered(ann()).empty()&&jobs.slots(ann())==std::min(slots+2,6),"what mastering every job brings does not come once");
        // Abilities in cells: of a job without levels four. What is set lifts the most HP, lies over what it costs, goes with the next job.
        const auto& set=*rules.cells();
        using Kind=CellsDoor::Place::Kind;
        ann().job=1;ann().jobs[1].level=0;
        set.clear(ann());
        const auto most=[&]{return rules.worth(game,0).values[hp];};
        const auto kinds=[&]{std::string all;for(const auto& p:set.places(ann()))all+=p.kind==Kind::fixed?'f':p.kind==Kind::covered?'c':p.ability<0?'-':'o';return all;};
        for(const int learned:{7,8,9})ann().abilities[std::size_t(learned)]=true;
        const int plain=most();
        check(kinds()=="----"&&!set.active(ann(),7),"the cells of somebody without a job");
        check(rules.place(game,0,3,7)==3&&most()==plain+plain*20/100&&set.active(ann(),7)&&kinds()=="---o","an ability in a cell does not lift the HP by its share");
        check(rules.place(game,0,2,8)==0&&kinds()=="occo","what does not fit goes up to where it does");
        check(rules.place(game,0,3,8)==-1&&kinds()=="occo","what fits nowhere was set");
        check(rules.place(game,0,1,9)==1&&kinds()=="-o-o","what lies in the way goes as a whole");
        check(rules.worth(game,0).values[std::size_t(rules.values().need("mind","the test"))]==10,"who remembers has a new game's ten");
        ann().hp=most();
        check(rules.place(game,0,3,-1)==3&&kinds()=="-o--"&&ann().hp==plain,"a cell is emptied, and no more HP kept than the most");
        check(rules.change(game,0,2).empty()&&kinds().find('o')==std::string::npos,"another job begins with empty cells");
        auto& ben=game.characters[1];
        check(jobs.teach(ben)>5&&jobs.teach(ben)==0&&set.offers(ben,0).size()>2,"the cheat teaches what the jobs teach, once");
        // What is worn: a weapon for two hands sends the shield back to the bag; a full bag refuses in words, and nothing has changed.
        const auto& door=*rules.equipment();
        const auto& bag=*rules.bag();
        const auto named=[&](const std::string& name){
            const auto& items=module.tables.table("items").column("name",ColumnKind::text).texts;
            const auto at=std::find(items.begin(),items.end(),name);
            check(at!=items.end(),"the example has no "+name);
            return int(at-items.begin());
        };
        const auto held=[&](int item){return bag.count(game,bag.number("items",item));};
        check(held(named("Iron Bow"))>90&&!held(named("Old Star")),"the cheat's bag lacks a thing of the game, or holds one it never gives");
        check(rules.change(game,0,1).empty()&&rules.undress(game,0).empty(),"all could not be taken off");
        for(const int item:ann().worn)check(item<0,"something is worn still");
        const int bow=named("Iron Bow"),shield=named("Iron Shield"),knife=named("Iron Knife"),giver=named("Giver");
        for(const int item:{bow,shield,knife,giver})if(held(item)>90)bag.take(game,item,held(item)-5);
        const auto wearable=[&](std::size_t place,int item){return door.mayWearNow(ann(),place,item);};
        check(wearable(0,bow)&&wearable(1,shield)&&!wearable(0,named("Iron Cap"))&&!wearable(2,bow),"who has no job may not wear what they may");
        check(rules.wear(game,0,1,shield).empty()&&held(shield)==4&&rules.wear(game,0,0,bow).empty()&&held(shield)==5&&held(bow)==4&&ann().worn[1]<0,"the shield did not go back for the bow");
        check(!door.closed(ann(),1).empty()&&!wearable(1,shield)&&rules.wear(game,0,1,shield)==door.closed(ann(),1),"beside a bow something else is held");
        check(rules.wear(game,0,0,knife).empty()&&rules.wear(game,0,1,knife)=="That cannot be worn there by this character.","two weapons are held without the ability");
        // The ring brings the ability to hold two; without it the second hand may not take one.
        check(rules.wear(game,0,4,giver).empty()&&rules.cells()->lets(ann()).twoWeapons&&wearable(1,knife)&&rules.wear(game,0,1,knife).empty()&&held(knife)==3,"the ability a ring brings does nothing");
        bag.add(game,knife,96);
        const auto before2=ann().worn;
        check(held(knife)==99&&rules.wear(game,0,0,-1)=="The bag has no room for what is worn now."&&!door.canHoldAll(game,0)&&!rules.strongest(game,0).empty()&&!rules.undress(game,0).empty()&&!rules.change(game,0,2).empty()&&ann().worn==before2,"a full bag");
        rules.everything(game);
        check(held(knife)==97&&door.canHoldAll(game,0)&&ann().worn==before2,"the cheat made no room for what is worn");
        check(rules.strongest(game,0).empty(),"the strongest could not be worn");
        const auto best=ann().worn;
        check(best[0]>=0&&best[2]>=0&&best[3]>=0&&best[4]>=0&&rules.strongest(game,0).empty()&&ann().worn==best,"the strongest is not the same twice, or a place stayed empty");
        // What the story fixed cannot be changed, and stays on.
        const auto& guest=game.characters[5];
        const int coat=guest.worn[3];
        check(coat>=0&&rules.wear(game,5,3,-1)=="This place cannot be changed."&&rules.undress(game,5).empty()&&game.characters[5].worn[3]==coat,"what is fixed was taken off");
        // Magic: a spell that is known is listed, and can be cast when an ability that is set opens it.
        auto magic=rules.newGame();
        const auto row=[&](const char* table,const std::string& name){
            const auto& all=module.tables.table(table).column("name",ColumnKind::text).texts;
            const auto at=std::find(all.begin(),all.end(),name);
            check(at!=all.end(),"the example has no "+name);
            return int(at-all.begin());
        };
        auto& one=magic.characters[0];auto& two=magic.characters[1];
        const int mend=row("magic","Mend"),wake=row("magic","Wake"),croak=row("magic","Croak"),gate=row("magic","Gate"),opens=4; // the ability
        const auto spellOf=[&](int number){
            const auto w=rules.worth(magic,0);
            for(const auto& list:w.abilities.lists)for(const auto& s:list.places)if(s&&s->number==number)return std::pair(list.on,*s);
            throw std::runtime_error("the spell is not listed");
        };
        set.clear(one);
        one.spells.at(std::size_t(mend))=true;
        check(!spellOf(mend).first&&spellOf(mend).second.closed&&rules.stops(magic,0,spellOf(mend).second,mend)=="No ability that is set opens it.","a spell nothing opens can be cast");
        check(rules.cast(magic,0,spellOf(mend).second,mend,1,false)=="No ability that is set opens it.","a spell nothing opens was cast");
        check(rules.place(magic,0,0,opens)==0&&spellOf(mend).first&&!spellOf(mend).second.closed&&spellOf(mend).second.cost==3,"the ability opens nothing");
        const auto spell=[&](int number){auto s=spellOf(mend).second;s.number=number;s.cost=2;return s;};
        const auto mostOf=[&](int who){auto c=magic.characters[std::size_t(who)];c.hp=9999;return rules.worth(c).hp;};
        one.mp=9999;one.mp=rules.worth(one).mp;
        const int mp=one.mp;
        check(mp>20&&rules.cast(magic,0,spellOf(mend).second,mend,1,false)=="It would do nothing."&&one.mp==mp,"who is well was healed, or it was paid for");
        two.hp=1;
        check(rules.cast(magic,0,spellOf(mend).second,mend,1,false).empty()&&two.hp>1&&two.hp<=mostOf(1)&&one.mp==mp-3,"Mend does not mend");
        two.hp=1;one.hp=1;
        check(rules.cast(magic,0,spellOf(mend).second,mend,1,true).empty()&&two.hp>1&&one.hp>1&&one.mp==mp-6,"on everybody it is paid more than once, or not for everybody");
        two.hp=0;
        check(rules.cast(magic,0,spellOf(mend).second,mend,1,false)=="It would do nothing."&&rules.cast(magic,0,spell(wake),wake,1,false).empty()&&two.hp>=mostOf(1)/16,"who is down is not woken by Wake alone");
        check(rules.cast(magic,0,spell(croak),croak,0,false).empty()&&rules.uses()->moods(one)==std::vector<std::string>{"Toad"}&&rules.stops(magic,0,spellOf(mend).second,mend)=="A toad cannot cast that.","a toad casts, or is none");
        check(rules.cast(magic,0,spell(croak),croak,0,false).empty()&&rules.uses()->moods(one).empty(),"a toad cannot undo it");
        one.mood=8;check(rules.stops(magic,0,spellOf(mend).second,mend)=="Who is silenced cannot cast.","who is silenced casts");
        one.mood=0;one.mp=2;check(rules.stops(magic,0,spellOf(mend).second,mend)=="There are not enough MP.","a spell without MP");
        check(rules.stops(magic,0,spell(gate),gate)=="That is not built yet.","a way out that is not there");
        // Things: one of the party, everybody, more HP for good, and what belongs to the game's events.
        const auto have=[&](const char* name){const int number=rules.bag()->number("items",row("items",name));rules.bag()->add(magic,number,1);return number;};
        two.hp=1;const int tea=have("Tea");
        check(rules.use(magic,tea,1).empty()&&two.hp==std::min(101,mostOf(1))&&!rules.bag()->count(magic,tea),"Tea does not warm");
        for(int i=0;i<3;++i)magic.characters[std::size_t(i)].hp=1;
        check(rules.use(magic,have("Iron Star"),0).empty()&&one.hp>1&&two.hp>1&&magic.characters[2].hp>1,"what is for everybody is not");
        const int before3=mostOf(1),star=have("Silver Star");
        check(rules.use(magic,star,1).empty()&&mostOf(1)>before3,"the most HP did not rise");
        magic.savePoint=false;
        const int tent=have("Iron Key");
        check(rules.use(magic,tent,0)=="That needs a save point.","a tent anywhere");
        magic.savePoint=true;
        check(!rules.uses()->lacks(row("items","Iron Key")).empty()&&!rules.uses()->lacks(row("items","Wooden Key")).empty()&&rules.uses()->lacks(row("items","Tea")).empty()&&rules.uses()->lacks(row("items","Iron Sword")).empty(),"what is not built does not say so");
        check(rules.use(magic,tent,0)=="That is not built yet."&&rules.bag()->count(magic,tent)==1&&rules.use(magic,have("Wooden Key"),0)=="That is not built yet."&&rules.use(magic,have("Iron Sword"),0)=="That cannot be used here.","what is not built was used");
        // The cheat: every spell there is to learn, and none of the enemies'.
        check(rules.teachAll(magic,1)>10&&!rules.teachAll(magic,1)&&two.spells.at(std::size_t(mend))&&jobs.learnable(mend)&&!jobs.learnable(croak),"the cheat teaches too much or too little");
        // What names a thing that is not there is refused in words.
        const auto broken=[&](const char* table,const char* column,long long value){
            auto tables=module.tables;
            for(const auto& t:tables.all())if(t.name==table)const_cast<Column*>(t.find(column))->numbers[1]=value;
            return refusal([&]{Rules r(module.ruleset,tables);r.newGame();});
        };
        check(broken("jobs","innate_1",9999).find("names an ability")!=std::string::npos,"an ability that is not there was not refused");
        check(broken("abilities","command",250).find("names a command")!=std::string::npos,"a command that is not there was not refused");
        // Parties: whom the player has not met joins when their party is led; what is learned together is new once, and goes with the bag.
        auto story=rules.newGame();
        const auto there=story.parties.at(1);
        check(!story.known.at(std::size_t(there.at(0))),"somebody of the other party is known from the beginning");
        rules.lead(story,1);
        check(story.party==there&&story.known.at(std::size_t(there[0]))&&story.characters[std::size_t(there[0])].hp==rules.worth(story,there[0]).hp&&story.parties[1].empty()&&story.parties[0].size()==there.size(),"who is led has not joined");
        using Lesson=seraph::neutral::Lesson::Kind;
        check(rules.learnTogether(story,Lesson::spell,mend)&&!rules.learnTogether(story,Lesson::spell,mend)&&!rules.learnTogether(story,Lesson::spell,-1)&&!rules.learnTogether(story,Lesson::spell,100000),"what is known together already is new again");
        check(story.characters[0].together.spells.at(std::size_t(mend))&&!story.characters[0].spells[std::size_t(mend)],"what is known together is not told, or learned by one");
        rules.carry(story,2);
        check(!story.characters[0].together.spells.at(std::size_t(mend))&&rules.learnTogether(story,Lesson::ability,7),"what is known together does not stay with its bag");
        rules.unite(story);
        check(story.carried==0&&story.characters[0].together.spells.at(std::size_t(mend))&&story.characters[0].together.abilities.at(7)&&rules.learnTogether(story,Lesson::spell,mend,false)&&!story.characters[0].together.spells.at(std::size_t(mend)),"what is known together was lost when all bags became one, or cannot be forgotten");
        // A table of parties with somebody twice, who is nobody, or who stands in no row, is refused.
        const auto line=[&](auto&& change){
            auto tables=module.tables;
            for(const auto& t:tables.all())if(t.name=="parties")change(*const_cast<Column*>(t.find("members")),*const_cast<Column*>(t.find("back")));
            return refusal([&]{Rules r(module.ruleset,tables);r.newGame();});
        };
        const std::string twice="has somebody twice, or who is no character, in row 0";
        check(line([](Column&,Column&){}).empty(),"the example's own parties are refused");
        check(line([](Column& m,Column&){m.numbers[1]=m.numbers[0];}).find(twice)!=std::string::npos,"somebody who stands there twice");
        check(line([&](Column& m,Column&){m.numbers[1]=(long long)module.tables.table("characters").rows;}).find(twice)!=std::string::npos&&line([](Column& m,Column&){m.numbers[1]=-2;}).find(twice)!=std::string::npos,"who is no character");
        check(line([](Column&,Column& b){for(std::size_t i=1;i<b.starts.size();++i)--b.starts[i];}).find("in which row they stand, in row 0")!=std::string::npos,"who stands in no row");
        battles(module);
        std::cout<<"the providers of Dimensions are what the original and its reference say\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
