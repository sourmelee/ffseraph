#pragma once
#include "battle_state.h"
namespace seraph {
// Original AddStatus masks0..3 only. Other status owners remain explicit.
bool addBattlePoisonStatus(BattleState&,unsigned slot);
// Original interval with only poison/venom and existing inert/Float work.
// True queues native damage and requires the scheduler to return before ATB.
bool advanceBattlePoisonInterval(BattleState&);
}
