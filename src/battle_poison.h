#pragma once
#include "battle_state.h"
namespace seraph {
// Original AddStatus masks0..3 only. Other status owners remain explicit.
bool addBattlePoisonStatus(BattleState&,unsigned slot);
// Original interval with poison/venom, Float and Haste/Slow/Protect/Shell factors.
// Expired factors request the original wait-animation/status-display refresh.
// True queues native damage and requires the scheduler to return before ATB.
bool advanceBattlePoisonInterval(BattleState&,const std::function<void(unsigned)>& waitAnimation={});
}
