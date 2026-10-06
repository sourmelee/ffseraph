#include "battle_initiative.h"
#include <algorithm>

namespace seraph {
namespace {
std::int32_t s32(std::int64_t value) {
    const auto bits=std::uint32_t(value);
    return bits<=INT32_MAX?std::int32_t(bits):std::int32_t(std::int64_t(bits)-0x100000000LL);
}
bool present(ConstBattleImageView actor) {
    // The original owners write a binary byte. Refuse malformed native state
    // rather than erase the decompile's special first-enemy counting behavior.
    if(actor.u8(0)>1) throw Unsupported("InitBtlStatus requires binary actor presence");
    return actor.u8(0)!=0;
}
}
void initBattleStatus(BattleState& battle,unsigned partySlots,BattleRandom& random,const BattleInitiativeMember& member) {
    if(partySlots>5) throw Unsupported("InitBtlStatus party count exceeds original party slots");
    std::int32_t enemySum=0,partySum=0;unsigned enemies=0,party=0;bool special=false;
    for(unsigned slot=5;slot<13;++slot) {
        const auto actor=battle.actor(slot);if(!present(actor)) continue;
        ++enemies;enemySum=s32(std::int64_t(enemySum)+actor.i32(0x28));
        special=special || actor.i32(0xa4)!=0;
    }
    for(unsigned slot=0;slot<partySlots;++slot) {
        const auto actor=battle.actor(slot);if(!present(actor)) continue;
        ++party;partySum=s32(std::int64_t(partySum)+actor.i32(0x28));
    }
    const auto enemyAverage=std::max(1,enemies?enemySum/int(enemies):enemySum);
    const auto partyAverage=std::max(1,party?partySum/int(party):partySum);
    auto bc=battle.view();
    if(!special && !(bc.u32(0x7de8)&0xf)) {
        const auto threshold=std::max(225,s32(std::int64_t(partyAverage)-enemyAverage)/4+239);
        const auto roll=random.rand(256);
        if(roll<threshold) {
            if(roll>=224) bc.put32(0x7de8,bc.u32(0x7de8)|1);
        } else {
            const bool sneak=random.rand(256)<191;const unsigned bit=sneak?2:4,offset=sneak?0x158:0x15c;
            bc.put32(0x7de8,bc.u32(0x7de8)|bit);
            for(unsigned slot=0;slot<partySlots;++slot) {
                if(!present(battle.actor(slot))) continue;
                const auto record=member?member(slot):nullptr;
                if(!record) throw Unsupported("InitBtlStatus ambush cancellation needs persistent member ownership");
                const auto modifier=record->view().i32(offset);
                if(modifier>0 && random.rand(100)<modifier) {bc.put32(0x7de8,bc.u32(0x7de8)&~bit);break;}
            }
        }
    }
    const auto ratio=std::clamp(s32(std::int64_t(enemyAverage)*256)/partyAverage,64,512);
    bc.put32(0x7e88,s32(std::int64_t(bc.i32(0x7de0))*ratio)/256);
}
void initBattleAmbushDebt(BattleState& battle) {
    auto bc=battle.view();if(bc.u32(0x7de8)&6) bc.put32(0x7e80,bc.u32(0x7e00));
}
}
