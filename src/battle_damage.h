#pragma once
#include "battle_state.h"
namespace seraph {
struct BattleDamageEffect {int controller=-1,duration=0;};
struct BattleDamageServices {
    std::function<void(unsigned)> hideStatus;
    std::function<BattleDamageEffect(unsigned)> reaction,miss,stun;
    std::function<BattleDamageEffect(unsigned,bool)> number;
    // Marks a display controller notCheckPlaying; optional elapsed delays MP/stun.
    std::function<void(int,std::optional<float>)> configure;
};
// Commit pending deltas; ReflectionDamage applies them to HP/MP later.
// Player boosts on the damage about to be shown and applied: none for the
// party, all of an enemy's HP for any damage to it.
void applyBattleDamageBoosts(BattleState&,const StoryBoosts&);
bool execBattleDamageAction(BattleState&,const BattleDamageServices&);
}
