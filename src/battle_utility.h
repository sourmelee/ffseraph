#pragma once
#include "battle_state.h"
namespace seraph {
bool calcBattleUtilityMagicStatus(BattleState&,unsigned,unsigned type,int duration,unsigned targets);
bool setBattleUtilityMagicStatus(BattleState&,unsigned,unsigned type,int duration);
bool checkBattleUtilityMagicInterval(BattleState&,unsigned,unsigned type);
void applyBattleDispel(BattleState&,unsigned);
bool checkBattleMagicReflect(BattleState&,BattlePersistentState&,unsigned partySlots,unsigned caster,unsigned target);
void selectBattleReflectedTargets(BattleState&);
}
