#pragma once
#include "battle_state.h"
#include "battle_control.h"
namespace seraph {
// Original AddStatus masks0..3 only. Other status owners remain explicit.
bool addBattlePoisonStatus(BattleState&,unsigned slot);
// Original interval with owned ailments, Float, factors, Regen, Sap/Stop/Doom and periodic HP/MP.
// Expired factors request the original wait-animation/status-display refresh.
// True queues native damage/healing and returns before ATB. Periodic HP death
// and other status/element owners retain their explicit boundaries.
bool advanceBattlePoisonInterval(BattleState&,const std::function<void(unsigned)>& waitAnimation={},const BattleControlServices& control={},BattleRandom* intervalRandom=nullptr);
}
