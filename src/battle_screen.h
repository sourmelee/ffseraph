#pragma once
#include "battle_state.h"

namespace seraph {
// Original signed32 shake/layer work, preserving byte aliases and shared RNG.
// Actor object-offset assignment belongs between actor shake and background Exec
// in BattleMain; this pure word-image driver does not fabricate object owners.
void battleShakeExec(BattleState&,unsigned base,BattleRandom&);
void battleScreenEffectExec(BattleState&,unsigned base);
void battleBackgroundExec(BattleState&,BattleRandom&);
void battleMainScreen(BattleState&,BattleRandom&);
}
