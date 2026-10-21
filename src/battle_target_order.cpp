#include "battle_target_order.h"
#include <algorithm>
#include <cmath>
namespace seraph {
BattleEnemyTargetOrder battleEnemyTargetOrder(const BattleState& b,const BattleEnemyTargetBoxes& boxes){
    BattleEnemyTargetOrder out;out.keys.fill(0x7fffffff);std::vector<std::pair<std::int64_t,unsigned>> ordered;
    for(unsigned slot=5;slot<13;++slot){const auto a=b.actor(slot);
        if(!a.u8(0)||!a.u64(0x648))continue;
        if(a.i32(0x14)==1){if(a.u32(0xb4)&0xc0U)continue;}
        else if(a.i32(0x14)==0&&(a.u32(0xb8)&0x20400U))continue;
        if(!boxes[slot-5])throw Unsupported("Enemy target order requires its original model box");
        const auto size=*boxes[slot-5];const float x=float(a.i32(0x63c))-size[0]*0.5f,y=float(a.i32(0x640))+size[1]*0.5f;
        if(!std::isfinite(x)||!std::isfinite(y)||x<-2147483648.f||x>=2147483648.f||y<-2147483648.f||y>=2147483648.f)
            throw Unsupported("Enemy target order exceeds its verified finite coordinate range");
        const auto packed=(std::uint32_t(std::int32_t(x))<<20)|(std::uint32_t(std::int32_t(y))<<8)|(13-slot);
        const std::int64_t key=packed<=0x7fffffffU?std::int64_t(packed):std::int64_t(packed)-0x100000000LL;
        ordered.emplace_back(key,slot);
    }
    // Unique low-byte8..1 preserves native tie order even for equal screen boxes.
    std::sort(ordered.begin(),ordered.end());
    for(std::size_t i=0;i<ordered.size();++i)out.keys[i]=ordered[i].first;
    for(auto i=ordered.rbegin();i!=ordered.rend();++i)out.slots.push_back(i->second);
    return out;
}
}
