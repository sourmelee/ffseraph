#pragma once
#include "battle_state.h"

namespace seraph {
// Original SetMagicStatus numeric owners for Haste1, Slow2, Protect8 and Shell10.
// Durations use the native battle time unit and preserve signed word wrap.
bool setBattleFactorMagicStatus(BattleState&,unsigned slot,unsigned type,int duration);
// CheckMagicStatusInterval visits these shared timer owners at indices1/8/10.
// True requests the original SetChrWaitAnim refresh from the interval caller.
bool checkBattleFactorMagicStatusInterval(BattleState&,unsigned slot,unsigned type);
}
