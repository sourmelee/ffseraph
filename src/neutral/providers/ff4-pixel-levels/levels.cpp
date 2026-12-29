// Final Fantasy IV, Pixel Remaster: experience, levels and what a level brings.
//
// Equal, case for case, to FFSentinel tools/pr_rules_growth.py (grow_4),
// which is equal to the Steam program (StatusUpProvider) on the bench. Each
// character has a curve, a row a level: HP and MP rise by a number between
// two; the five values by the row's own, and above level 70 by one of the
// curve's eight sets, drawn for the level. The experience of a level is a
// table of totals.
#include "levels.h"
#include <algorithm>
#include <array>
#include <map>
#include <stdexcept>

namespace seraph::neutral {
namespace {
constexpr std::string_view me="ff4-pixel-levels";
constexpr std::array<std::string_view,7> names{"strength","vitality","agility","intelligence","spirit","hp","mp"};
constexpr std::array<std::string_view,7> limits{"MAX_STRNGTH","MAX_VITALITY","MAX_AGILITY","MAX_INTELIGENCE","MAX_SPRIT","MAX_HP","MAX_MP"}; // the game's own spelling
enum {hpValue=5,mpValue=6};
enum {itself=1,byChance=2}; // how a row gives its number (insert_type); a third way, by a formula, no curve of this game uses
using Five=std::array<int,5>;
struct Step {int kind=0,hp[2]{},mp[2]{},five=0;Five gain{};};
struct Curve {std::map<int,Step> steps;std::vector<Five> sets;std::map<int,std::uint32_t> totals;};

class Ff4PixelLevels final:public Provider,public LevelsDoor {
public:
    explicit Ff4PixelLevels(const Tables& t):
        status_(reads(t,me,"characters","status")),
        level_(reads(t,me,"character_status","lv")),experience_(reads(t,me,"character_status","exp")),curve_(reads(t,me,"character_status","growth_curve_group_id")),
        hp_(reads(t,me,"character_status","hp")),mp_(reads(t,me,"character_status","mp")){
        const auto five=[&](std::string_view table){std::array<const Column*,5> c{};for(std::size_t i=0;i<5;++i)c[i]=&reads(t,me,table,names[i]);return c;};
        const auto of=[](const std::array<const Column*,5>& c,std::size_t row){Five f{};for(std::size_t i=0;i<5;++i)f[i]=int(c[i]->number(row));return f;};
        own_=five("character_status");
        {
            const auto &key=reads(t,me,"game_constant_int","key_name"),&value=reads(t,me,"game_constant_int","value1");
            const auto limit=[&](std::string_view name){
                for(std::size_t row=0;row<key.texts.size();++row)if(key.text(row)==name)return int(value.number(row));
                throw std::runtime_error("The module's table \"game_constant_int\" does not say "+std::string(name)+".");
            };
            for(std::size_t i=0;i<names.size();++i)most_[i]=limit(limits[i]);
            top_=limit("MAX_LV");
        }
        {
            const auto &group=reads(t,me,"growth_curve","group_id"),&lv=reads(t,me,"growth_curve","lv"),&kind=reads(t,me,"growth_curve","insert_type_1"),
                &hp1=reads(t,me,"growth_curve","hp_value1"),&hp2=reads(t,me,"growth_curve","hp_value2"),&mp1=reads(t,me,"growth_curve","mp_value1"),
                &mp2=reads(t,me,"growth_curve","mp_value2"),&how=reads(t,me,"growth_curve","insert_type_2");
            const auto gain=five("growth_curve");
            for(std::size_t row=0;row<group.numbers.size();++row)if(group.number(row)>0){
                Step s;s.kind=int(kind.number(row));s.five=int(how.number(row));s.gain=of(gain,row);
                s.hp[0]=int(hp1.number(row));s.hp[1]=int(hp2.number(row));s.mp[0]=int(mp1.number(row));s.mp[1]=int(mp2.number(row));
                if(s.kind<itself||s.kind>byChance||s.five<itself||s.five>byChance||(s.kind==byChance&&(s.hp[1]<s.hp[0]||s.mp[1]<s.mp[0])))
                    throw std::runtime_error("The module's table \"growth_curve\" has a row "+std::to_string(row)+" that does not say how it grows.");
                curves_[int(group.number(row))].steps.emplace(int(lv.number(row)),s);
            }
        }
        {
            const auto& group=reads(t,me,"parameter_set","growth_curve_group_id");
            const auto gain=five("parameter_set");
            for(std::size_t row=0;row<group.numbers.size();++row)if(group.number(row)>0)curves_[int(group.number(row))].sets.push_back(of(gain,row));
        }
        const auto &type=reads(t,me,"exp_table","type_id"),&group=reads(t,me,"exp_table","group_id"),&lv=reads(t,me,"exp_table","lv"),&total=reads(t,me,"exp_table","total_exp");
        for(std::size_t row=0;row<type.numbers.size();++row)if(type.number(row)==1)curves_[int(group.number(row))].totals.emplace(int(lv.number(row)),std::uint32_t(total.number(row)));
        const auto rows=t.table("character_status").rows;
        for(std::size_t c=0;c<status_.numbers.size();++c){
            const auto s=status_.number(c);
            if(s<0||std::size_t(s)>=rows)throw std::runtime_error("The module's table \"characters\" names a row of \"character_status\" that is not there.");
            const auto curve=curves_.find(int(curve_.number(std::size_t(s))));
            if(curve==curves_.end()||curve->second.totals.empty())throw std::runtime_error("The module's tables have no curve for the character of row "+std::to_string(c)+".");
            of_.push_back(&curve->second);
        }
    }
    void bring(ValueList& values) const override {
        for(std::size_t i=0;i<names.size();++i){
            ValueRule rule;rule.name=names[i];rule.provider=me;rule.least=0;rule.most=most_[i];
            if(i==hpValue)rule.holds=Holds::hp;else if(i==mpValue)rule.holds=Holds::mp;
            values.add(std::move(rule));
        }
    }
    void bind(const ValueList& values) override {for(std::size_t i=0;i<names.size();++i)at_[i]=values.need(names[i],me);}
    // What is grown stops at the limit before anything worn is added, and the sum stops there again.
    void stage(const Character& c,Stage& s) const override {
        for(std::size_t i=0;i<names.size();++i){const auto v=std::size_t(at_[i]);s.base[v]=std::clamp(c.own[v]+c.added[v],0,most_[i]);}
    }
    void begin(Character& c) const override {
        const auto row=record(c.row);
        c.level=std::max(1,int(level_.number(row)));c.experience=std::uint32_t(experience_.number(row));
        for(std::size_t i=0;i<5;++i)c.own[std::size_t(at_[i])]=int(own_[i]->number(row));
        c.hp=c.own[std::size_t(at_[hpValue])]=int(hp_.number(row));
        c.mp=c.own[std::size_t(at_[mpValue])]=int(mp_.number(row));
    }
    const LevelsDoor* levels() const override {return this;}

