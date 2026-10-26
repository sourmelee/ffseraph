#pragma once
#include "battle_state.h"
namespace seraph {
bool setBattleRegenStatus(BattleState&,unsigned slot,int ticks);
// Original index4 result: 0 idle, 3 queued healing (including final tick).
int checkBattleRegenInterval(BattleState&,unsigned slot);
// Native side HP/MP periodic arithmetic and critical display. Fatal HP updates
// requiring DeadBtlCharacter retain the existing periodic ownership boundary.
void applyBattlePeriodicStats(BattleState&,unsigned slot,bool hpTick,bool mpTick,
    const std::function<void(unsigned)>& waitAnimation);
}
