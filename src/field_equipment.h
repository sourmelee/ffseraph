#pragma once
#include "battle_equipment.h"
#include "field_items.h"

namespace seraph {
struct FieldEquipmentList {std::vector<int> ids;std::vector<std::int64_t> keys;int cursor=0;};
unsigned fieldEquipmentSortFlags(int part,int mode);
void fieldEquipmentList(FieldEquipmentList&,const BattlePersistentState&,ConstBattleImageView,unsigned jobClass,const FieldItemInventory&,int part,bool remove,unsigned flags);
std::array<std::int32_t,13> fieldEquipmentStats(ConstBattleImageView);
void setFieldEquipmentStats(BattleImageView,ConstBattleImageView);
void previewFieldEquipment(BattleImageView,BattlePersistentState&,int member,int part,int item,const std::function<void(int)>& refresh);
EquipmentResult removeFieldEquipment(FieldItemInventory&,BattlePersistentState&,MemberStatusImage&,int part);
void stepFieldEquipment(BattleImageView,FieldEquipmentList&,FieldItemServices&,const BattleMemberTables&,unsigned trigger,unsigned repeat,std::string& notice);
}
