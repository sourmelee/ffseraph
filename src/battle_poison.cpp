#include "battle_poison.h"
#include "battle_actors.h"
#include "battle_action_exec.h"
#include "battle_enemy.h"
#include "battle_timing.h"
#include "battle_magic_factors.h"
#include "battle_regen.h"
#include "battle_incapacitation.h"
#include "battle_utility.h"
#include "battle_attack_factor.h"
#include <algorithm>
namespace seraph {
namespace {
std::int32_t s32(std::int64_t n){const auto bits=std::uint32_t(n);return bits<=0x7fffffffU?std::int32_t(bits):std::int32_t(std::int64_t(bits)-0x100000000LL);}
std::int32_t poisonTimer(const BattleState& b,ConstBattleImageView a){return s32(std::int64_t(battleMyTimer(b,a))*5)/4;}
}
bool addBattlePoisonStatus(BattleState& b,unsigned slot){
    auto a=b.actor(slot);const auto pending=a.u32(0xe4);
    if(pending&~3U)throw Unsupported("AddStatus requires the original non-poison status owner");
    if(pending&3U){auto status=a.u32(0xb4)|(pending&3U);if(status&2U)status&=~1U;a.put32(0xb4,status);a.put32(0x1d8,poisonTimer(b,a));}
    return false; // These branches do not request death/rebuild; the outer reflection clears pending work.
}
bool advanceBattlePoisonInterval(BattleState& b,const std::function<void(unsigned)>& waitAnimation,
    const BattleControlServices& control,BattleRandom* intervalRandom,const BattleFieldElementPalette& fieldElementPalette) {
    const auto c=b.view();
    if(c.i32(0x15c)>0&&c.i32(0x15c)<=16)return advanceBattleFieldElement(b,fieldElementPalette);
    const bool hpTick=c.i32(0x14c)>0&&c.i32(0x14c)<=16,mpTick=c.i32(0x150)>0&&c.i32(0x150)<=16;
    bool controlWork=false;
    for(unsigned slot=0;slot<13;++slot) {
        const auto a=b.actor(slot);
        if(!a.u8(0) || (a.u8(0xb4)&0xc0U) || (a.u8(0xb9)&0xcU)) continue;
        controlWork|=(a.u32(0xb8)&0x43U)||(a.u32(0x9c)&0x20028U);
        if(a.u32(0x9c)&(0x3fffeU&~(0x2053eU|(control.utilityStatuses?0x3000U:0U)|(control.attackFactor?0x40U:0U))))
            throw Unsupported("before CheckChrStatusInterval active magic status work");
        // The factor owner also holds the lowered values 24 / 40 / 40 from 0.1.208.
        const auto factor=[&](unsigned field){const int n=a.i32(field);return n==24||n==32||(control.attackFactor&&n==40);};
        if((control.attackFactor?!factor(0x140):(a.i32(0x1b8)>0||a.i32(0x140)!=32)) ||
           (a.i32(0x138)!=8&&a.i32(0x138)!=16&&a.i32(0x138)!=24) ||
           !factor(0x144) || !factor(0x14c))
            throw Unsupported("before CheckChrStatusInterval factor status work");
        for(unsigned timer:{0x1e0U,0x1e4U,0x1e8U}) if(a.i32(timer)>0&&(timer!=0x1e0U||!control.utilityStatuses))
            throw Unsupported("before CheckChrStatusInterval timed magic status work");
        if(((a.u32(0xb4)&0x100U)&&!control.gradualStone)||((a.u32(0xb4)&0x1800U)&&(!intervalRandom||!waitAnimation)))
            throw Unsupported("before CheckChrStatusInterval ailment work");
    }
    // Validate periodic death/display dependencies on a value copy before any
    // original global timer or actor word is changed.
    if(hpTick||mpTick){auto probe=b;for(unsigned slot=0;slot<13;++slot){const auto a=probe.actor(slot);
        if(a.u8(0)&&!(a.u8(0xb4)&0xc0U)&&!(a.u8(0xb9)&0xcU))
            applyBattlePeriodicStats(probe,slot,hpTick,mpTick,waitAnimation?std::function<void(unsigned)>([](unsigned){}):std::function<void(unsigned)>{});}}
    if(controlWork){auto probe=b;auto services=control;
        services.waitAnimation=waitAnimation?std::function<void(unsigned)>([](unsigned){}):std::function<void(unsigned)>{};
        if(control.deadCharacter)services.deadCharacter=[](unsigned,bool){};
        if(control.clearWaitEffect)services.clearWaitEffect=[](unsigned){};
        for(unsigned slot=0;slot<13;++slot){auto a=probe.actor(slot);if(!a.u8(0)||(a.u8(0xb4)&0xc0U)||(a.u8(0xb9)&0xcU))continue;
            for(unsigned type:{3U,5U,17U})if(a.u32(0x9c)&(1U<<type))setBattleControlStatus(probe,slot,type,10,services);
            for(unsigned type:{3U,5U,17U})if(checkBattleControlInterval(probe,slot,type,services)&&!waitAnimation)throw Unsupported("Control status expiry requires SetChrWaitAnim ownership");
        }}
    if(!waitAnimation){auto probe=b;
        for(unsigned slot=0;slot<13;++slot){auto a=probe.actor(slot);if(!a.u8(0)||(a.u8(0xb4)&0xc0U)||(a.u8(0xb9)&0xcU))continue;
            for(unsigned type:{1U,2U,8U,10U})if(a.u32(0x9c)&(1U<<type))setBattleFactorMagicStatus(probe,slot,type,10);
            if(control.utilityStatuses){for(unsigned type:{12U,13U})if(a.u32(0x9c)&(1U<<type))setBattleUtilityMagicStatus(probe,slot,type,10);
                if(checkBattleUtilityMagicInterval(probe,slot,13))throw Unsupported("Utility status expiry requires SetChrWaitAnim ownership");}
            if(control.attackFactor){if(a.u32(0x9c)&0x40U)setBattleAttackFactor(probe,slot,10);if(checkBattleAttackFactorInterval(probe,slot))throw Unsupported("CheckChrStatusInterval factor expiry requires SetChrWaitAnim ownership");}
            for(unsigned type:{1U,8U,10U})if(checkBattleFactorMagicStatusInterval(probe,slot,type))
                throw Unsupported("CheckChrStatusInterval factor expiry requires SetChrWaitAnim ownership");
        }
    }
    auto v=b.view();
    advanceBattleFieldElement(b,fieldElementPalette);
    for(unsigned timer:{0x14cU,0x150U}) if(v.i32(timer)>0)
        v.put32(timer,s32(std::int64_t(v.i32(timer))-16));
    if(hpTick)v.put32(0x14c,s32(std::int64_t(v.i32(0x7de0))*4));
    if(mpTick)v.put32(0x150,s32(std::int64_t(v.i32(0x7de0))*4));
    auto statusServices=control;statusServices.waitAnimation=waitAnimation;
    bool queued=false;
    for(unsigned slot=0;slot<13;++slot) {
        auto a=b.actor(slot);
        if(!a.u8(0)||(a.u8(0xb4)&0xc0U)||(a.u8(0xb9)&0xcU))continue;
        applyBattlePeriodicStats(b,slot,hpTick,mpTick,waitAnimation);
        if(a.u32(0x9c)&1U)setBattleMagicFloatStatus(a);
        for(unsigned type:{1U,2U,3U,4U,5U,6U,8U,10U,12U,13U,17U})if((type!=6||control.attackFactor)&&(a.u32(0x9c)&(1U<<type))){
            if(type==6)setBattleAttackFactor(b,slot,10);else if(type==12||type==13)setBattleUtilityMagicStatus(b,slot,type,10);else if(type==4)setBattleRegenStatus(b,slot,10);else if(type==3||type==5||type==17)setBattleControlStatus(b,slot,type,10,statusServices);else setBattleFactorMagicStatus(b,slot,type,10);}
        bool changed=false;
        for(unsigned type:{1U,3U,4U,5U,6U,8U,10U,13U,17U}){
            if(type==6&&!control.attackFactor)continue;
            const int result=type==6?int(checkBattleAttackFactorInterval(b,slot)):type==13?int(checkBattleUtilityMagicInterval(b,slot,type)):type==4?checkBattleRegenInterval(b,slot):(type==3||type==5||type==17)?checkBattleControlInterval(b,slot,type,statusServices):int(checkBattleFactorMagicStatusInterval(b,slot,type));
            if(result==3){queued=true;v.put8(0x7db3,1);}else if(result==2){queued=true;changed=true;}else if(result==1)changed=true;
        }
        if(!(a.u32(0xb8)&2U)&&(a.u32(0xb4)&0x100U)){
            a.put32(0x1f4,s32(std::int64_t(a.i32(0x1f4))-a.i32(0x138)));
            if(a.i32(0x1f4)<1){
                if(control.gradualStone(slot,1)){queued|=a.i32(0x14)==1&&a.u8(0x504);waitAnimation(slot);continue;}
                changed=true;
            }
        }
        if(intervalRandom)changed=checkBattleIncapacitationInterval(b,*intervalRandom,slot)||changed;
        if(!(a.u32(0xb8)&2U)&&(a.u32(0xb4)&3U)){
            const auto counter=s32(std::int64_t(a.i32(0x1d8))-a.i32(0x138));a.put32(0x1d8,counter);
            if(counter<1){
                const auto vit=std::max<int>(0,battleCharacterParam(b,a,0,7));
                const auto product=s32(std::int64_t(vit)*a.i32(0x2c));
                const auto high=s32((std::int64_t(product)*-0x51eb851fLL)>>32);
                const int divisor=(a.u32(0xb4)&2U)?8:16;
                const auto damage=std::max<int>(1,s32(std::int64_t((high>>10)-(high>>31))+a.i32(0x2c)/divisor));
                a.put32(0xc8,-damage);a.put32(0xbc,a.u32(0xbc)|0x11U);a.put32(0x1d8,poisonTimer(b,a));
                resolveBattleAttackTargets(b);v.put16(0x7db0,1);if(!v.u8(0x6e7c))v.put16(0x7db4,1);queued=true;
            }
        }
        if(changed)waitAnimation(slot);
    }
    return queued;
}
}
