#pragma once
#include "battle_death.h"
namespace seraph {
void clearBattleKOStatus(BattleState&,BattleRandom&,unsigned);
void clearBattleRestorationAilments(BattleState&,unsigned);
void returnBattleCharacter(BattleState&,unsigned,const BattleDeathServices&);
}
