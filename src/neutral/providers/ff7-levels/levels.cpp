// Final Fantasy VII: experience, levels and what a level brings.
//
// Equal, case for case, to FFSentinel tools/ff7_rules.py (Growth), read from
// the game's BATRES.X: 801B1320 (experience), 801B1448 to 801B1500 (where a
// curve stands), 801B1564 to 801B16D8 (the step to the next level). A curve
// is eight pairs, one for each stretch of levels; the gain of a step is
// looked up by how far the value is from its curve, with a throw of 0 to 7.
// Who joins later is brought to a level as NAMEMENU.MNU does it (801D14E8;
// tools/ff7_use.py, join).
#include "levels.h"
#include <algorithm>
#include <array>
#include <numeric>
#include <stdexcept>

namespace seraph::neutral {
namespace {
constexpr std::string_view me="ff7-levels";
constexpr int top=99;
// The values this game's levels move: the six, then the most of HP and MP.
constexpr std::array<std::string_view,8> names{"strength","vitality","magic","spirit","dexterity","luck","hp","mp"};
constexpr std::array<std::string_view,9> curveColumns{"strength_curve","vitality_curve","magic_curve","spirit_curve","dexterity_curve",
                                                      "luck_curve","hp_curve","mp_curve","exp_curve"};
enum {hpValue=6,mpValue=7,expCurve=8};
// Which of the eight pairs of a curve a level reads (801B1320).
int stretch(int level){return level<=0?0:level<61?(level-1)/10:(level-61)/20+6;}

class Ff7Levels final:public Provider,public LevelsDoor {
public:
    explicit Ff7Levels(const Tables& tables){
        const auto& steps=reads(tables,me,"curves","steps");
        const auto& gain=reads(tables,me,"growth_steps","gain");
        const std::size_t curves=tables.table("curves").rows;
        for(std::size_t row=0;row<curves;++row){
            if(steps.listSize(row)!=16)throw std::runtime_error("The module's table \"curves\" has a curve that is not eight pairs.");
            std::array<std::pair<int,int>,8> curve;
            for(std::size_t k=0;k<8;++k){
                const int b=int(steps.listValue(row,2*k+1));
                curve[k]={int(steps.listValue(row,2*k)),b>127?b-256:b}; // the second of a pair is read signed
            }
            curves_.push_back(curve);
        }
        if(tables.table("growth_steps").rows<3)throw std::runtime_error("The module's table \"growth_steps\" needs three rows: the six, HP, MP.");
        for(std::size_t row=0;row<3;++row){
            if(gain.listSize(row)!=12)throw std::runtime_error("The module's table \"growth_steps\" has a row that is not twelve gains.");
            for(std::size_t k=0;k<12;++k)gains_[row][k]=int(gain.listValue(row,k));
        }
        const std::size_t characters=tables.table("characters").rows;
        if(tables.table("starting_characters").rows<characters)
            throw std::runtime_error("The module's table \"starting_characters\" has fewer rows than \"characters\".");
        level_=&reads(tables,me,"starting_characters","level");experience_=&reads(tables,me,"starting_characters","experience");
        for(std::size_t i=0;i<6;++i)own_[i]=&reads(tables,me,"starting_characters",names[i]);
        sources_=&reads(tables,me,"starting_characters","sources");
        hp_=&reads(tables,me,"starting_characters","hp");hpOwn_=&reads(tables,me,"starting_characters","hp_own");
        mp_=&reads(tables,me,"starting_characters","mp");mpOwn_=&reads(tables,me,"starting_characters","mp_own");
        for(std::size_t row=0;row<characters;++row)if(sources_->listSize(row)!=6)
            throw std::runtime_error("The module's table \"starting_characters\" has a row whose \"sources\" is not six long.");
        joining_=&reads(tables,me,"characters","level_when_joining");
        of_.resize(characters);
        for(std::size_t c=0;c<curveColumns.size();++c){
            const auto& column=reads(tables,me,"characters",curveColumns[c]);
            for(std::size_t row=0;row<characters;++row){
                const auto curve=column.number(row);
                if(curve<0||std::size_t(curve)>=curves)
                    throw std::runtime_error("The module's table \"characters\" names curve "+std::to_string(curve)+", and there are "+std::to_string(curves)+".");
                of_[row][c]=int(curve);
            }
        }
    }
    void bring(ValueList& values) const override {
        for(std::size_t i=0;i<names.size();++i){
            ValueRule rule;rule.name=names[i];rule.provider=me;
            if(i==hpValue){rule.most=9999;rule.atRest=10;rule.holds=Holds::hp;}
            else if(i==mpValue){rule.most=999;rule.atRest=10;rule.holds=Holds::mp;}
            else{rule.least=0;rule.most=255;}
            values.add(std::move(rule));
        }
    }
    void bind(const ValueList& values) override {
        for(std::size_t i=0;i<names.size();++i)at_[i]=values.need(names[i],me);
    }
    void stage(const Character& c,Stage& s) const override {
        for(std::size_t i=0;i<names.size();++i){
            const auto v=std::size_t(at_[i]);
            s.base[v]=c.own[v]+(i<hpValue?c.added[v]:0); // items add to the six only
        }
    }
    void begin(Character& c) const override { // the record of a saved game the menu of names holds for whoever joins
        if(c.row<0||std::size_t(c.row)>=of_.size())throw std::logic_error("ff7-levels: no such character");
        const auto row=std::size_t(c.row);
        c.level=int(level_->number(row));c.experience=std::uint32_t(experience_->number(row));
        for(std::size_t i=0;i<6;++i){c.own[std::size_t(at_[i])]=int(own_[i]->number(row));c.added[std::size_t(at_[i])]=int(sources_->listValue(row,i));}
        c.hp=int(hp_->number(row));c.own[std::size_t(at_[hpValue])]=int(hpOwn_->number(row));
        c.mp=int(mp_->number(row));c.own[std::size_t(at_[mpValue])]=int(mpOwn_->number(row));
    }
    const LevelsDoor* levels() const override {return this;}

