// Retail ids and capability outcomes only; never exports item names or bodies.
#include "battle_item_result.h"
#include "battle_equipment.h"
#include "battle_tables.h"
#include <algorithm>
#include <fstream>
#include <iostream>
using namespace seraph;
int main(int argc,char** argv){try{
 if(argc!=3)throw std::runtime_error("Expected assets/output");BattlePersistentState g;loadBattleTables(g,Bytes::load(std::filesystem::path(argv[1])/"boot_data.dat"));
 std::ofstream out(argv[2]);if(!out)throw std::runtime_error("Cannot write census");unsigned records=0,contexts=0,monsters=0;
 out<<"{\n  \"scope\":\"All positive retail item ids at the generic BattleResult entry; reward-window contexts, not full-fight completion\",\n  \"records\":[";bool first=true;
 for(const auto& [id,item]:g.items){if(id<=0)continue;unsigned tested=0;
  for(unsigned side=0;side<2;++side)for(int old:{0,98,99})for(int quantity:{1,99})for(unsigned slot=0;slot<10;++slot){
   BattleState b;auto v=b.view();v.put32(0x7e30+4*slot,id);v.put32(0x7e58+4*slot,quantity);
   FieldItemInventory bag;bag.activeBag=side;bag.counts[side][id]=old;if(old)bag.slots[side][7]=id;const auto before=bag;
   stepBattleItemResult(b,[&](int it,int n){addEquipmentInventoryItem(bag,g,it,n);});
   auto expected=before;if(item.view().u8(0x10)!=25){expected.counts[side][id]=std::min(99,old+quantity);if(!old)expected.slots[side][0]=id;}
   if(bag.counts!=expected.counts||bag.slots!=expected.slots||v.i32(0x6df4)!=2)throw std::runtime_error("Retail result outcome mismatch: "+std::to_string(id));
   stepBattleItemResult(b,[&](int,int){throw std::runtime_error("Duplicate retail grant");});++tested;++contexts;
  }
  if(!first)out<<',';first=false;out<<"{\"id\":"<<id<<",\"status\":\"pass\",\"contexts\":"<<tested<<'}';++records;
 }
 out<<"],\n  \"monsters_with_positive_drop_candidates\":[";first=true;
 for(const auto& [id,monster]:g.monsters){const auto m=monster.view();if(!m.u8(0x3c))continue;const bool common=m.i16(0x40)>0,rare=m.u8(0x3e)>0&&m.i16(0x42)>0;if(!common&&!rare)continue;
  for(int item:{common?m.i16(0x40):0,rare?m.i16(0x42):0})if(item>0&&!g.items.count(item))throw std::runtime_error("Retail drop lacks item resource");
  if(!first)out<<',';first=false;out<<id;++monsters;
 }
 out<<"],\n  \"metrics\":{\"passing_item_records\":"<<records<<",\"failing_item_records\":0,\"reward_window_contexts\":"<<contexts<<",\"monsters_with_positive_drop_candidates\":"<<monsters<<"},\n  \"classification\":\"IMPLEMENTATION GAP resolved: generic item-result owner\",\n  \"genuine_re_blockers\":[]\n}\n";
 if(!out)throw std::runtime_error("Census write failed");std::cout<<records<<" retail item records / "<<contexts<<" result-window contexts pass; "<<monsters<<" monster definitions can reach positive drops\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
