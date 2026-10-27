#include "battle_petrification.h"
#include "battle_actors.h"
namespace seraph {
namespace {int word(std::int64_t n){const auto u=std::uint32_t(n);return int(u<=INT32_MAX?std::int64_t(u):std::int64_t(u)-0x100000000LL);}}
bool addBattleGradualStone(BattleState& b,unsigned slot,int step,const BattleDeathServices& services,const std::function<void(unsigned,bool)>& dead){
    auto a=b.actor(slot);const auto status=a.u32(0xb4);
    if(!(status&0x100U)){a.put32(0x1f8,0);a.put32(0xb4,status|0x100U);}
    else{const int count=word(std::int64_t(a.i32(0x1f8))+step);
        if(count>19&&a.i32(0x14)==1&&!dead)throw Unsupported("Gradual Stone expiry requires original enemy death ownership");
        a.put32(0x1f8,count);if(count>19){a.put32(0xb4,status&~0x100U);
            if(a.i32(0x14)==1){dead(slot,true);return true;}
            clearBattleDeadStatus(b,slot,services);clearBattleCommand(b,slot);a.put32(0xb4,a.u32(0xb4)|0x40U);return true;}}
    a.put32(0x1f4,word(std::int64_t(battleMyTimer(b,a))*5)/4);return false;
}
bool addBattlePetrificationStatus(BattleState& b,BattlePersistentState& game,unsigned slot,const BattleDeathServices& services,
    const std::function<bool(unsigned)>& automatic,const std::function<bool(unsigned,int)>& gradual){
    auto a=b.actor(slot);const auto pending=a.u32(0xe4);if(pending&~0x1f7fU)throw Unsupported("AddStatus requires its native unowned ailment handler");
    if(!(pending&0x40U)&&(pending&0x100U)){
        if(!gradual)throw Unsupported("AddStatus requires original gradual Stone ownership");
        if(gradual(slot,5)){if(a.i32(0x14)==1){a.put32(0x30,0);return true;}return false;}}
    a.put32(0xe4,pending&~0x100U);const bool result=addBattleAutoStatus(b,game,slot,services,automatic);a.put32(0xe4,pending);return result;
}
bool petrificationLegacyStepOwned(const BattleState& b,bool interval){
    for(unsigned k=0;k<13;++k){const auto a=b.actor(k);if(!a.u8(0))continue;
        if(interval){if((a.u8(0xb4)&0xc0U)||(a.u8(0xb9)&0xcU))continue;if(a.u32(0xb4)&0x100U)return true;}
        else if(a.u32(0xbc)&0x400U){const auto mask=a.u32(0xe4);return (mask&0x100U)&&!(mask&~0x1f7fU);}}
    return false;
}
}
