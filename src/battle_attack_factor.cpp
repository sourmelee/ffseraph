#include "battle_attack_factor.h"
namespace seraph {
namespace {
int word(std::int64_t n){const auto u=std::uint32_t(n);return u<=INT32_MAX?int(u):int(std::int64_t(u)-0x100000000LL);}
}
bool queueBattleAttackFactor(BattleState& b,unsigned slot,int duration,unsigned targets){
    auto a=b.actor(slot);if(a.u32(0x98)&0x40U)return false;
    a.put32(0xe8,a.u32(0xe8)|0x40U);a.put32(0x104,targets>=2?duration/2:duration);return true;
}
bool setBattleAttackFactor(BattleState& b,unsigned slot,int duration){
    auto a=b.actor(slot);if(a.u32(0x98)&0x40U)return false;
    const int old=a.i32(0x140),time=word(std::int64_t(b.view().i32(0x7de0))*duration);a.put32(0x140,40);
    if(old>=40&&time<=a.i32(0x1b8))return false;a.put32(0x1b8,time);return old<40;
}
bool checkBattleAttackFactorInterval(BattleState& b,unsigned slot){
    auto a=b.actor(slot);const int old=a.i32(0x1b8);
    if(old>0||a.i32(0x140)!=32){const int next=word(std::int64_t(old)-1);a.put32(0x1b8,next);
        if(next==0||old<1){a.put32(0x140,32);return true;}}
    return false;
}
}
