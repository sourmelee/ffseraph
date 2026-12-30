// Original training rules on the VII scale. The ordinary equipment, Materia,
// battle and menu providers continue to own their respective rules.
#include "training.h"
#include "../../core/stock.h"
#include <array>
#include <numeric>
#include <stdexcept>

namespace seraph::neutral {
namespace {
constexpr std::string_view me="prism-training";
constexpr std::string_view jobsName="prism_jobs",skillsName="prism_skills",spellsName="prism_spells";
constexpr std::array<std::string_view,7> stats{"hp","mp","strength","magic","vitality","spirit","dexterity"};
constexpr int focus=3;
void require(bool ok,const std::string& reason){
    if(!ok)throw std::runtime_error("prism-training: "+reason);
}
const Column& field(const Tables& t,std::string_view table,std::string_view name){return reads(t,me,table,name);}
std::size_t rows(const Tables& t,std::string_view table,std::size_t max){
    const auto n=t.table(table).rows;
    // An empty schema switches off this part of training for a new preset.
    require(n<=max,"wrong number of rows in "+std::string(table));
    const auto& names=field(t,table,"name");
    field(t,table,"help");
    for(std::size_t i=0;i<n;++i)require(!names.text(i).empty(),"each row needs a name");
    return n;
}
struct Boost {
    std::string stat;
    int amount=0;
    std::size_t at=0;
    Boost(const Tables& t,std::string_view table,std::size_t row):
        stat(field(t,table,"stat").text(row)),amount(int(field(t,table,"bonus").number(row))){
        require(std::find(stats.begin(),stats.end(),stat)!=stats.end()&&amount>0,"invalid stat or bonus in "+std::string(table));
    }
    void bind(const ValueList& values){at=std::size_t(values.need(stat,me));}
};
struct Skill {
    Boost boost;
    std::string gear;
    int row,ap,cost;
    std::size_t place=0;
    Skill(const Tables& t,std::size_t i):boost(t,skillsName,i),gear(field(t,skillsName,"gear").text(i)),
        row(int(field(t,skillsName,"row").number(i))),ap(int(field(t,skillsName,"ap").number(i))),
        cost(int(field(t,skillsName,"cost").number(i))){
        require(ap>0&&cost>0&&cost<=focus,"a skill needs AP and must fit within Focus");
    }
    bool worn(const Character& c)const{return c.worn.at(place)==row;}
};
class Skills final:public AbilitiesDoor {
public:
    explicit Skills(const Tables& t){
        const auto n=rows(t,skillsName,64);
        for(std::size_t i=0;i<n;++i)skills.emplace_back(t,i);
    }
    void connect(const EquipmentDoor& gear){
        const auto& places=gear.places();
        for(auto& skill:skills){
            const auto at=std::find_if(places.begin(),places.end(),[&](const Place& p){return p.table==skill.gear;});
            require(at!=places.end(),"unknown equipment table "+skill.gear);
            skill.place=std::size_t(at-places.begin());
            require(std::size_t(skill.row)<gear.count(skill.place),"missing equipment in "+skill.gear);
        }
    }
    void bind(const ValueList& values){
        currencyAt=std::size_t(values.need(currency(),me));
        for(auto& s:skills)s.boost.bind(values);
    }
    void stage(const Character& c,Stage& stage)const{
        stage.base[currencyAt]=focus;
        for(std::size_t i=0;i<skills.size();++i)if(c.chosen.at(i)){
            const auto& b=skills[i].boost;
            stage.plain[b.at]+=b.amount;
        }
    }
    std::size_t most()const override{return skills.size();}
    std::string_view gathers()const override{return "AP";}
    std::string_view currency()const override{return "focus";}
    int left(const Character& c,const Worth& w)const override{
        int remains=w.values.at(currencyAt);
        for(std::size_t i=0;i<skills.size();++i)if(c.chosen.at(i))remains-=skills[i].cost;
        return remains;
    }
    std::vector<std::pair<int,OwnAbility>> list(const Character& c)const override{
        std::vector<std::pair<int,OwnAbility>> out;
        for(std::size_t i=0;i<skills.size();++i){
            const auto& skill=skills[i];
            OwnAbility a;
            a.table=skillsName;a.row=a.number=int(i);a.points=c.learned.at(i);a.need=skill.ap;
            a.learnt=a.points>=a.need;
            if(skill.worn(c))a.given.push_back(skill.place);
            a.cost=skill.cost;a.settable=true;a.set=c.chosen.at(i);
            out.emplace_back(int(i),std::move(a));
        }
        return out;
    }
    std::string turn(Character& c,int place,const Worth& w)const override{
        const auto i=std::size_t(place);
        if(i>=skills.size())return "No such ability.";
        const auto& skill=skills[i];
        if(!c.chosen[i]){
            if(c.learned[i]<skill.ap&&!skill.worn(c))return "Wear the teaching equipment or master its job first.";
            if(left(c,w)<skill.cost)return "Not enough Focus.";
        }
        c.chosen[i]=!c.chosen[i];
        return {};
    }
    void changed(Character& c)const override{
        for(std::size_t i=0;i<skills.size();++i)
            if(c.learned[i]<skills[i].ap&&!skills[i].worn(c))c.chosen[i]=false;
    }
    std::vector<int> gain(Character& c,int points)const override{
        std::vector<int> learnt;
        if(points<=0)return learnt;
        for(std::size_t i=0;i<skills.size();++i){
            const auto& skill=skills[i];
            if(!skill.worn(c)||c.learned[i]>=skill.ap)continue;
            c.learned[i]+=std::min(points,skill.ap-c.learned[i]);
            if(c.learned[i]==skill.ap)learnt.push_back(int(i));
        }
        return learnt;
    }
    void master(Character& c,std::size_t i)const{c.learned.at(i)=skills.at(i).ap;}
private:
    std::vector<Skill> skills;
    std::size_t currencyAt=0;
};
struct Job {
    Boost boost;
    std::vector<int> steps;
    std::size_t mastery;
    Job(const Tables& t,std::size_t row,std::size_t skills):boost(t,jobsName,row),
        mastery(std::size_t(field(t,jobsName,"mastery").number(row))){
        const auto& prices=field(t,jobsName,"steps");
        require((mastery<skills||(!skills&&mastery==std::size_t(noRow)))&&prices.listSize(row)>0&&prices.listSize(row)<=12,
                "a job needs a mastery when skills are enabled and 1 to 12 levels");
        for(std::size_t i=0;i<prices.listSize(row);++i){
            const int cost=int(prices.listValue(row,i));
            require(cost>0,"a job level must cost AP");
            steps.push_back(cost);
        }
    }
};
class Jobs final:public JobsDoor {
public:
    Jobs(const Tables& t,const Skills& skills):skills_(skills){
        const auto n=rows(t,jobsName,24);
        for(std::size_t i=0;i<n;++i)jobs.emplace_back(t,i,skills.most());
    }
    void bind(const ValueList& values){for(auto& j:jobs)j.boost.bind(values);}
    void begin(Character& c)const{
        c.job=0;
        for(const auto& j:jobs)c.jobs.push_back({0,int(j.steps.size()),0});
    }
    void stage(const Character& c,Stage& stage)const{
        const auto i=std::size_t(c.job);
        const auto& b=jobs.at(i).boost;
        stage.plain[b.at]+=b.amount*(1+std::min(c.jobs.at(i).level,int(jobs.at(i).steps.size())));
    }
    std::string_view table()const override{return jobsName;}
    std::string_view abilities()const override{return skillsName;}
    std::string_view spells()const override{return spellsName;}
    std::string_view gathers()const override{return "AP";}
    std::string_view raises()const override{return {};}
    int topLevel()const override{
        int most=0;
        for(const auto& j:jobs)most=std::max(most,int(j.steps.size()));
        return most;
    }
    std::size_t many()const override{return jobs.size();}
    bool hasLevels(int job)const override{return job>=0&&std::size_t(job)<jobs.size();}
    std::vector<Lesson> lessons(int job)const override{
        if(!skills_.most())return {};
        const auto& j=jobs.at(std::size_t(job));
        return {{int(j.steps.size()),Lesson::Kind::ability,int(j.mastery)}};
    }
    int cost(int job,int level)const override{
        const auto& steps=jobs.at(std::size_t(job)).steps;
        return level<0||std::size_t(level)>=steps.size()?0:steps[std::size_t(level)];
    }
    bool changes(const Character&)const override{return true;}
    bool changesOutfit()const override{return false;}
    std::vector<int> offers(const Game&,const Character&)const override{
        std::vector<int> out(jobs.size());
        std::iota(out.begin(),out.end(),0);
        return out;
    }
    int slots(const Character&)const override{return 0;}
    std::vector<int> innate(const Character&)const override{return {};}
    Gain gain(Character& c,int points)const override{
        Gain out;
        if(points<=0)return out;
        auto& state=c.jobs.at(std::size_t(c.job));
        const auto& j=jobs.at(std::size_t(c.job));
        while(state.level<int(j.steps.size())&&points>0){
            const int next=cost(c.job,state.level);
            const int add=std::min(points,std::max(0,next-state.points));
            state.points+=add;points-=add;
            if(state.points<next)break;
            state.points=0;++state.level;++out.levels;
            if(state.level==int(j.steps.size())&&skills_.most()){
                const int before=c.learned.at(j.mastery);
                skills_.master(c,j.mastery);
                if(c.learned.at(j.mastery)>before)out.learned=lessons(c.job);
            }
        }
        return out;
    }
    void take(const Game&,Character& c,int job)const override{c.job=job;}
    bool raise(Character&,int)const override{return false;}
    bool knows(const Character&,int)const override{return false;}
    int teach(Character&)const override{return 0;}
    std::string mastered(Character&)const override{return {};}
    void everything(Game&)const override{} // all jobs are available from the start
private:
    const Skills& skills_;
    std::vector<Job> jobs;
};

class Junctions final:public JunctionDoor {
public:
    Junctions(const Tables& t,const StockPile& stock):stock_(stock){
        const auto n=rows(t,spellsName,stock.places());
        const auto& amount=field(t,spellsName,"stock");
        for(std::size_t i=0;i<n;++i){
            const int count=int(amount.number(i));
            require(count>0&&count<=stock.most(),"a spell stock must be between 1 and 100");
            first.push_back({int(i),count});
        }
        for(std::size_t at=0;at<stats.size();++at){
            const auto& col=field(t,spellsName,stats[at]);
            places_.push_back({std::string(stats[at])});
            order_.push_back(int(at));
            for(std::size_t i=0;i<n;++i)boosts[at].push_back(int(col.number(i)));
        }
    }
    void bind(const ValueList& values){
        for(auto& place:places_)place.value=values.need(place.name,me);
    }
    void begin(Character& c)const{
        std::copy(first.begin(),first.end(),c.heldSpells.begin());
    }
    void stage(const Character& c,Stage& stage)const{
        for(std::size_t at=0;at<places_.size();++at){
            const int spell=c.junctions.at(at);
            if(spell>=0)stage.plain[std::size_t(places_[at].value)]+=bonus(c,spell,at);
        }
    }
    const std::vector<JunctionPlace>& places()const override{return places_;}
    const std::vector<int>& order()const override{return order_;}
    const std::vector<std::string>& elements()const override{return none;}
    const std::vector<std::string>& statuses()const override{return none;}
    const std::vector<std::string>& wishes()const override{return wishes_;}
    std::string_view abilities()const override{return skillsName;}
    Opened opened(const Game&,int)const override{
        Opened result;
        result.places.assign(places_.size(),true);
        return result;
    }
    bool fits(int spell,std::size_t at)const override{
        return spell>=0&&std::size_t(spell)<first.size()&&at<places_.size()&&boosts[at][std::size_t(spell)]>0;
    }
    bool junction(Game& game,int who,std::size_t at,int spell)const override{
        auto& c=game.characters.at(std::size_t(who));
        if(!fits(spell,at)||!stock_.held(c,spell))return false;
        auto& chosen=c.junctions.at(at);
        const int before=chosen;
        auto was=std::find(c.junctions.begin(),c.junctions.end(),spell);
        if(was!=c.junctions.end()){
            const auto old=std::size_t(was-c.junctions.begin());
            *was=old!=at&&fits(before,old)?before:-1;
        }
        if(before!=spell)chosen=spell;
        return true;
    }
    void automatic(Game& game,int who,std::size_t wish)const override{
        auto& c=game.characters.at(std::size_t(who));
        std::fill(c.junctions.begin(),c.junctions.end(),-1);
        auto order=order_;
        std::swap(order[0],order.at(wish==0?2:wish==1?3:0));
        for(int at:order){
            int best=0;
            for(const auto& held:c.heldSpells){
                if(!fits(held.spell,std::size_t(at))||std::find(c.junctions.begin(),c.junctions.end(),held.spell)!=c.junctions.end())continue;
                const int amount=bonus(c,held.spell,std::size_t(at));
                if(amount>best){best=amount;c.junctions[std::size_t(at)]=held.spell;}
            }
        }
    }
    std::vector<int> offers(const Game&,int,std::size_t)const override{return {};}
    bool set(Game&,int,std::size_t,int)const override{return false;}
    bool give(Game&,int,int,const Character*)const override{return false;}
    bool take(Game&,int,int)const override{return false;}
    void leave(Game&,int)const override{}
private:
    int bonus(const Character& c,int spell,std::size_t at)const{
        return boosts.at(at).at(std::size_t(spell))*stock_.held(c,spell)/stock_.most();
    }
    const StockPile& stock_;
    std::vector<HeldSpell> first;
    std::array<std::vector<int>,stats.size()> boosts;
    std::vector<JunctionPlace> places_;
    std::vector<int> order_;
    std::vector<std::string> none;
    std::vector<std::string> wishes_{"Attack","Magic","HP"};
};
class Training final:public Provider {
public:
    explicit Training(const Tables& t):skills_(t),jobs_(t,skills_),stock_(spellsName,t.table(spellsName).rows),junctions_(t,stock_),spells_(t.table(spellsName).rows!=0){
        stock_.connect(&junctions_);
    }
    void bring(ValueList& values)const override{
        if(!learning())return;
        ValueRule rule;
        rule.name=skills_.currency();rule.least=0;rule.most=focus;rule.provider=me;
        values.add(std::move(rule));
    }
    void bind(const ValueList& values)override{
        jobs_.bind(values);
        if(learning())skills_.bind(values);
        if(spells_)junctions_.bind(values);
    }
    void meet(const Doors& doors)override{
        require(doors.equipment&&doors.stones&&doors.levels,"equipment, Materia and levels are required");
        skills_.connect(*doors.equipment);
    }
    void begin(Character& c)const override{
        if(jobs())jobs_.begin(c);
        if(spells_)junctions_.begin(c);
    }
    void stage(const Character& c,Stage& s)const override{
        if(jobs())jobs_.stage(c,s);
        if(learning())skills_.stage(c,s);
        if(spells_)junctions_.stage(c,s);
    }
    const JobsDoor* jobs()const override{return jobs_.many()?&jobs_:nullptr;}
    const AbilitiesDoor* learning()const override{return skills_.most()?&skills_:nullptr;}
    const StocksDoor* stocks()const override{return spells_?&stock_:nullptr;}
    const JunctionDoor* junction()const override{return spells_?&junctions_:nullptr;}
private:
    Skills skills_;
    Jobs jobs_;
    StockPile stock_;
    Junctions junctions_;
    bool spells_;
};
}
std::unique_ptr<Provider> makePrismTraining(const Tables& tables){return std::make_unique<Training>(tables);}
}
