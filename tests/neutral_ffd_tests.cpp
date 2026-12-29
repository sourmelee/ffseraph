// The providers of Final Fantasy Dimensions (src/neutral/providers/ffd-*)
// against FFOracle, tools/ffd_module_vectors.py: each line is a rule, what
// goes in, "=", what must come out. Lines that begin with "program" are the
// original program's own answers on made-up tables (its ARM oracle); the
// others are those of FFOracle's reference, equal to the program on them.
//
//   seraph_neutral_ffd_tests FIXTURE_FOLDER VECTORS PROGRAM   the example with made-up tables, and what is refused
//   seraph_neutral_ffd_tests --vectors MODULE_FOLDER VECTORS   any module (the owner's built one, on his machine)
#include "neutral/module.h"
#include "neutral/providers/ffd-jobs/rules.h"
#include "neutral/providers/ffd-levels/rules.h"
#include "neutral/rules.h"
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
    int next(){check(at<given.size(),"a vector is too short");return int(given[at++]);}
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
void program(const std::string& rule,Reader& in,Writer out){
    using namespace ffd;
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
    }else if(rule=="innate"||rule=="selects"){
        Job job;
        if(rule=="innate")for(auto& a:job.innate)a=in.next();
        std::vector<Ability> abilities;
        for(int left=in.next();left>0;left-=rule=="innate"?3:6){
            Ability a;
            if(rule=="selects")a.cost=in.next();
            a.family=in.next();a.step=in.next();
            if(rule=="selects"){a.command=in.next();a.ranks=in.next();}
            a.flags=in.next();
            abilities.push_back(a);
        }
        if(rule=="innate"){const auto learned=in.set();out.row(innate(job,abilities,knows(learned)));return;}
        std::vector<std::uint32_t> families;
        for(auto left=in.next();left>0;--left)families.push_back(std::uint32_t(in.given.at(in.at++)));
        const auto learned=in.set();
        Selection chosen;
        for(const int a:in.row())take(chosen,a,abilities,families,knows(learned));
        out.row(chosen.chosen);out.all(chosen.opens);out.row(commands(chosen,abilities));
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
void provider(const Rules& rules,const std::string& which,Reader& in,Writer out){
    const auto *levels=rules.levels();const auto* jobs=rules.jobs();
    check(levels&&jobs,"the rules lack the door levels or jobs");
    const auto at=[&](std::size_t i){const int v=rules.values().find(valueNames[i]);check(v>=0,std::string("the rules bring no value ")+valueNames[i]);return std::size_t(v);};
    const auto mark=[](std::vector<bool>& to,const std::vector<int>& what){to.assign(to.size(),false);for(const int i:what)to.at(std::size_t(i))=true;};
    const auto kinds=[&](const std::vector<Lesson>& learned){
        out.number((long long)learned.size()*2);
        for(const auto& l:learned){out.number(l.kind==Lesson::Kind::ability?1:l.kind==Lesson::Kind::spell?2:l.kind==Lesson::Kind::nothing?0:3);out.number(l.row);}
    };
    auto c=rules.begin(in.next());
    if(which=="ffd-levels start"){
        out.number(c.level);out.number(c.experience);
        for(std::size_t i=0;i<7;++i)out.number(c.own[at(i)]);
    }else if(which=="ffd-levels experience")out.number(levels->experience(c.row,in.next()));
    else if(which=="ffd-levels level")out.number(levels->levelAt(c.row,std::uint32_t(in.next())));
    else if(which=="ffd-levels gain"){
        c.experience=std::uint32_t(in.next());c.level=levels->levelAt(c.row,c.experience);
        const int rose=levels->gain(c,std::uint32_t(in.next()));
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
        c.level=in.next();c.job=in.next();
        const int level=in.next();
        if(std::size_t(c.job)<c.jobs.size())c.jobs[std::size_t(c.job)].level=level;
        for(std::size_t i=0;i<7;++i)c.added[at(i)]=in.next();
        const auto w=rules.worth(c);
        for(std::size_t i=0;i<7;++i)out.number(w.values[at(i)]);
        out.number(jobs->slots(c));
    }else if(which=="ffd-jobs gain"){
        c.job=in.next();
        auto& state=c.jobs.at(std::size_t(c.job));
        state.level=in.next();state.most=in.next();state.points=in.next();
        const int more=in.next();
        mark(c.abilities,in.row());mark(c.spells,in.row());
        const auto got=jobs->gain(c,more);
        out.number(state.level);out.number(state.points);out.number(got.levels);kinds(got.learned);out.row(c.abilities);out.row(c.spells);
    }else if(which=="ffd-jobs takes"){
        const int job=in.next();
        const auto reached=in.some(ffd::heldJobs);
        for(std::size_t i=0;i<c.jobs.size();++i)c.jobs[i].level=reached[i];
        auto game=rules.newGame();
        mark(game.jobs,in.row());mark(c.abilities,in.row());mark(c.spells,in.row());
        jobs->take(game,c,job);
        check(c.job==job,"the job was not taken");
        out.row(c.abilities);out.row(c.spells);
    }else if(which=="ffd-jobs can"){
        c.job=in.next();
        mark(c.abilities,in.row());mark(c.spells,in.row());
        out.row(jobs->innate(c));
        std::vector<int> menu;
        for(const auto& command:rules.worth(c).abilities.menu)if(command)menu.push_back(command->number);
        out.row(menu);
    }else check(false,"a rule these tests do not know: "+which);
}
std::map<std::string,int> equalToVectors(const Rules& rules,const std::string& lines){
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
        }else provider(rules,who+" "+rule,read,{got});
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

int main(int argc,char** argv){
    try{
        const bool any=argc==4&&std::string(argv[1])=="--vectors";
        check(argc==4,"usage: seraph_neutral_ffd_tests FIXTURE_FOLDER VECTORS PROGRAM   or   --vectors MODULE_FOLDER VECTORS");
        const auto module=loadModule(argv[any?2:1]);
        const Rules rules(module.ruleset,module.tables);
        auto equal=equalToVectors(rules,text(argv[any?3:2]));
        if(!any)for(const auto& [rule,cases]:equalToVectors(rules,text(argv[3])))equal[rule]+=cases;
        for(const auto& [rule,cases]:equal)std::cout<<rule<<": "<<cases<<" cases equal\n";
        if(any)return 0;
        for(const char* rule:{"program gains","program may","program worth","program slots","program innate","program selects","program mastered","program level","program adds",
                              "ffd-levels start","ffd-levels experience","ffd-levels level","ffd-levels gain","ffd-jobs start","ffd-jobs offers","ffd-jobs lessons","ffd-jobs worth","ffd-jobs gain","ffd-jobs takes","ffd-jobs can"})
            check(equal.count(rule)==1,std::string("no vectors for ")+rule);

        // A new game: nobody has a job but Jobless, and the menu offers no other until the story, or the cheat, brings them.
        const auto& jobs=*rules.jobs();
        const auto hp=std::size_t(rules.values().need("hp","the test"));
        auto game=rules.newGame();
        check(game.party.size()==4&&game.party[2]==2&&game.party[3]==-1&&game.characters[0].job==1,"the party of the example is not the card's");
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
        // What names a thing that is not there is refused in words.
        const auto broken=[&](const char* table,const char* column,long long value){
            auto tables=module.tables;
            for(const auto& t:tables.all())if(t.name==table)const_cast<Column*>(t.find(column))->numbers[1]=value;
            return refusal([&]{Rules r(module.ruleset,tables);r.newGame();});
        };
        check(broken("jobs","innate_1",9999).find("names an ability")!=std::string::npos,"an ability that is not there was not refused");
        check(broken("abilities","command",250).find("names a command")!=std::string::npos,"a command that is not there was not refused");
        std::cout<<"the providers of Dimensions are what the original and its reference say\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
