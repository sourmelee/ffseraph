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
    std::function<void(bool,bool)> startSkill;
    std::function<std::vector<int>()> makeItemList;
    std::function<int(int)> itemCount;
    std::function<void(bool)> prepareItemList;
    std::function<void()> updateItemRows;
    std::function<void(int)> firstItemRow;
    std::function<std::optional<int>()> itemSelection;
    std::function<bool()> itemCancel;
    std::function<void(int)> startEquipment;
    std::function<void()> stepEquipment;
    std::function<void()> checkSpells;
    std::function<void(const char*)> record;
    // Desktop stand-in for the original switch key KeyTrigger(0x82).
    std::function<bool()> actorSwitch;
    std::function<std::vector<int>(int,unsigned)> autoTargets;
    std::function<void(unsigned,int)> commitAutoCommand;
};
bool battleAbilityUsable(const BattlePersistentState&,ConstBattleImageView,int command);
// Copies the original sentinel-terminated list and updates native menu flags.
// A connected presentation owner updates existing rows through the callback.
void checkBattleMenuCommands(BattleState&,const BattlePersistentState&,unsigned,
    const std::function<void()>& updateRows={});
void startBattleMenu(BattleState&,unsigned,const BattleMenuServices&);
// BattleMenuExec's switch key (0x82) / BattleMenuMain's move buttons: the menu actor goes
// to the back of the menu queue and the head actor's menu opens if it can act.
// False (nothing changed) without member switching, in state 0 or with an empty queue.
bool switchBattleMenuActor(BattleState&,const BattleMenuServices&);
bool battleItemSelectable(const BattlePersistentState&,int command,int item,bool strict=false);
std::vector<int> battleItemCommandList(const BattlePersistentState&,int command,
    const std::array<std::int32_t,640>& slots,const std::function<int(int)>& count);
void checkBattleItemMenu(BattleState&,const BattleMenuServices&);
void startBattleItemMenu(BattleState&,const BattlePersistentState&,const BattleMenuServices&,bool build,bool keep);
bool selectBattleItem(BattleState&,const BattlePersistentState&,const BattleMenuServices&,int item,bool keep=false);
// SetAutoModeCommand's selection and commit after closing the current menu and rebuilding abilities.
void setBattleAutoModeCommand(BattleState&,BattlePersistentState&,unsigned,const BattleMenuServices&);
// Original BattleMain queue and BattleMenuExec protocol, including command and
// target results. Automatic/skill/item/equipment paths retain explicit callees.
void stepBattleCommandMenu(BattleState&,BattlePersistentState&,
    const std::vector<PassiveRecord>&,const BattleMenuServices&);
}
