#pragma once
#include "battle_state.h"
namespace seraph {
// Native AddStatus/ClsStatus branches for Poison, Venom, Blind and Silence.
bool addBattleBasicAilments(BattleState&,unsigned,const std::function<void(unsigned)>& clearWaitEffect={});
void clearBattleBasicAilments(BattleState&,unsigned);
// Check only the first unfinished reflection actor when upgrading an old stop.
bool basicAilmentLegacyStepOwned(const BattleState&,bool clearing);
}
