#pragma once
#include "battle_state.h"
namespace seraph {
struct BattleDeathServices {
    std::function<void(unsigned)> clearWaitEffect,clearGuard,initATBWait,setPlayerModel;
    std::function<void(unsigned,unsigned,int)> setMagicStatus;
    std::function<bool(int)> hasDeathScript;
    std::function<bool(unsigned)> objectVisible;
    std::function<void(unsigned,bool)> setObjectVisible;
    std::function<void(unsigned,int)> setAnimation;
    std::function<void(unsigned,int,bool)> startAction;
};
void clearBattleGuard(BattleState&,unsigned,const BattleDeathServices&);
void clearBattleDeadStatus(BattleState&,unsigned,const BattleDeathServices&);
void clearBattleCommand(BattleState&,unsigned);
void addBattleDropItem(BattleState&,int);
void addBattleEnemyDropData(BattleState&,BattlePersistentState&,unsigned partySlots,unsigned actor);
void deadBattleCharacter(BattleState&,BattlePersistentState&,unsigned partySlots,unsigned actor,bool checkHook,const BattleDeathServices&);
}
