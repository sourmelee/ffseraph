#pragma once
#include "battle_members.h"
#include "field_runtime.h"

namespace seraph {
// The caller supplies the real persistent owners. Refresh and model allocation
// remain named seams so native numeric fixtures can isolate those services.
struct FieldItemServices {
    BattlePersistentState& game;
    FieldItemInventory& bag;
    const std::array<int,8>& party;
    std::function<void(int)> equipment,job;
    std::function<void(int,bool)> sound;
    std::function<void()> models;
    std::function<void(int,int)> jobModel; // Party position, preview job or -1 for the committed member.
    bool teleportEnabled=false;
    std::function<void(int)> callItemEvent;
};
bool fieldItemSelectable(ConstBattleImageView,bool noUse,bool saveFlag,bool saveEnabled);
std::string fieldItemUnavailable(const BattlePersistentState&,int);
// MenuClass::UseItem for an event-only item (use bit 5): CallItemEvent(+0x1a-1), consumed
// with use bit 4. Returns true when the menu must close (FFOracle field_use.md 3.3).
bool fieldUseEventItem(FieldItemServices&,int item);
void fieldItemListCount(BattleImageView,const FieldItemInventory&);
bool fieldMagicEffect(BattleImageView,FieldItemServices&,int spell,bool fromMenu);
bool fieldItemEffect(BattleImageView,FieldItemServices&,int item,int target);
}
