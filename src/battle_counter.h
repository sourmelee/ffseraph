#pragma once
#include "battle_state.h"

namespace seraph {
struct BattleCounterServices {
    std::function<bool(unsigned,unsigned,int,int)> startScript; // bank, actor slot, mode, script id
    std::function<bool()> executeScript;
    std::function<void(unsigned,int,bool)> startAction; // slot, action id, keep status display
    // Original GetSystemMessage, message-on store and text copy. CheckCounter
    // sets the indefinite timer/icon only after this call completes.
    std::function<void(int)> counterMessage;
};
// Original CheckCounter: reset previous counter flags, visit all thirteen slots
// in order, prefer hook 1 to passive Counter, and preserve early-return state.
// No callee is treated as a no-op when its native service is missing.
bool checkBattleCounter(BattleState&,BattlePersistentState&,const BattleCounterServices&);
}
