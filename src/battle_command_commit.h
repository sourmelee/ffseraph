#pragma once
#include "battle_state.h"
namespace seraph {
struct BattleCommandCommitServices {
    std::function<void(unsigned)> clearWaitEffect,waitAnimation,releaseMenuList;
    bool retainMemorandomBoundary=false; // Only for full verification of the archived pre-correction stop.
};
void setBattleCommand(BattleState&,BattlePersistentState&,unsigned,int,const BattleCommandCommitServices&);
void endBattleMenu(BattleState&,BattlePersistentState&,bool,const BattleCommandCommitServices&);
}
