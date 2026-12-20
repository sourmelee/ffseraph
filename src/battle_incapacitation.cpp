#include "battle_incapacitation.h"
#include "battle_actors.h"
#include "battle_death.h"
#include <algorithm>
namespace seraph {
namespace {
int word(std::int64_t n){const auto u=std::uint32_t(n);return int(u<=INT32_MAX?std::int64_t(u):std::int64_t(u)-0x100000000LL);}
int quarter(const BattleState& b,ConstBattleImageView a){return battleMyTimer(b,a)/4;}
}
bool addBattleIncapacitation(BattleState& b,unsigned slot,const std::function<void(unsigned)>& clearWaitEffect){
    auto a=b.actor(slot);const auto pending=a.u32(0xe4);
    if(pending&~0x180fU)throw Unsupported("AddStatus requires its native unowned ailment handler");
    if((pending&0x1808U)&&(a.u32(0xb8)&0x200000U)&&!clearWaitEffect)throw Unsupported("Incapacitation requires its persistent wait-effect release owner");
    a.put32(0xe4,pending&0xfU);addBattleBasicAilments(b,slot,clearWaitEffect);a.put32(0xe4,pending);
    if(pending&0x1800U){BattleDeathServices services;services.clearWaitEffect=clearWaitEffect;clearBattleGuard(b,slot,services);
        if(pending&0x1000U){a.put32(0x22c,0xffff9c00U);a.put32(0x1c4,quarter(b,a));}
        if(pending&0x800U){a.put32(0x234,0xffff9c00U);a.put32(0x230,quarter(b,a));}
        a.put32(0xb4,a.u32(0xb4)|(pending&0x1800U));clearBattleCommand(b,slot);
    }
    return false;
}
void clearBattleIncapacitation(BattleState& b,unsigned slot){auto a=b.actor(slot);const auto removed=a.u32(0xdc)&a.u32(0xb4);
    if(removed&~0x180fU)throw Unsupported("ClsStatus requires its native unowned ailment handler");
    const auto queued=a.u32(0xdc);a.put32(0xdc,queued&0xfU);clearBattleBasicAilments(b,slot);a.put32(0xdc,queued);
    if(removed&0x1000U){a.put32(0x1c4,0);a.put32(0x22c,0);a.put32(0xb4,a.u32(0xb4)&~0x1000U);clearBattleCommand(b,slot);}
    if(removed&0x800U){a.put64(0x230,0);a.put32(0xb4,a.u32(0xb4)&~0x800U);clearBattleCommand(b,slot);}
}
bool checkBattleIncapacitationInterval(BattleState& b,BattleRandom& random,unsigned slot){auto a=b.actor(slot);if(a.u32(0xb8)&2U)return false;bool changed=false;
    for(unsigned kind=0;kind<2;++kind){const unsigned mask=kind?0x800U:0x1000U,counter=kind?0x230U:0x1c4U,fatigue=kind?0x234U:0x22cU;
        if(!(a.u32(0xb4)&mask))continue;const int next=word(std::int64_t(a.i32(counter))-a.i32(0x138));a.put32(counter,next);if(next>0)continue;
        const int roll=random.rand(10000),old=a.i32(fatigue);
        if(old<(kind?80008:80000)&&old/32<=roll){a.put32(counter,quarter(b,a));const int stat=kind?a.i32(0x48):std::max<int>(0,battleCharacterParam(b,a,-1,7));
            const int amount=word(std::int64_t(stat)*100+51200)/16;a.put32(fatigue,word(std::int64_t(old)+amount));
        }else{a.put32(counter,0);a.put32(fatigue,0);a.put32(0xb4,a.u32(0xb4)&~mask);changed=true;}
    }
    return changed;
}
bool incapacitationLegacyStepOwned(const BattleState& b,bool clearing){for(unsigned k=0;k<13;++k){const auto a=b.actor(k);if(!a.u8(0)||!(a.u32(0xbc)&0x400U))continue;
    const auto pending=clearing?(a.u32(0xdc)&a.u32(0xb4)):a.u32(0xe4);return !(pending&~0x180fU)&&(pending&0x1800U);}return false;}
bool incapacitationLegacyIntervalOwned(const BattleState& b){for(unsigned k=0;k<13;++k){const auto a=b.actor(k);if(!a.u8(0)||(a.u8(0xb4)&0xc0U)||(a.u8(0xb9)&0xcU))continue;
    if(a.u32(0xb4)&0x1900U)return !(a.u32(0xb4)&0x100U);}return false;}
}
