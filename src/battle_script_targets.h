#pragma once
#include "battle_state.h"
namespace seraph {
// Original BSC_SetTarget owner. Cursor fallback is a named live model service,
// not an invented slot order; it is consulted only for an unusable enemy pick.
using BattleScriptEnemyTarget=std::function<std::optional<unsigned>()>;
bool setBattleScriptTarget(BattleState&,BattlePersistentState&,unsigned partySlots,unsigned mode,
    const BattleScriptEnemyTarget& cursorEnemy={});
void saveBattleScriptTargets(BattleState&,unsigned index);
void loadBattleScriptTargets(BattleState&,unsigned index);
}
