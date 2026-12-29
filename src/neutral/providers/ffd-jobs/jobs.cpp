// Final Fantasy Dimensions: a character's job.
//
// A job is a share of what a level gives, an own way of fighting and twenty
// levels of its own, each reached with the points of battles (AP) and
// teaching an ability, a spell or one more slot for abilities. How far a job
// can be mastered begins at three levels and is raised with points the story
// gives (JP). The rules are in rules.h and equal the original's; here they
// are put on the core's characters and the module's tables.
//
// Not here: the abilities set in the slots and what they add (provider
// ffd-abilities), what a job may wear (ffd-equipment), what both parties
// have learned together (the story gives that).
#include "jobs.h"
#include "rules.h"
#include <algorithm>
#include <map>
#include <stdexcept>
#include <string>

namespace seraph::neutral {
namespace {
constexpr std::string_view me="ffd-jobs";
constexpr std::array<std::string_view,7> names{"hp","mp","strength","speed","vitality","intellect","mind"};
constexpr std::array<std::string_view,7> shares{"hp_pct","mp_pct","str_pct","spd_pct","vit_pct","int_pct","mnd_pct"};
constexpr int mostPoints=255; // JP
constexpr std::size_t keptAbilities=128,keptSpells=256; // a number beyond these is told and not kept, as in the original
constexpr int firstLinked=1,lastLinked=13; // the families of spells that can be known through another spell
std::string counted(std::string_view name,int n){return std::string(name)+std::to_string(n);}

class FfdJobs final:public Provider,public JobsDoor {
public:
    explicit FfdJobs(const Tables& t):job_(reads(t,me,"characters","job")),side_(reads(t,me,"characters","side_mask")),system_(reads(t,me,"characters","job_system")),
        abilities_(reads(t,me,"characters","learned_abilities")),spells_(reads(t,me,"characters","learned_spells")){
        const auto count=t.table("jobs").rows;
        const auto fill=[&](std::string_view column,const std::function<int&(ffd::Job&)>& at){
            const auto& c=reads(t,me,"jobs",column);
            for(std::size_t i=0;i<count;++i)at(jobs_[i])=int(c.number(i));
        };
        jobs_.resize(count);
        fill("side_mask",[](ffd::Job& j)->int&{return j.side;});fill("base_slots",[](ffd::Job& j)->int&{return j.slots;});
        fill("menu_order",[](ffd::Job& j)->int&{return j.order;});fill("job_flags",[](ffd::Job& j)->int&{return j.flags;});
        for(std::size_t k=0;k<shares.size();++k)fill(shares[k],[k](ffd::Job& j)->int&{return j.share[k];});
        for(int k=0;k<6;++k)fill(counted("innate_",k+1),[k](ffd::Job& j)->int&{return j.innate[std::size_t(k)];});
        for(int k=0;k<ffd::topJobLevel;++k){
            const auto n=std::size_t(k);
            fill(counted("ap_",k+1),[n](ffd::Job& j)->int&{return j.lessons[n].cost;});
            fill(counted("learn_kind_",k+1),[n](ffd::Job& j)->int&{return j.lessons[n].kind;});
            fill(counted("learn_",k+1),[n](ffd::Job& j)->int&{return j.lessons[n].what;});
        }
        const auto all=t.table("abilities").rows;
        defined_.resize(all);
        const auto define=[&](std::string_view column,int ffd::Ability::* at){
            const auto& c=reads(t,me,"abilities",column);
            for(std::size_t i=0;i<all;++i)defined_[i].*at=int(c.number(i));
        };
        define("cost",&ffd::Ability::cost);define("category",&ffd::Ability::family);define("priority",&ffd::Ability::step);
        define("command",&ffd::Ability::command);define("rank",&ffd::Ability::ranks);define("flags130",&ffd::Ability::flags);
        for(const auto v:reads(t,me,"commands","category_mask").numbers)families_.push_back(std::uint32_t(v));
        for(const auto v:reads(t,me,"magic","school").numbers)school_.push_back(int(v));
        const auto &with=reads(t,me,"magic_links","known_with"),&spell=reads(t,me,"magic_links","magic");
        for(std::size_t i=0;i<spell.numbers.size();++i)links_.emplace(int(spell.number(i)),int(with.number(i)));
        const auto& most=reads(t,me,"scenarios","start_job_cap");
        if(most.numbers.empty())throw std::runtime_error("The module's table \"scenarios\" is empty.");
        most_=int(most.number(0));
        for(std::size_t i=0;i<count;++i){
            const auto& j=jobs_[i];
            for(const int a:j.innate)if(std::size_t(a)>=all)throw std::runtime_error("The module's table \"jobs\" names an ability that is not there in row "+std::to_string(i)+".");
        }
        for(const auto& a:defined_)if(a.command<0||std::size_t(a.command)>=families_.size())throw std::runtime_error("The module's table \"abilities\" names a command that is not there.");
        if(all<2)throw std::runtime_error("The module's table \"abilities\" has no attack.");
    }
    void bind(const ValueList& values) override {for(std::size_t i=0;i<names.size();++i)at_[i]=values.find(names[i]);most7_=limits(values);}
    void begin(Character& c) const override {
        const auto row=std::size_t(c.row);
        c.job=int(job_.number(row));
        if(c.job<0||std::size_t(c.job)>=jobs_.size())throw std::runtime_error("The module's table \"characters\" gives row "+std::to_string(row)+" no job.");
        c.jobs.assign(std::min<std::size_t>(jobs_.size(),ffd::heldJobs),JobState{0,most_,0});
        c.jobPoints=0;
        const auto learn=[&](const Column& from,std::vector<bool>& to,std::size_t kept){
            to.assign(kept,false);
            for(std::size_t i=0;i<from.listSize(row);++i)if(const auto v=from.listValue(row,i);v>=0&&std::size_t(v)<kept)to[std::size_t(v)]=true;
        };
        learn(abilities_,c.abilities,keptAbilities);learn(spells_,c.spells,keptSpells);
    }
    void begin(Game& game) const override {
        game.jobs.assign(jobs_.size(),false);
        if(std::size_t(ffd::freelancer)<game.jobs.size())game.jobs[ffd::freelancer]=true; // the story brings the others
    }
    void stage(const Character& c,Stage& s) const override {
        if(c.job<0||std::size_t(c.job)>=jobs_.size())return;
        const auto& job=jobs_[std::size_t(c.job)];
        const int level=job.levels()?state(c,c.job).level:0;
        for(std::size_t i=0;i<names.size();++i)if(at_[i]>=0){
            const auto v=std::size_t(at_[i]);
            s.base[v]=ffd::worth(s.base[v]-s.fixed[v],job.share[i],level,s.fixed[v],most7_[i]);
        }
        const auto chosen=selection(c);
        s.abilities.commands="commands";
        s.abilities.menu.clear();
        for(const int number:ffd::commands(chosen,defined_))s.abilities.menu.push_back(Command{number,0,0});
    }
    const JobsDoor* jobs() const override {return this;}

