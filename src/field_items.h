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
    bool reserveNavigation=false;
};
bool fieldItemSelectable(ConstBattleImageView,bool noUse,bool saveFlag,bool saveEnabled);
std::string fieldItemUnavailable(const BattlePersistentState&,int);
// MenuClass::UseItem for an event-only item (use bit 5): CallItemEvent(+0x1a-1), consumed
// with use bit 4. Returns true when the menu must close (FFOracle field_use.md 3.3).
bool fieldUseEventItem(FieldItemServices&,int item);
void fieldItemListCount(BattleImageView,const FieldItemInventory&);
// GameClass::SortItem over the bag in use (FFOracle field_use.md 6, ARM): stocked items of
// type < 0x19 ordered by group (consumables / weapons / armour, rotated by sortMode), weapon
// class, type, CalcSortValue and id; other stocked types lose their count.
// g_NormalItemSortOrderTable (.so 0x45e984): CalcSortValue's order of use categories 0..17.
// The parameter is a seam for FFOracle's synthetic ARM vectors, which supply their own table.
const std::array<int,18>& fieldNormalItemSortOrder();
void fieldSortItems(FieldItemInventory&,const BattlePersistentState&,const std::array<int,18>& order=fieldNormalItemSortOrder());
// GameClass::MargePartyData (op 0x6f; FFOracle party_data_ops.py, ARM): bag 0's gil = min(sum of
// the three wallets (32-bit), 99 999 999), the others 0; MargeItem adds bags 1 and 2 into bag 0
// (0..99; type 0x19 is dropped) and sorts all three; bag 0's learned magic / ability tables take
// bags 1 and 2's bits, which are cleared; the bag in use becomes 0.
void fieldMargePartyData(FieldItemInventory&,FieldMoney&,BattlePersistentState&,const std::array<int,18>& order=fieldNormalItemSortOrder());
// The Item screen's Sort: cursor, target and scroll reset, SortItem, the row count, and the
// shown order (+0x2cc) = sortMode, which then cycles.
void fieldSortItemScreen(BattleImageView,FieldItemInventory&,const BattlePersistentState&);
bool fieldMagicEffect(BattleImageView,FieldItemServices&,int spell,bool fromMenu);
bool fieldItemEffect(BattleImageView,FieldItemServices&,int item,int target);
}
