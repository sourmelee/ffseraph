#pragma once
#include "battle_script_runtime.h"
namespace seraph {
bool isMegaRaiseScriptFrame(const BattleState&,const BattleScriptBuffer&);
void setBattleRevivalScriptTarget(BattleState&,BattlePersistentState&,unsigned partySlots,unsigned mode);
void saveBattleScriptTargets(BattleState&,unsigned index);
void loadBattleScriptTargets(BattleState&,unsigned index);
void setBattleScriptAttackModifiers(BattleState&,int selected,unsigned element,unsigned race,int status);
void clearBattleScriptAttackModifiers(BattleState&,int selected);
void setBattleScriptRevivalHP(BattleState&,int selected,int value,const std::function<void(unsigned)>& waitAnimation={});
void requestBattleScriptDamagePhase(BattleState&);
void requestBattleScriptApplyPhase(BattleState&);
}