    std::string_view table() const override {return "jobs";}
    std::string_view abilities() const override {return "abilities";}
    std::string_view spells() const override {return "magic";}
    std::string_view gathers() const override {return "AP";}
    std::string_view raises() const override {return "JP";}
    int topLevel() const override {return ffd::topJobLevel;}
    bool hasLevels(int job) const override {return at(job).levels();}
    int cost(int job,int level) const override {return at(job).levels()&&level>=0&&level<ffd::topJobLevel?std::max(0,at(job).cost(level)):0;}
    std::vector<Lesson> lessons(int job) const override {
        std::vector<Lesson> out;
        for(int i=0;at(job).levels()&&i<ffd::topJobLevel;++i){const auto& l=at(job).lessons[std::size_t(i)];out.push_back(lesson(i+1,l.kind,l.what));}
        return out;
    }
    bool changes(const Character& c) const override {return system_.number(std::size_t(c.row))&1;}
    std::vector<int> offers(const Game& game,const Character& c) const override {
        if(!changes(c))return {};
        return ffd::menu(jobs_,[&](int i){return std::size_t(i)<game.jobs.size()&&game.jobs[std::size_t(i)];},side(c));
    }
    int slots(const Character& c) const override {return ffd::slotsOf(at(c.job),c.job,state(c,c.job).level);}
    std::vector<int> innate(const Character& c) const override {return ffd::innate(at(c.job),defined_,[&](int u){return has(c.abilities,u);});}
    Gain gain(Character& c,int points) const override {
        Gain out;
        if(c.job<0||std::size_t(c.job)>=c.jobs.size()||!ffd::canGain(at(c.job),progress(c,c.job)))return out;
        auto now=progress(c,c.job);
        const auto got=ffd::gain(at(c.job),now,points,knowledge(c));
        auto& kept=c.jobs[std::size_t(c.job)];
        kept.level=now.level;kept.points=now.points;
        out.levels=got.levels;
        for(const auto& [kind,what]:got.learned)out.learned.push_back(lesson(0,kind,what));
        return out;
    }
    // What the levels of the jobs known have taught is given again, as the original does it whenever a job is taken.
    void take(const Game& game,Character& c,int job) const override {
        at(job);
        c.job=job;
        const auto knows=knowledge(c);
        for(std::size_t i=0;i<c.jobs.size();++i){
            const auto& of=jobs_[i];
            if(!of.levels()||i>=game.jobs.size()||!game.jobs[i])continue;
            for(int k=0;k<std::min(c.jobs[i].level,ffd::topJobLevel);++k){
                const auto& l=of.lessons[std::size_t(k)];
                if(l.kind==ffd::teachesAbility&&!knows.ability(l.what))knows.learnAbility(l.what);
                else if(l.kind==ffd::teachesSpell&&!knows.spell(l.what))knows.learnSpell(l.what);
            }
        }
    }
    bool raise(Character& c,int job) const override {
        if(c.jobPoints<1||job<0||std::size_t(job)>=c.jobs.size()||!at(job).levels()||c.jobs[std::size_t(job)].most>=ffd::topJobLevel)return false;
        ++c.jobs[std::size_t(job)].most;
        --c.jobPoints;
        return true;
    }
    std::string mastered(Character& c) const override {
        if(!changes(c)||c.jobs.size()<=std::size_t(ffd::freelancer)||c.jobs[ffd::freelancer].level||!ffd::allMastered(jobs_,[&](int i){return state(c,i).level;},side(c)))return {};
        c.jobs[ffd::freelancer].level=ffd::topJobLevel;
        return "Every job is mastered: two more slots for abilities without a job.";
    }
    void everything(Game& game) const override {
        for(std::size_t i=0;i<std::min<std::size_t>(game.jobs.size(),ffd::heldJobs);++i)if(jobs_[i].levels()||i==std::size_t(ffd::freelancer))game.jobs[i]=true;
        for(auto& c:game.characters)if(changes(c))c.jobPoints=mostPoints;
    }
private:
    const ffd::Job& at(int job) const {
        if(job<0||std::size_t(job)>=jobs_.size())throw std::logic_error("ffd-jobs: no such job");
        return jobs_[std::size_t(job)];
    }
    int side(const Character& c) const {return int(side_.number(std::size_t(c.row)));}
    static bool has(const std::vector<bool>& known,int i){return i>=0&&std::size_t(i)<known.size()&&known[std::size_t(i)];}
    static JobState state(const Character& c,int job){return job>=0&&std::size_t(job)<c.jobs.size()?c.jobs[std::size_t(job)]:JobState{};}
    static ffd::Progress progress(const Character& c,int job){const auto s=state(c,job);return {s.level,s.most,s.points};}
    static Lesson lesson(int level,int kind,int what){
        using Kind=Lesson::Kind;
        return {level,kind==ffd::teachesAbility?Kind::ability:kind==ffd::teachesSpell?Kind::spell:kind==ffd::teachesOther?what==ffd::oneSlot?Kind::slot:Kind::other:Kind::nothing,what};
    }
    // A spell is known when it was learned, or when one is that it goes with (Burning Slash with Fire).
    bool knowsSpell(const std::vector<bool>& learned,int spell,int deep=0) const {
        if(spell<0||std::size_t(spell)>=keptSpells||deep>int(links_.size()))return false;
        if(has(learned,spell))return true;
        if(std::size_t(spell)>=school_.size()||school_[std::size_t(spell)]<firstLinked||school_[std::size_t(spell)]>lastLinked)return false;
        const auto [from,to]=links_.equal_range(spell);
        for(auto i=from;i!=to;++i)if(knowsSpell(learned,i->second,deep+1))return true;
        return false;
    }
    ffd::Learned knowledge(Character& c) const {
        return {[&c](int a){return has(c.abilities,a);},[this,&c](int s){return knowsSpell(c.spells,s);},
            [&c](int a){if(a>=0&&std::size_t(a)<keptAbilities){if(c.abilities.size()<keptAbilities)c.abilities.resize(keptAbilities);c.abilities[std::size_t(a)]=true;}},
            [&c](int s){if(s>=0&&std::size_t(s)<keptSpells){if(c.spells.size()<keptSpells)c.spells.resize(keptSpells);c.spells[std::size_t(s)]=true;}}};
    }
    // What the character can use without anything set in the slots: the attack, what the job has by itself, what comes with a spell that is known.
    ffd::Selection selection(const Character& c) const {
        const auto learned=[&](int u){return has(c.abilities,u);};
        ffd::Selection s;
        ffd::take(s,1,defined_,families_,learned);
        for(const int a:innate(c))ffd::take(s,a,defined_,families_,learned);
        std::uint32_t known=0;
        for(std::size_t i=0;i<std::min(school_.size(),keptSpells);++i)if(knowsSpell(c.spells,int(i)))known|=1U<<(school_[i]&31);
        for(int u=0;u<int(defined_.size());++u){
            const auto& a=defined_[std::size_t(u)];
            if((a.flags&ffd::fromSpells)&&a.command&&(families_[std::size_t(a.command)]&known))ffd::take(s,u,defined_,families_,learned);
        }
        return s;
    }
    std::array<int,7> limits(const ValueList& values) const {
        std::array<int,7> out{};
        for(std::size_t i=0;i<names.size();++i)out[i]=at_[i]>=0?values[std::size_t(at_[i])].most:0;
        return out;
    }
    const Column &job_,&side_,&system_,&abilities_,&spells_;
    std::vector<ffd::Job> jobs_;
    std::vector<ffd::Ability> defined_;
    std::vector<std::uint32_t> families_;
    std::vector<int> school_;
    std::multimap<int,int> links_;
    int most_=0;
    std::array<int,7> at_{},most7_{};
};
}
std::unique_ptr<Provider> makeFfdJobs(const Tables& tables){return std::make_unique<FfdJobs>(tables);}
}
