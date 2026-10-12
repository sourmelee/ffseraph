#pragma once
#include "battle_commands.h"

namespace seraph {
struct BattleMenuServices {
    std::function<void(unsigned)> waitAnimation,clearWaitEffect;
    std::function<void(int)> reserveSE;
    std::function<void()> initializeLists,prepareCommandList;
    std::function<void()> updateRows;
    std::function<std::optional<int>()> commandSelection;
    std::function<void(unsigned)> startTarget;
    std::function<bool()> selectTarget;
    std::function<void(bool)> endMenu;
    std::function<void(int)> firstCommandRow;
    std::function<void(int,int)> reserveSoft;
    std::function<void(const char*)> record;
};
bool battleAbilityUsable(const BattlePersistentState&,ConstBattleImageView,int command);
// Copies the original sentinel-terminated list and updates native menu flags.
// A connected presentation owner updates existing rows through the callback.
void checkBattleMenuCommands(BattleState&,const BattlePersistentState&,unsigned,
    const std::function<void()>& updateRows={});
void startBattleMenu(BattleState&,unsigned,const BattleMenuServices&);
// Original BattleMain queue and BattleMenuExec protocol, including command and
// target results. Automatic/skill/item/equipment paths retain explicit callees.
void stepBattleCommandMenu(BattleState&,BattlePersistentState&,
    const std::vector<PassiveRecord>&,const BattleMenuServices&);
}