    int topLevel() const override {return top_;}
    std::uint32_t experience(int row,int level) const override {
        const auto& totals=curve(row).totals;
        const auto next=totals.find(level+1);
        return next==totals.end()?0:next->second;
    }
    int levelAt(int row,std::uint32_t exp) const override { // the highest whose total is not above it
        const auto& totals=curve(row).totals;
        int level=totals.begin()->first;
        for(const auto& [lv,total]:totals)if(total<=exp)level=std::max(level,lv);
        return level;
    }
    // `chance` is one throw for all that a level brings, taken by the number
    // of things it chooses from.
    int after(int row,int value,int now,int level,int chance) const override {
        const auto found=std::find(at_.begin(),at_.end(),value);
        if(found==at_.end())throw std::logic_error("ff4-pixel-levels moves no such value");
        const int which=int(found-at_.begin());
        const auto& c=curve(row);
        const auto step=c.steps.find(level+1);
        if(step==c.steps.end())return now;
        const auto& s=step->second;
        const auto pick=[&](const int (&range)[2]){return s.kind==itself?range[0]:range[0]+chance%(range[1]-range[0]+1);};
        if(which==hpValue)return now+pick(s.hp);
        if(which==mpValue)return now+pick(s.mp);
        if(s.five==itself)return now+s.gain[std::size_t(which)];
        return c.sets.empty()?now:now+c.sets[std::size_t(chance)%c.sets.size()][std::size_t(which)];
    }
    // Who joins later comes as their record has them: the level stands there.
    void join(Character&,const std::vector<int>&,int,const std::function<int()>&) const override {}
private:
    std::size_t record(int row) const {
        if(row<0||std::size_t(row)>=of_.size())throw std::logic_error("ff4-pixel-levels: no such character");
        return std::size_t(status_.number(std::size_t(row)));
    }
    const Curve& curve(int row) const {record(row);return *of_[std::size_t(row)];}
    const Column &status_,&level_,&experience_,&curve_,&hp_,&mp_;
    std::array<const Column*,5> own_{};
    std::map<int,Curve> curves_;
    std::vector<const Curve*> of_; // by character
    std::array<int,7> at_{},most_{};
    int top_=99;
};
}
std::unique_ptr<Provider> makeFf4PixelLevels(const Tables& tables){return std::make_unique<Ff4PixelLevels>(tables);}
}
