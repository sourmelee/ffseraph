#include "battle_shapes.h"
#include "battle_ailments.h"
#include "battle_incapacitation.h"
namespace seraph {
bool addBattleShapeStatus(BattleState& b,unsigned slot,const BattleDeathServices& services){
    auto a=b.actor(slot);const auto pending=a.u32(0xe4);
    if(pending&~0x187fU)throw Unsupported("AddStatus requires its native unowned ailment handler");
    if(pending&0x40U){
        if(a.i32(0x14)==1){a.put32(0x30,0);return false;}
        clearBattleDeadStatus(b,slot,services);clearBattleCommand(b,slot);
        a.put32(0xb4,a.u32(0xb4)|0x40U);return false;
    }
    const bool frog=((a.u32(0xb4)^(pending&0x30U))&0x20U)!=0;
    if(((pending&0x1808U)||((pending&0x30U)&&frog))&&(a.u32(0xb8)&0x200000U)&&!services.clearWaitEffect)
        throw Unsupported("Transformation requires its persistent wait-effect release owner");
    a.put32(0xe4,pending&0x180fU);addBattleIncapacitation(b,slot,services.clearWaitEffect);a.put32(0xe4,pending);
    if(pending&0x30U){
        a.put32(0xb4,a.u32(0xb4)^(pending&0x30U));a.put32(0xbc,a.u32(0xbc)|0x4000U);
        if(a.u32(0xb4)&0x20U){
            if(a.u32(0xb8)&0x200000U){a.put32(0x638,0);a.put32(0x500,0);a.put32(0xb8,a.u32(0xb8)&~0x200000U);services.clearWaitEffect(slot);}
            a.put32(0xb8,a.u32(0xb8)&~0x10000000U);a.put32(0xc0,a.u32(0xc0)&~0x100000U);
        }
    }
    return false;
}
void clearBattleShapeStatus(BattleState& b,unsigned slot){
    auto a=b.actor(slot);const auto queued=a.u32(0xdc),removed=queued&a.u32(0xb4);
    if(removed&~0x597fU)throw Unsupported("ClsStatus requires its native unowned ailment handler");
    // Native Stone removal also clears gradual petrification, even when the
    // request itself includes only Stone. Counter words are left untouched.
    a.put32(0xb4,a.u32(0xb4)&~((removed&0x140U)|((removed&0x40U)?0x100U:0U)));
    a.put32(0xdc,queued&~0x170U);clearBattleCureAilments(b,slot);a.put32(0xdc,queued);
    if(removed&0x30U){a.put32(0xb4,a.u32(0xb4)&~(removed&0x30U));a.put32(0xbc,a.u32(0xbc)|0x4000U);}
}
void setBattlePlayerTransform(BattleState& b,unsigned slot,const std::function<void(unsigned)>& model,const std::function<void(int)>& sound){
    auto a=b.actor(slot);if(!a.u8(0)||a.i32(0x14)!=0||!(a.u32(0xbc)&0x4000U))return;
    if(!model||!sound)throw Unsupported("SetPlayerTransform requires its original model/sound owners");
    sound(0x2d);model(slot);a.put32(0xbc,a.u32(0xbc)&~0x4000U);
}
bool shapeStatusLegacyStepOwned(const BattleState& b,bool clearing){
    for(unsigned k=0;k<13;++k){const auto a=b.actor(k);if(!a.u8(0)||!(a.u32(0xbc)&0x400U))continue;
        const auto mask=clearing?(a.u32(0xdc)&a.u32(0xb4)):a.u32(0xe4);
        return (mask&(clearing?0x170U:0x70U))&&!(mask&~(clearing?0x597fU:0x187fU));}
    return false;
}
}
