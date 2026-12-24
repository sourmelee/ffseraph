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
struct BattleVictoryContinuationServices {
    int activePartyCount=0;
    bool retainItemResultBoundary=false; // Exact archived failed-tick verification only.
    std::function<void(int,int)> addExp;
    std::function<bool(int)> levelUp;
    std::function<void(int)> topMessage;
    std::function<bool(unsigned)> apEligible;
    std::function<bool(int,int)> addAp;
    std::function<std::string(unsigned)> jobText;
    const std::vector<std::pair<int,int>>* learnedEntries=nullptr;
    std::function<std::string(int,int)> learnedText;
};
inline bool battleVictoryApLegacyBoundary(const std::string& reason) {
    return reason.rfind("BattleScene retained BattleScaduleWin requires original AddAp ownership: formation ",0)==0;
}
void stepBattleVictoryContinuation(BattleState&,const BattleVictoryContinuationServices&);
struct BattleResultText {std::string text;int x=0,y=0,flags=0;std::uint32_t color=0xffffffffU;};
struct BattleResultPresentation {
    std::array<std::array<int,4>,2> windows;
    std::vector<BattleResultText> text;
};
// What the results say, without places: gil, EXP and (when there is any) AP
// with their names, the column titles, and a row for each party place.
struct BattleVictoryResult {
    struct Row {std::string name,exp,ap;bool present=false,expUp=false,apUp=false;};
    std::vector<std::array<std::string,2>> totals;
    std::array<std::string,3> titles;
    std::vector<Row> rows;
    bool right=false; // the party stands at the left after a back attack
};
std::optional<BattleVictoryResult> battleVictoryResult(const BattleState&,unsigned partyCount,
    const std::function<std::string(int)>& message,const std::function<std::array<std::string,3>(unsigned)>& memberText);
std::optional<BattleResultPresentation> battleVictoryPresentation(const BattleState&,unsigned partyCount,
    const std::function<std::string(int)>& message,const std::function<std::array<std::string,3>(unsigned)>& memberText);
}
