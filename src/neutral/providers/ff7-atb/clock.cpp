// Final Fantasy VII: the clock of battle.
//
// Everybody has a gauge that fills by their quickness beside the party's
// middle; haste and slow change its pace, stop and what is like it hold it.
// Statuses that wear off run on the same pace, or on a beat of their own.
// Read in BATTLE.X 800AE954 and BATINI.X 801B0668, 801B085C; equal on
// FFSentinel's bench (tools/ff7_battle_bench.py).
#include "clock.h"
#include <algorithm>
#include <array>

namespace seraph::neutral {
namespace {
constexpr std::uint32_t dead=1u<<0,asleep=1u<<2,hasted=1u<<8,slowed=1u<<9,stopped=1u<<10,petrified=1u<<14,paralysed=1u<<25;
constexpr int gaugeFull=0xFFFF,oursMore=50;
enum class Meeting {common,partyFirst,fromBehind,fromTheSides,betweenThem,arena}; // as the battle's program sorts the module's nine kinds
constexpr std::array<Meeting,9> kinds{Meeting::common,Meeting::partyFirst,Meeting::fromBehind,Meeting::fromTheSides,Meeting::betweenThem,
                                      Meeting::fromTheSides,Meeting::fromTheSides,Meeting::fromTheSides,Meeting::arena};

class Ff7Atb final:public Provider,public TimeDoor {
public:
    const TimeDoor* time() const override {return this;}
    int clock(int speed) const override {return 0x10000/((speed*480/256+120)*2);}
    int middle(const std::vector<int>& quickness) const override {
        int sum=0;
        for(const int q:quickness)sum+=q;
        const int many=std::max<int>(1,int(quickness.size()));
        return (sum+many-1)/many+oursMore;
    }
    int pace(int clock,std::uint32_t s) const override {return s&(dead|stopped)?0:s&slowed?clock:s&hasted?clock*4:clock*2;}
    int beat(std::uint32_t s) const override {return s&(dead|stopped)?0:s&slowed?34:s&hasted?136:68;}
    int gain(int pace,int middle,const Runner& who) const override {
        return who.statuses&(asleep|petrified|paralysed)?0:pace*(who.quickness+(who.ours?oursMore:0))/middle&0xFFFF;
    }
    int full() const override {return gaugeFull;}
    std::vector<int> begin(int kind,const std::vector<bool>& there,const std::function<int()>& wide) const override {
        const auto meeting=kinds[std::size_t(std::clamp(kind,0,8))];
        std::vector<int> out(there.size(),0);
        int best=0;
        for(std::size_t i=0;i<out.size();++i)if(there[i]){out[i]=wide()/2;best=std::max(best,out[i]);}
        for(std::size_t i=0;i<out.size();++i)if(there[i]){
            const bool ours=i<4;
            switch(meeting){
            case Meeting::common:case Meeting::arena:out[i]+=0xE000-best;break;
            case Meeting::partyFirst:case Meeting::fromTheSides:out[i]=ours?gaugeFull-1:out[i]/8;break;
            case Meeting::fromBehind:case Meeting::betweenThem:out[i]=ours?0:out[i]+0xF000-best;break;
            }
        }
        return out;
    }
};
}
std::unique_ptr<Provider> makeFf7Atb(const Tables&){return std::make_unique<Ff7Atb>();}
}
