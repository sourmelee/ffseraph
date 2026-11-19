#pragma once
#include "battle_script_runtime.h"
#include "battle_command_commit.h"
namespace seraph {
int battlePhysicalScriptFrame(const BattleState&,const BattleScriptBuffer&);
int battleStrikeScriptFrame(const BattleState&,const BattleScriptBuffer&);
int battleBoostJumpScriptFrame(const BattleState&,const BattleScriptBuffer&);
int battleDragoonJumpScriptFrame(const BattleState&,const BattleScriptBuffer&);
bool transferBattleDragoonJumpCommand(BattleState&,BattlePersistentState&,int selected,unsigned command,const BattleCommandCommitServices&);
bool transferBattleBoostJumpCommand(BattleState&,BattlePersistentState&,int selected,unsigned command,const BattleCommandCommitServices&);
void setBattleScriptShake(BattleState&,bool active,unsigned x,unsigned y,unsigned frequency);
void applyBattleScriptPhysicalAttack(BattleState&,BattlePersistentState&,int selected,int power,unsigned element,unsigned race,int status,bool heal);
void applyBattleScriptNormalMagicAttack(BattleState&,BattlePersistentState&,int selected,bool useInt,bool heal,int power,int base,unsigned element,unsigned race,int status);
void setBattleScriptImpact(BattleState&,bool active,unsigned kind,int entry,unsigned variant);
void setBattleScriptPower(BattleState&,int selected,int power);
bool requestBattleScriptPartyAttack(BattleState&,const BattlePersistentState&,const std::function<void()>& checkEnemyPosition,
    const std::function<void(unsigned)>& hideStatus={});
// BSC_SetAction's party branch for magic (type 1) and items (type 2) with an explicit TARGET:
// +0x46c / +0x468 / +0x424 + 4 * pass = id / type / id, then SetPlayAction(actor, 2).
bool requestBattleScriptPartyUse(BattleState&,const BattlePersistentState&,int type,int id,const std::function<void()>& checkEnemyPosition,
    const std::function<void(unsigned)>& hideStatus={});
}
