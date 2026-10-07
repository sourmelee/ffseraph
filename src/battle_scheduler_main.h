#pragma once
#include "battle_state.h"

namespace seraph {
struct BattleSchedulerMainWork {
    unsigned stage=0,nextActor=0,passes=0;
    bool held=false; // Cached hold result for the current or most recent pass.
};
struct BattleSchedulerMainServices {
    // Original g_ActivePartyCount, supplied by the existing native party
    // partition owner. Actor presence does not define this count.
    int activePartyCount=0;
    std::function<bool(unsigned bank,unsigned actor,int mode,int id)> startScript;
    std::function<bool()> executeScript;
    std::function<void(const char*)> record;
};
// Frozen atb_hold, with the original signed count and config word. Counts above
// five retain a native ownership boundary before reading outside the party.
bool battleSchedulerAtbHeld(const BattleState&,int activePartyCount,int configActive);
// Original Main prefix: hold, indexed once-only actor hooks, formation monitor.
// An actual successful actor-hook start or yielded monitor completes this
// scheduler pass. The unported next CalcBattleFieldParam call remains explicit.
void stepBattleSchedulerMain(BattleSchedulerMainWork&,BattleState&,
    const BattlePersistentState&,const BattleSchedulerMainServices&);
}
