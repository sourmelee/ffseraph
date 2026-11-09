#pragma once
#include "battle_state.h"
#include "battle_control.h"
#include "battle_field_param.h"
namespace seraph {
// Original AddStatus masks0..3 only. Other status owners remain explicit.
bool addBattlePoisonStatus(BattleState&,unsigned slot);
// Original interval with owned ailments, Float, factors, Regen, Sap/Stop/Doom and periodic HP/MP.
// Expired factors request the original wait-animation/status-display refresh.
// True returns before ATB for element expiry or queued status work.
bool advanceBattlePoisonInterval(BattleState&,const std::function<void(unsigned)>& waitAnimation={},
    const BattleControlServices& control={},BattleRandom* intervalRandom=nullptr,
    const BattleFieldElementPalette& fieldElementPalette={});
}
