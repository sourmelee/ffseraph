#pragma once
#include "battle_death.h"
namespace seraph {
struct BattleAutoCommandServices {
    std::function<void()> cancelMenu;
    std::function<void(unsigned,int)> setCommand;
    std::function<bool(unsigned,int)> startGuestScript;
    std::function<bool(int)> hasConfusedScript;
};
bool checkBattlePlayerAutoCommand(BattleState&,BattlePersistentState&,unsigned,const BattleAutoCommandServices&);
bool checkBattleEnemyAutoAction(BattleState&,BattlePersistentState&,unsigned,const BattleAutoCommandServices&);
bool addBattleAutoStatus(BattleState&,BattlePersistentState&,unsigned,const BattleDeathServices&,
    const std::function<bool(unsigned)>&);
void clearBattleAutoStatus(BattleState&,unsigned);
bool autoStatusLegacyStepOwned(const BattleState&,bool clearing);
}
