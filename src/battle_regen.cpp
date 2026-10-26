#include "battle_regen.h"
#include "battle_action_exec.h"
#include <algorithm>
namespace seraph {
namespace {
int word(std::int64_t n){const auto v=std::uint32_t(n);return v<=INT32_MAX?int(v):int(std::int64_t(v)-0x100000000LL);}
}
bool setBattleRegenStatus(BattleState& b,unsigned slot,int ticks){
    auto a=b.actor(slot);if(a.u32(0x98)&0x10U)return false;
    const bool added=!(a.u32(0xb8)&0x80U);
    if(added){a.put32(0xb8,a.u32(0xb8)|0x80U);a.put32(0x1c8,b.view().i32(0x7de0));}
    a.put32(0x1cc,ticks);return added;
}
int checkBattleRegenInterval(BattleState& b,unsigned slot){
    auto a=b.actor(slot);if(!(a.u32(0xb8)&0x80U))return 0;
    const int old=a.i32(0x1c8);a.put32(0x1c8,word(std::int64_t(old)-2));if(old>=2)return 0;
    a.put32(0xc8,std::max(a.i32(0x2c)/64,1));a.put32(0xbc,a.u32(0xbc)|0x11U);
    resolveBattleAttackTargets(b);auto v=b.view();v.put16(0x7db0,1);if(!v.u8(0x6e7c))v.put16(0x7db4,1);
    const int remaining=a.i32(0x1cc);a.put32(0x1cc,word(std::int64_t(remaining)-1));
    if(remaining<=1)a.put32(0xb8,a.u32(0xb8)&~0x80U);
    else a.put32(0x1c8,v.i32(0x7de0));
    return 3;
}
void applyBattlePeriodicStats(BattleState& b,unsigned slot,bool hpTick,bool mpTick,
    const std::function<void(unsigned)>& waitAnimation){
    auto a=b.actor(slot);const int side=a.i32(0x14);
    if((hpTick||mpTick)&&(side<0||side>1))throw Unsupported("before CheckChrStatusInterval periodic HP/MP work");
    if(hpTick){const int rate=b.view().i32(0x120+unsigned(side)*24);int hp=a.i32(0x30);
        if(rate>0){hp=std::min(a.i32(0x2c),word(std::int64_t(hp)+std::max(word(std::int64_t(a.i32(0x2c))*rate)/255,1)));a.put32(0x30,hp);}
        else if(rate<0){hp=word(std::int64_t(hp)+std::min(word(std::int64_t(a.i32(0x2c))*rate)/255,-1));
            if(hp<1){hp=0;if(!a.u8(0x62f))throw Unsupported("before CheckChrStatusInterval periodic HP/MP work");}a.put32(0x30,hp);}
        const auto state=a.u32(0xb8),next=(state&~0x20000000U)|(hp<=a.i32(0x2c)/8?0x20000000U:0);
        if(next!=state){if(!waitAnimation)throw Unsupported("CheckChrStatusInterval periodic health display requires SetChrWaitAnim ownership");
            a.put32(0xb8,next);waitAnimation(slot);}
    }
    if(mpTick){const int rate=b.view().i32(0x124+unsigned(side)*24),mp=a.i32(0x38),maximum=a.i32(0x34);
        if(rate<0)a.put32(0x38,std::max(0,word(std::int64_t(mp)+std::min(word(std::int64_t(maximum)*rate)/255,-1))));
        else if(rate>0)a.put32(0x38,std::min(maximum,word(std::int64_t(mp)+std::max(word(std::int64_t(maximum)*rate)/255,1))));
    }
}
}
