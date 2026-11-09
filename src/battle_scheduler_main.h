#pragma once
#include "battle_state.h"
#include "battle_control.h"
#include "battle_field_param.h"

namespace seraph {
struct BattleSchedulerMainWork {
    unsigned stage=0,nextActor=0,passes=0;
    bool held=false; // Cached hold result for the current or most recent pass.
    unsigned queuedActor=0;
};
struct BattleSchedulerMainServices {
    // Original g_ActivePartyCount, supplied by the existing native party
    // partition owner. Actor presence does not define this count.
    int activePartyCount=0;
    std::function<bool(unsigned bank,unsigned actor,int mode,int id)> startScript;
    std::function<bool()> executeScript;
    std::function<bool(unsigned)> playerAutoCommand,enemyAutoAction;
    // Optional continuation keeps the existing verified prefix usable without
    // acknowledging its retained CalcBattleFieldParam boundary.
    std::function<void()> calcFieldParam;
    std::function<void()> checkEnemyPosition;
    std::function<void(unsigned actor,int action,bool quiet)> startAction;
    std::function<void(unsigned actor)> clearWaitEffect;
    std::function<void(unsigned actor)> setWaitAnim;
    std::function<bool()> checkCounter;
    std::function<bool()> checkEnd;
    std::function<void(const char*)> record;
    BattleControlServices controlStatus;
    BattleRandom* intervalRandom=nullptr;
    BattleFieldElementPalette fieldElementPalette;
};
// Frozen atb_hold, with the original signed count and config word. Counts above
// five retain a native ownership boundary before reading outside the party.
bool battleSchedulerAtbHeld(const BattleState&,int activePartyCount,int configActive);
// Original Main prefix: hold, indexed once-only actor hooks, formation monitor.
// A successful init hook or yielded script completes this scheduler pass.
// Continuation supports idle counter/status work and the original ready rings;
// active status/counter/menu/action owners retain explicit callee boundaries.
void stepBattleSchedulerMain(BattleSchedulerMainWork&,BattleState&,
    const BattlePersistentState&,const BattleSchedulerMainServices&);
void battleAddCommandQueue(BattleState&,unsigned actor);
void battleAddMenuQueue(BattleState&,unsigned actor);
}
