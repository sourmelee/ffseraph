#pragma once
#include "battle_members.h"
#include "field_runtime.h"

namespace seraph {
bool equipmentPartSelectable(const BattlePersistentState&,ConstBattleImageView member,int part);
bool equipmentTakesBothHands(const BattlePersistentState&,ConstBattleImageView member,int part);
bool equipmentAllowed(const BattlePersistentState&,ConstBattleImageView member,unsigned jobClass,int item,int part,bool battle);
// Original Equip uses the field predicate, after the battle caller has checked
// the stricter battle predicate. A failed second return can leave the other
// hand empty; preserve that native ordering rather than inventing a rollback.
struct EquipmentResult {bool changed=false,bagFull=false;};
int addEquipmentInventoryItem(FieldItemInventory&,const BattlePersistentState&,int item,int amount);
EquipmentResult equipMemberItem(FieldItemInventory&,BattlePersistentState&,MemberStatusImage&,unsigned jobClass,int item,int part);
void checkBattleEquipmentMenu(BattleState&,const BattlePersistentState&,const FieldItemInventory&,unsigned jobClass);
void startBattleEquipmentMenu(BattleState&,const BattlePersistentState&,const FieldItemInventory&,unsigned jobClass,int hand);
EquipmentResult changeBattleEquipment(BattleState&,BattlePersistentState&,FieldItemInventory&,const BattleMemberTables&,int item);
}
