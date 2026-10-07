#pragma once
#include "battle_state.h"

namespace seraph {
// Original CalcBattleFieldParam rebuilds the two song/dance tables from actual
// persistent magic records. No actor, persistent record or RNG owner is changed.
void calcBattleFieldParam(BattleState&,const BattlePersistentState&);
}
