#include "field_equipment_auto.h"
#include <algorithm>

namespace seraph {
namespace {
ConstBattleImageView checkedMember(const BattlePersistentState& g,int id){
    if(id<0||id>=24||!g.members.count(id))throw Unsupported("Automatic equipment requires an original member owner");return g.members.at(id).view();
}
void checkSlots(const BattlePersistentState& g,ConstBattleImageView m){
    for(unsigned part=0;part<5;++part){const int id=m.i16(0x4e +2*part);if(id<0||id>=640||(id&&!g.items.count(id)))throw Unsupported("Automatic equipment requires original nonnegative slot owners");}
}
int quantity(const FieldItemInventory& bag,int id){
    if(bag.activeBag>=3||id<0||id>=640)throw Unsupported("Automatic equipment inventory is outside its original owner");return bag.counts.at(bag.activeBag).at(id);
}
}
bool canRemoveAllFieldEquipment(const BattlePersistentState& g,const FieldItemInventory& bag,int id){
    const auto m=checkedMember(g,id);checkSlots(g,m);const int right=m.i16(0x4e),left=m.i16(0x50);
    if(right>0&&(quantity(bag,right)>98||(right==left&&quantity(bag,right)>97)))return false;
    for(unsigned part=1;part<5;++part){const int item=m.i16(0x4e +2*part);if(item>0&&quantity(bag,item)>98)return false;}return true;
}
bool removeAllFieldEquipment(FieldItemServices& s,int position){
    if(position<0||position>=8||s.party[position]<0||!s.equipment)throw Unsupported("Remove All requires occupied party and equipment refresh owners");
    checkedMember(s.game,s.party[position]);auto m=s.game.members.at(s.party[position]).view();checkSlots(s.game,m);const int alias=m.i8(0x30);checkedMember(s.game,alias);
    if(!canRemoveAllFieldEquipment(s.game,s.bag,alias)){if(s.sound)s.sound(3,false);return false;}
    for(unsigned part=0;part<5;++part){const int item=m.i16(0x4e +2*part);if(!(m.u32(0x58)&(1U<<part))&&item>0){m.put16(0x4e +2*part,0);addEquipmentInventoryItem(s.bag,s.game,item,1);}}
    s.equipment(m.i8(0x30));return true;
}
bool optimizeFieldEquipment(FieldItemServices& s,const BattleMemberTables& tables,int id){
    checkedMember(s.game,id);auto m=s.game.members.at(id).view();checkSlots(s.game,m);checkedMember(s.game,m.i8(0x30));if(!s.equipment)throw Unsupported("Optimize requires its original equipment refresh owner");
    const int hp=m.i32(0x118),mp=m.i32(0x11c);
    // Unlike Remove All, this preflight has no identical-hands allowance and
    // still rejects a full stack belonging to a locked slot.
    for(unsigned part=0;part<5;++part){const int item=m.i16(0x4e +2*part);if(item&&quantity(s.bag,item)>98)return false;}
    const auto locked=[&](int part){return (m.u32(0x58)>>part)&1U;};
    const auto strip=[&](int end){for(int part=0;part<end;++part){const int item=m.i16(0x4e +2*part);if(!locked(part)&&item){m.put16(0x4e +2*part,0);addEquipmentInventoryItem(s.bag,s.game,item,1);}}};
    const auto equip=[&](int item,int part){const int alias=m.i8(0x30);auto& target=s.game.members.at(alias);const auto job=target.view().u8(0x34);equipMemberItem(s.bag,s.game,target,tables.jobs.at(job).equipClass,item,part);};
    const auto best=[&](int part,bool singles){const int alias=m.i8(0x30);const auto target=checkedMember(s.game,alias);FieldEquipmentList list;fieldEquipmentList(list,s.game,target,tables.jobs.at(target.u8(0x34)).equipClass,s.bag,part,false,part<2?0:1);
        for(int item:list.ids){if(!singles||(!(s.game.items.at(item).view().u16(0x26)&1)&&item)){equip(item,part);break;}}
    };
    const auto hands=[&](bool singles){const bool dominant=m.u8(0x33)==1;for(int pass=0;pass<2;++pass){const int hand=pass?int(!dominant):int(dominant);if(!locked(pass)&&!m.i16(0x4e +2*hand))best(hand,singles);}};
    const auto handSum=[&]{std::array<int,2> out{};for(unsigned part=0;part<2;++part)if(const int item=m.i16(0x4e +2*part)){++out[0];out[1]+=s.game.items.at(item).view().i16(0x38);}return out;};
    strip(5);s.equipment(id);hands(false);
    if(m.u8(0x12c)&4){const auto single=handSum();if(single[0]==1){const int right=m.i16(0x4e),left=m.i16(0x50);strip(2);hands(true);const auto pair=handSum();if(pair[0]==1||single[1]>pair[1]*3/4){strip(2);if(!locked(0)&&right)equip(right,0);if(!locked(1)&&left)equip(left,1);}}}
    for(int part=2;part<5;++part)if(!locked(part)&&!m.i16(0x4e +2*part))best(part,false);
    s.equipment(id);m.put32(0x118,std::min(hp,m.i32(0x1f0)));m.put32(0x11c,std::min(mp,m.i32(0x1f4)));return true;
}
}
