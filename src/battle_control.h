#pragma once
#include "battle_state.h"
namespace seraph {
struct BattleControlServices {
    std::function<void(unsigned)> waitAnimation,clearWaitEffect;
    std::function<void(unsigned,bool)> deadCharacter;
    std::function<bool(unsigned,int)> gradualStone;
    bool utilityStatuses=false;
    bool attackFactor=false;
    bool partyUnharmed=false; // Player boost: Sap takes no HP from the party.
    std::function<void(unsigned)> initATBWait;
};
void resetBattleCommandAndWait(BattleState&,unsigned slot,const BattleControlServices&);
bool setBattleControlStatus(BattleState&,unsigned slot,unsigned type,int duration,const BattleControlServices& = {});
// Native results: 0 idle, 1 expired, 2 death requested.
int checkBattleControlInterval(BattleState&,unsigned slot,unsigned type,const BattleControlServices& = {});
}
