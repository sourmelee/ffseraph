// Final Fantasy IX: the clock of battle.
//
// Everybody's gauge grows by the same in each picture of the television, 60 a
// second; the setting "battle speed" says by how much, haste and slow change
// it. How long it is depends on the speed: (60 - speed) x 160. Statuses wear
// off by the same measure, 15 times a second. Read in the battle program
// (800BD8F0, 800BB4A0, 800BB974, 800EAAFC); equal to FFSentinel
// tools/ff9_flow.py, which runs beside it.
#include "clock.h"
#include <algorithm>
#include <array>

namespace seraph::neutral {
namespace {
constexpr std::uint32_t hasted=1u<<19,slowed=1u<<20,still=1u<<0|1u<<8|1u<<12|1u<<30; // of stone, dead, stopped, in the air
constexpr std::array<int,3> steps{8,10,14}; // slow, middle, fast

class Ff9Atb final:public Provider,public TimeDoor {
public:
    const TimeDoor* time() const override {return this;}
    int clock(int speed) const override {return steps[std::size_t(speed<85?2:speed<170?1:0)];} // the player's 0 (fast) to 255, in the game's three
    int middle(const std::vector<int>&) const override {return 1;}                             // nobody is measured by the others
    int pace(int clock,std::uint32_t s) const override {return s&hasted?clock*3/2:s&slowed?clock*2/3:clock;}
    int gain(int pace,int,const Runner& who) const override {return who.statuses&still?0:pace;}
    int beat(std::uint32_t) const override {return 1;}
    int full() const override {return 60*160;}
    int full(const Runner& who) const override {return std::max(1,60-who.quickness)*160;}
    // `kind`: 0 they come from behind, 1 the party strikes first, 2 neither.
    std::vector<int> begin(int kind,const std::vector<bool>& there,const std::function<int()>& wide) const override {
        std::vector<int> out(there.size(),0);
        for(std::size_t i=0;i<out.size();++i)if(there[i]){
            const bool ours=i<4;
            out[i]=ours&&kind==0?0:ours&&kind==1?-1:wide(); // -1: all but a step; else a throw, of which what is left over by the length of the gauge counts
        }
        return out;
    }
};
}
std::unique_ptr<Provider> makeFf9Atb(const Tables&){return std::make_unique<Ff9Atb>();}
}
