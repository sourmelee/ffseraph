#pragma once
#include "battle_state.h"

namespace seraph {
// Original CalcBattleFieldParam rebuilds the two song/dance tables from actual
// persistent magic records. No actor, persistent record or RNG owner is changed.
void calcBattleFieldParam(BattleState&,const BattlePersistentState&);

// Palette callback receives the element mask and whether the tint is expiring.
using BattleFieldElementPalette=std::function<void(unsigned,bool)>;
void activateBattleFieldElement(BattleState&,const BattlePersistentState&,bool wait,const BattleFieldElementPalette&);
bool advanceBattleFieldElement(BattleState&,const BattleFieldElementPalette&);
}
