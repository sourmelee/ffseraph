#pragma once
#include "battle_commands.h"

namespace seraph {
struct BattleMenuServices {
    std::function<void(unsigned)> waitAnimation,clearWaitEffect;
    std::function<void(int)> reserveSE;
    std::function<void()> initializeLists,prepareCommandList;
    std::function<void(int,int)> reserveSoft;
    std::function<void(const char*)> record;
};
bool battleAbilityUsable(const BattlePersistentState&,ConstBattleImageView,int command);
// Copies the original sentinel-terminated list and updates native menu flags.
// A connected presentation owner updates existing rows through the callback.
void checkBattleMenuCommands(BattleState&,const BattlePersistentState&,unsigned,
    const std::function<void()>& updateRows={});
void startBattleMenu(BattleState&,unsigned,const BattleMenuServices&);
// Original BattleMain queue branch and BattleMenuExec startup protocol. Active
// selection, automatic commands and cancellation retain their actual callees.
void stepBattleCommandMenu(BattleState&,BattlePersistentState&,
    const std::vector<PassiveRecord>&,const BattleMenuServices&);
}
