#pragma once
#include "battle_state.h"
namespace seraph {
// Reached TARGET2 and explicit-target enemy command/magic/item request leaves. Other target/action branches
// remain explicit boundaries; these helpers do not verify whole action execution.
// Native action target rebuild. Random party targeting consumes a new draw at
// swing time and does not touch the suspended script frame.
void setBattleActionTargetBuffer(BattleState&,BattlePersistentState&,unsigned partySlots,unsigned mode,std::uint64_t chosen=0,
    const std::function<std::optional<unsigned>()>& enemyFallback={},bool retainEnemyFallback=false);
void setBattleScriptRandomPartyTarget(BattleState&,BattlePersistentState&,unsigned partySlots,unsigned mode);
bool requestBattleScriptEnemyCommand(BattleState&,const BattlePersistentState&,int type,int id,
    const std::function<void()>& checkEnemyPosition,bool retainLegacyMagicBoundary=false);
}