    int topLevel() const override {return top;}
    std::uint32_t experience(int row,int level) const override {
        const std::uint32_t c=std::uint32_t(pair(row,expCurve,level).first);
        std::uint32_t sum=0;
        for(std::uint32_t i=1;i<=std::uint32_t(std::max(0,level));++i)sum+=c*i*i/10;
        return sum;
    }
    int levelAt(int row,std::uint32_t exp) const override {
        int level=1;
        while(level<top&&exp>=experience(row,level))++level;
        return level;
    }
    int after(int row,int value,int now,int level,int chance) const override {
        const auto found=std::find(at_.begin(),at_.end(),value);
        if(found==at_.end())throw std::logic_error("ff7-levels moves no such value");
        const int which=int(found-at_.begin());
        const auto [a,b]=pair(row,which,level); // of the level that is left
        const auto aim=[&,a=a,b=b](int n){return which==hpValue?a*n+40*b:which==mpValue?a*n/10+2*b:a*n/100+b;};
        if(which==hpValue||which==mpValue){
            const int here=aim(level),next=aim(level+1);
            const int step=std::clamp(chance+1+(now>0?100*here/now:0)-100,0,11);
            return std::min(which==hpValue?9999:999,now+(next-here)*gains_[which==hpValue?1:2][std::size_t(step)]/100);
        }
        return std::min(100,now+gains_[0][std::size_t(std::clamp(chance+1+aim(level+1)-now,0,11))]);
    }
    void join(Character& c,const std::vector<int>& known,int noted,const std::function<int()>& next) const override {
        if(c.row<0||std::size_t(c.row)>=of_.size())throw std::logic_error("ff7-levels: no such character");
        const int offset=int(joining_->number(std::size_t(c.row)));
        const int average=known.empty()?c.level:std::accumulate(known.begin(),known.end(),0)/int(known.size());
        // An odd number says: the level the story has noted. While no story notes one, the others' level stands for it.
        const bool byStory=offset%2!=0;
        const int aim=std::max(1,byStory?(noted>=0?noted:average):average+offset/2);
        if(byStory){c.level=1;c.experience=0;for(const int v:at_)c.own[std::size_t(v)]=1;}
        for(const int v:at_)if(!c.own[std::size_t(v)])c.own[std::size_t(v)]=1;
        c.experience=std::uint32_t(std::min<std::uint64_t>(999999999u,std::uint64_t(c.experience)+experience(c.row,aim-1)));
        for(;c.level<top&&c.experience>=experience(c.row,c.level);++c.level)
            for(const int v:at_)c.own[std::size_t(v)]=after(c.row,v,c.own[std::size_t(v)],c.level,next());
    }
    bool gains() const override {return true;}
    int gain(Character& c,std::uint32_t won,const std::function<int()>& next) const override { // BATRES.X 801B1204
        c.experience=std::uint32_t(std::min<std::uint64_t>(999999999u,std::uint64_t(c.experience)+won));
        const int was=c.level;
        for(const int v:at_)if(!c.own[std::size_t(v)])c.own[std::size_t(v)]=1;
        for(;c.level<top&&c.experience>=experience(c.row,c.level);++c.level)
            for(const int v:at_)c.own[std::size_t(v)]=after(c.row,v,c.own[std::size_t(v)],c.level,next());
        return c.level-was;
    }
private:
    std::pair<int,int> pair(int row,int curve,int level) const {
        if(row<0||std::size_t(row)>=of_.size())throw std::logic_error("ff7-levels: no such character");
        auto which=std::size_t(of_[std::size_t(row)][std::size_t(curve)]),at=std::size_t(stretch(level));
        // Past level 100 (who joins a party of 99s may be brought to 101) the
        // game reads on into the next curve; the last curve's own end stands
        // for what is behind the table.
        if(at>7){at=which+1<curves_.size()?0:7;which=std::min(which+1,curves_.size()-1);}
        return curves_[which][at];
    }
    std::vector<std::array<std::pair<int,int>,8>> curves_;
    std::array<std::array<int,12>,3> gains_{};
    std::vector<std::array<int,9>> of_; // a character's curves: the eight values, then experience
    std::array<int,8> at_{};            // the eight values among the ruleset's
    const Column *level_=nullptr,*experience_=nullptr,*sources_=nullptr,*hp_=nullptr,*hpOwn_=nullptr,*mp_=nullptr,*mpOwn_=nullptr,*joining_=nullptr;
    std::array<const Column*,6> own_{}; // the characters as they join
};
}
std::unique_ptr<Provider> makeFf7Levels(const Tables& tables){return std::make_unique<Ff7Levels>(tables);}
}
