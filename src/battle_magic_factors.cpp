#include "battle_magic_factors.h"

namespace seraph {
namespace {
int word(std::int64_t n){const auto u=std::uint32_t(n);return u<=INT32_MAX?int(u):int(std::int64_t(u)-0x100000000LL);}
struct Factor {unsigned field,timer;int value;bool higher;};
Factor factor(unsigned type){switch(type){
    case 1:return {0x138,0x1b4,24,true};
    case 2:return {0x138,0x1b4,8,false};
    // Lowered attack, defence and magic defence (tests/fixtures/factor_down_arm.txt).
    case 7:return {0x140,0x1b8,24,false};
    case 9:return {0x144,0x1bc,40,true};
    case 11:return {0x14c,0x1c0,40,true};
    case 8:return {0x144,0x1bc,24,false};
    case 10:return {0x14c,0x1c0,24,false};
    default:throw Unsupported("SetMagicStatus requires its native non-factor status owner");
}}
}
bool setBattleFactorMagicStatus(BattleState& b,unsigned slot,unsigned type,int duration){
    const auto f=factor(type);auto a=b.actor(slot);
    if(a.u32(0x98)&(1U<<(type&31U)))return false;
    const int old=a.i32(f.field),time=word(std::int64_t(b.view().i32(0x7de0))*duration);
    const bool changed=f.higher?old<f.value:old>f.value;
    const bool same=f.higher?old>=f.value:old<=f.value;
    a.put32(f.field,f.value);
    if(same&&time<=a.i32(f.timer))return false;
    a.put32(f.timer,time);return changed;
}
bool checkBattleFactorMagicStatusInterval(BattleState& b,unsigned slot,unsigned type){
    unsigned timer,field;int neutral;
    switch(type){
    case 1:timer=0x1b4;field=0x138;neutral=16;break;
    case 8:timer=0x1bc;field=0x144;neutral=32;break;
    case 10:timer=0x1c0;field=0x14c;neutral=32;break;
    default:throw Unsupported("CheckMagicStatusInterval requires its native non-factor status owner");
    }
    auto a=b.actor(slot);const int old=a.i32(timer);
    if(old>0||a.i32(field)!=neutral){const int next=word(std::int64_t(old)-1);a.put32(timer,next);
        if(next==0||old<1){a.put32(field,neutral);return true;}}
    return false;
}
}
