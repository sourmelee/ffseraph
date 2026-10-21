#pragma once
#include "battle_state.h"

namespace seraph {
struct BattleSchedulerStartWork {
    // Completed scheduler calls. A retained callee is not a completed pass.
    unsigned passes=0,nextActor=0,stage=0;
    bool mainPending=false;
};
struct BattleSchedulerStartServices {
    // Source GetSystemMessage(id), then StartTopMessage(text,30). The caller
    // owns actual message bytes and the existing native actor/model owners.
    std::function<void(int)> startMessage;
    std::function<void(unsigned)> waitAnimation;
    std::function<void()> main;
    std::function<bool()> executeScript;
    // ChrActionExec returns true when an eligible action was dispatched. The
    // original scheduler then returns before running a script in that call.
    std::function<bool()> executeAction;
    std::function<bool()> damageAction;
    std::function<bool()> reflectionDamage;
    std::function<bool()> checkEnd;
    std::function<void()> victory;
    std::function<void(const char*)> record;
};
// Original CheckActionWait, including pending actors whose presence byte is0
// and an action-stack depth of-1. Only the current sequence may be lowered.
bool checkBattleActionWait(BattleState&);
// ChrActionExec's original pending_count<1 return. Active actions retain their
// executor boundary; the native script driver must never acknowledge them.
void checkBattleCharacterActionIdle(const BattleState&);
// BattleScadule's idle prefix, phases0/1 and native phase2/script services.
// Phase3 has the original victory entry, phase6 the native ending; phases4/5/7
// retain their original call boundary. A resumed phase1 never
// repeats a successful earlier actor pose or the completed idle prefix.
void stepBattleSchedulerStart(BattleSchedulerStartWork&,BattleState&,
    const BattleSchedulerStartServices&);
}
