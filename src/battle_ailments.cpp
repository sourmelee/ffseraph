#include "battle_ailments.h"
#include "battle_poison.h"
#include "battle_incapacitation.h"
namespace seraph {
bool addBattleBasicAilments(BattleState& b,unsigned slot,const std::function<void(unsigned)>& clearWaitEffect){
    auto a=b.actor(slot);const auto pending=a.u32(0xe4);
    if(pending&~battleBasicAppliedAilments)throw Unsupported("AddStatus requires its native unowned ailment handler");
    if((pending&8U)&&(a.u32(0xb8)&0x200000U)&&!clearWaitEffect)throw Unsupported("Silence requires its persistent wait-effect release owner");
    a.put32(0xb4,a.u32(0xb4)|(pending&(battleBasicAppliedAilments&~3U)));
    if(pending&8U){if(a.u32(0xb8)&0x200000U){a.put32(0x638,0);a.put32(0x500,0);a.put32(0xb8,a.u32(0xb8)&~0x200000U);clearWaitEffect(slot);}
        a.put32(0xb8,a.u32(0xb8)&~0x10000000U);a.put32(0xc0,a.u32(0xc0)&~0x100000U);}
    if(pending&3U){auto status=a.u32(0xb4)|(pending&3U);if(status&2U)status&=~1U;a.put32(0xb4,status);}
    // Reuse the independently verified timer calculation only for poison bits.
    if(pending&3U){const auto queued=a.u32(0xe4);a.put32(0xe4,queued&3U);addBattlePoisonStatus(b,slot);a.put32(0xe4,queued);}
    return false;
}
void clearBattleBasicAilments(BattleState& b,unsigned slot){auto a=b.actor(slot);const auto removed=a.u32(0xdc)&a.u32(0xb4);
    if(removed&~0xfU)throw Unsupported("ClsStatus requires its native unowned ailment handler");
    auto status=a.u32(0xb4)&~(removed&0xcU);if(removed&3U)status&=~3U;a.put32(0xb4,status);
}
void clearBattleCureAilments(BattleState& b,unsigned slot){
    auto a=b.actor(slot);const auto removed=a.u32(0xdc)&a.u32(0xb4);
    if(removed&~0x580fU)throw Unsupported("ClsStatus requires its native unowned ailment handler");
    // Original ClsStatus clears0x614c before Poison/Paralysis/Sleep. The newly
    // owned part is Curse0x4000; the existing helpers preserve the rest.
    a.put32(0xb4,a.u32(0xb4)&~(removed&0x4000U));clearBattleIncapacitation(b,slot);
}
bool cureAilmentLegacyStepOwned(const BattleState& b){
    for(unsigned k=0;k<13;++k){const auto a=b.actor(k);if(!a.u8(0)||!(a.u32(0xbc)&0x400U))continue;const auto removed=a.u32(0xdc)&a.u32(0xb4);return (removed&0x4000U)&&!(removed&~0x580fU);}
    return false;
}
bool basicAilmentLegacyStepOwned(const BattleState& b,bool clearing){
    for(unsigned k=0;k<13;++k){const auto a=b.actor(k);if(!a.u8(0)||!(a.u32(0xbc)&0x400U))continue;
        const auto pending=clearing?(a.u32(0xdc)&a.u32(0xb4)):a.u32(0xe4);
        const auto mask=clearing?0xfU:battleBasicAppliedAilments;
        return !(pending&~mask)&&(pending&(mask&~3U));}
    return false;
}

}
