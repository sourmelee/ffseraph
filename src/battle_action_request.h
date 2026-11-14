#pragma once
#include "battle_state.h"
namespace seraph {
// Reached TARGET2 and explicit-target enemy command/magic/item request leaves.
// Physical target modes 0/1/2/4/5/6/9 share the original list owners; other
// target/action branches remain bounded. These helpers do not verify a whole action.
// Native action target rebuild. Random party targeting consumes a new draw at
// swing time and does not touch the suspended script frame.
void setBattleActionTargetBuffer(BattleState&,BattlePersistentState&,unsigned partySlots,unsigned mode,std::uint64_t chosen=0,
    const std::function<std::optional<unsigned>()>& enemyFallback={},bool retainEnemyFallback=false,bool retainTargetModes=false);
void setBattleFallenTargetBuffer(BattleState&,unsigned partySlots,bool enemies,unsigned mask);
void setBattleScriptRandomPartyTarget(BattleState&,BattlePersistentState&,unsigned partySlots,unsigned mode);
// Standalone SetRandomTarget preserves the action/alternate buffers and mask.
bool setBattleRandomTarget(BattleState&,BattlePersistentState&,unsigned partySlots,int side,unsigned mask,std::optional<unsigned> exclude={});
bool requestBattleScriptEnemyCommand(BattleState&,const BattlePersistentState&,int type,int id,
    const std::function<void()>& checkEnemyPosition,bool retainLegacyMagicBoundary=false,
    const std::function<void(unsigned)>& selectTargets={},bool retainDefaultTarget=false);
}
