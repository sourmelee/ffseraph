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
struct BattleMemberTables;
struct BattleVictoryRewardServices {
    int activePartyCount=0;
    std::function<void(unsigned)> pose;
    std::function<void(std::int32_t)> addMoney;
};
// Original Win case1: pose, member bonus sums, actual gil grant, per-survivor
// EXP and AP eligibility. EXP/AP distribution and result windows remain separate.
void prepareBattleVictoryRewards(BattleState&,const BattlePersistentState&,
    const BattleMemberTables&,const BattleVictoryRewardServices&);
}
