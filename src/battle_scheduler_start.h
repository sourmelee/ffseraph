#pragma once
#include "battle_state.h"

namespace seraph {
struct BattleSchedulerStartWork {
    // Completed scheduler calls. An unsupported phase2 dispatch is not a pass.
    unsigned passes=0,nextActor=0,stage=0;
    bool mainPending=false;
};
struct BattleSchedulerStartServices {
    // Source GetSystemMessage(id), then StartTopMessage(text,30). The caller
    // owns actual message bytes and the existing native actor/model owners.
    std::function<void(int)> startMessage;
    std::function<void(unsigned)> waitAnimation;
    std::function<void(const char*)> record;
};
// Original CheckActionWait, including pending actors whose presence byte is0
// and an action-stack depth of-1. Only the current sequence may be lowered.
bool checkBattleActionWait(BattleState&);
// BattleScadule's idle prefix and phases0/1. Damage/apply/action execution and
// phases2..7 retain their original call boundary. A resumed phase1 never
// repeats a successful earlier actor pose or the completed idle prefix.
void stepBattleSchedulerStart(BattleSchedulerStartWork&,BattleState&,
    const BattleSchedulerStartServices&);
}
