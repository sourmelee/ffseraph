#pragma once
#include "battle_script_runtime.h"
namespace seraph {
int battlePhysicalScriptFrame(const BattleState&,const BattleScriptBuffer&);
int battleStrikeScriptFrame(const BattleState&,const BattleScriptBuffer&);
void applyBattleScriptPhysicalAttack(BattleState&,BattlePersistentState&,int selected,int power,unsigned element,unsigned race,int status,bool heal);
void setBattleScriptImpact(BattleState&,bool active,unsigned kind,int entry,unsigned variant);
void setBattleScriptPower(BattleState&,int selected,int power);
bool requestBattleScriptPartyAttack(BattleState&,const BattlePersistentState&,const std::function<void()>& checkEnemyPosition);
}
