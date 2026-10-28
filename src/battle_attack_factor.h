#pragma once
#include "battle_state.h"
namespace seraph {
// Original timed kind6; separate from the retained early factor owner.
bool queueBattleAttackFactor(BattleState&,unsigned slot,int duration,unsigned targets);
bool setBattleAttackFactor(BattleState&,unsigned slot,int duration);
bool checkBattleAttackFactorInterval(BattleState&,unsigned slot);
}
