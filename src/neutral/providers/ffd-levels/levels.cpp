// Final Fantasy Dimensions: experience, levels and what a level gives.
//
// A level gives everybody the same three numbers: HP, MP and one number for
// all five values; the job's hundredths make the difference (door `jobs`,
// provider ffd-jobs). On top come seven bytes of a character's own record,
// which no job scales [HIGH: GameClass::SetJobStatus and ReadStartData, run
// under the ARM oracle: FFOracle docs/formats/job_progression.md, 8].
#include "levels.h"
#include "rules.h"
#include <array>
#include <stdexcept>
#include <string>

namespace seraph::neutral {
namespace {
constexpr std::string_view me="ffd-levels";
constexpr std::array<std::string_view,7> names{"hp","mp","strength","speed","vitality","intellect","mind"};
constexpr std::array<int,7> limits{9999,999,255,255,255,255,255};

class FfdLevels final:public Provider,public LevelsDoor {
public:
    explicit FfdLevels(const Tables& t):level_(reads(t,me,"characters","level")),
        rows_{&reads(t,me,"levels","hp"),&reads(t,me,"levels","mp"),&reads(t,me,"levels","stat")}{
        for(std::size_t i=0;i<names.size();++i)own_[i]=&reads(t,me,"characters",names[i]);
        for(const auto v:reads(t,me,"levels","exp").numbers)totals_.push_back(std::int32_t(v));
        if(totals_.empty())throw std::runtime_error("The module's table \"levels\" is empty.");
    }
    void bring(ValueList& values) const override {
        for(std::size_t i=0;i<names.size();++i){
            ValueRule rule;rule.name=names[i];rule.provider=me;rule.least=1;rule.most=limits[i];
            if(i==0)rule.holds=Holds::hp;else if(i==1)rule.holds=Holds::mp;
            values.add(std::move(rule));
        }
    }
    void bind(const ValueList& values) override {for(std::size_t i=0;i<names.size();++i)at_[i]=std::size_t(values.need(names[i],me));}
    void begin(Character& c) const override {
        const auto row=std::size_t(c.row);
        c.level=std::clamp(int(level_.number(row)),1,topLevel());
        c.experience=std::uint32_t(std::max(0,totals_[std::size_t(c.level-1)]));
        for(std::size_t i=0;i<names.size();++i)c.own[at_[i]]=int(own_[i]->number(row));
        c.hp=limits[0];c.mp=limits[1]; // full: a new game leaves nobody more than their most
    }
    void stage(const Character& c,Stage& s) const override {
        const auto row=std::size_t(std::clamp(c.level,1,topLevel())-1);
        for(std::size_t i=0;i<names.size();++i){
            const auto v=at_[i];
            s.fixed[v]=c.own[v]+c.added[v];
            s.base[v]=int(rows_[std::min<std::size_t>(i,2)]->number(row))+s.fixed[v];
        }
    }
    const LevelsDoor* levels() const override {return this;}

    int topLevel() const override {return int(totals_.size());}
    std::uint32_t experience(int,int level) const override {
        return level>=1&&level<topLevel()?std::uint32_t(std::max(0,totals_[std::size_t(level)])):0;
    }
    int levelAt(int,std::uint32_t experience) const override {return ffd::levelOf(totals_,std::int32_t(std::min<std::uint32_t>(experience,INT32_MAX)))+1;}
    // A level adds nothing to what a character has by themselves.
    int after(int,int,int now,int,int) const override {return now;}
    // Who joins later comes as their record has them; the story sets another level where it wants one.
    void join(Character&,const std::vector<int>&,int,const std::function<int()>&) const override {}
    bool gains() const override {return true;}
    int gain(Character& c,std::uint32_t experience,const std::function<int()>&) const override {
        c.experience=std::uint32_t(ffd::gained(totals_,std::int32_t(c.experience),std::int32_t(std::min<std::uint32_t>(experience,INT32_MAX))));
        const int now=levelAt(c.row,c.experience),rose=now-c.level;
        if(rose<=0)return 0; // a level is never lost
        c.level=now;
        return rose;
    }
private:
    const Column& level_;
    std::array<const Column*,3> rows_;
    std::array<const Column*,7> own_{};
    std::vector<std::int32_t> totals_;
    std::array<std::size_t,7> at_{};
};
}
std::unique_ptr<Provider> makeFfdLevels(const Tables& tables){return std::make_unique<FfdLevels>(tables);}
}
