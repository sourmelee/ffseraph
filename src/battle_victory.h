#pragma once
#include "battle_state.h"

namespace seraph {
struct BattleEndCheckServices {
    int activePartyCount=0;
    std::function<void()> cancelMenu;
    std::function<void(unsigned)> hideStatus;
};
// Original CheckBattleEnd. Defeat takes precedence when both sides are gone.
// The status-display owner does not remove the actor's actual ailments.
bool checkBattleEnd(BattleState&,const BattleEndCheckServices&);
struct BattleVictoryServices {
    int activePartyCount=0;
    std::function<void(int,bool)> reserveBgm;
    std::function<void(unsigned)> moveHome;
};
// BattleScaduleWin case0: fanfare, original actor home movement and wait flags.
// Case1 retains its victory-pose and persistent-reward ownership boundary.
void stepBattleVictoryEntry(BattleState&,const BattleVictoryServices&);
}
