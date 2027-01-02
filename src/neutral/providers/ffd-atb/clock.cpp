#include "clock.h"
#include <algorithm>
#include <numeric>

namespace seraph::neutral {
namespace {
// FFOracle: start.InitBtl, scheduler.InitBaseTimer/SetStartATB,
// status.CalcMyTimer. Opening positions are in twenty-fourths of a turn.
class Clock final : public Provider, public TimeDoor {
public:
    const TimeDoor* time() const override {return this;}
    int clock(int speed) const override {
        constexpr int units[]{60,76,90,100,112,124};
        // The middle setting corresponds to the original new-game index 2.
        return units[(std::clamp(speed,0,255)*5+127)/255];
    }
    int middle(const std::vector<int>& speeds) const override {
        if(speeds.empty())return 1;
        return std::max(1,std::accumulate(speeds.begin(),speeds.end(),0)/int(speeds.size()));
    }
    int pace(int,std::uint32_t statuses) const override {
        if(statuses&0x18c0U)return 0;
        return 16;
    }
    int gain(int pace,int,const Runner&) const override {return pace;}
    int beat(std::uint32_t) const override {return 16;}
    int full() const override {return 24;}
    int threshold(int unit,int base,const Runner& actor) const override {
        return std::max(1,unit*base/std::max(1,actor.quickness))*16;
    }
    std::vector<int> begin(int kind,const std::vector<bool>& party,const std::function<int()>& wide) const override {
        std::vector<int> result;
        for(bool ours:party)result.push_back(kind&1? (ours?24:0) : kind&2? (ours?0:24) : wide()%8);
        return result;
    }
};
}
std::unique_ptr<Provider> makeFfdAtb(const Tables&){return std::make_unique<Clock>();}
}
