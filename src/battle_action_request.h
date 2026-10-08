#pragma once
#include "battle_state.h"
namespace seraph {
// Reached TARGET2 and enemy command request leaves. Other target/action branches
// remain explicit boundaries; these helpers do not verify whole action execution.
void setBattleScriptRandomPartyTarget(BattleState&,BattlePersistentState&,unsigned partySlots,unsigned mode);
bool requestBattleScriptEnemyCommand(BattleState&,const BattlePersistentState&,int type,int id,
    const std::function<void()>& checkEnemyPosition);
}
