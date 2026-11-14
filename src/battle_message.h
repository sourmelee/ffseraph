#pragma once
#include "battle_state.h"
#include <string_view>

namespace seraph {
// StartTopMessage scales only positive operands. Multiplication wraps at32 bits;
// signed division is toward zero, then the result is clamped to at least1.
std::int32_t battleTopMessageDuration(const BattleState&,std::int32_t duration);
// The real BC owner: active7c6c, 256-byte C string7c6d, timer7d70, icon7d74.
// Only the copied bytes plus NUL change; unused text bytes/padding survive.
void startBattleTopMessage(BattleState&,std::string_view,std::int32_t duration);
std::optional<std::string> battleTopMessageText(const BattleState&);
// BattleMain's inline timer path is active-gated. Wait flag100 is read/cleared
// by the preceding IsBtlWait call, not consumed by this presentation update.
void execBattleTopMessageTimer(BattleState&,bool touchUp=false,
    const std::function<void(int)>& reserveSE={});
void startBattleBottomMessage(BattleState&,std::vector<std::string>& lines,std::string_view);
void endBattleBottomMessage(BattleState&,std::vector<std::string>& lines);
void execBattleBottomMessage(BattleState&,bool advance);
std::optional<int> battleBottomMessageArrow(const BattleState&);
}
