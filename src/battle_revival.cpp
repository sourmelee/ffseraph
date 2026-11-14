#include "battle_revival.h"
#include "battle_incapacitation.h"
#include <algorithm>
namespace seraph {
namespace {
int word(std::int64_t n){const auto u=std::uint32_t(n);return u<=INT32_MAX?int(u):int(std::int64_t(u)-0x100000000LL);}
}
void clearBattleKOStatus(BattleState& b,BattleRandom& random,unsigned slot){
    auto a=b.actor(slot);
    if(!(a.u32(0xdc)&a.u32(0xb4)&0x80U))throw Unsupported("KO removal requires an actual pending KO bit");
    // Native ClsStatus restores HP here; ReturnBtlCharacter clears KO later.
    const int maximum=a.i32(0x2c);
    if(a.i32(0xbc)>=0&&a.i32(0x14)!=1){
        const int part=maximum/16;
        const int heal=std::max(word(std::int64_t(random.rand(std::max(0,part)))+part),1);
        const int next=word(std::int64_t(a.i32(0x30))+heal);a.put32(0x30,next);
        if(next<=maximum)return;
    }
    a.put32(0x30,maximum);
}
void clearBattleRestorationAilments(BattleState& b,unsigned slot) {
    auto a=b.actor(slot);
    const auto queued=a.u32(0xdc),removed=queued&a.u32(0xb4);
    if(removed&0x80U)throw Unsupported("Restoration of KO requires the revival owner");
    const auto common=(removed&0x614cU)|((removed&0x40U)?0x100U:0U);
    if(common)a.put32(0xb4,a.u32(0xb4)&~common);
    if(removed&0x600U){
        a.put32(0xb4,a.u32(0xb4)&~(removed&0x600U));
        clearBattleCommand(b,slot);
    }
    a.put32(0xdc,queued&0x1803U);
    clearBattleIncapacitation(b,slot);
    a.put32(0xdc,queued);
    if(removed&0x30U){
        a.put32(0xb4,a.u32(0xb4)&~(removed&0x30U));
        a.put32(0xbc,a.u32(0xbc)|0x4000U);
    }
}
void returnBattleCharacter(BattleState& b,unsigned slot,const BattleDeathServices& s){
    auto a=b.actor(slot);const int side=a.i32(0x14);
    if(!s.startAction||!s.clearGuard||!s.clearWaitEffect||!s.initATBWait||(side==0&&!s.setPlayerModel)||(a.u32(0x9c)&&!s.setMagicStatus))
        throw Unsupported("Revival requires its original action/status/model/ATB services");
    a.put32(0xb4,a.u32(0xb4)&~0x80U);
    int action=16;
    if(side==1){action=22;auto v=b.view();v.put32(0x7e00,v.u32(0x7e00)+1U);v.put32(0x7dec,v.u32(0x7dec)|0x4000U);}
    else a.put32(0x638,0);
    s.startAction(slot,action,false);clearBattleDeadStatus(b,slot,s);
    a.put32(0xb8,(a.u32(0xb8)&~0x20000000U)|(a.i32(0x30)<=a.i32(0x2c)/8?0x20000000U:0));
    if(side==0)s.setPlayerModel(slot);
    clearBattleCommand(b,slot);s.initATBWait(slot);
}
}
