#include "battle_equipment.h"
#include "battle_actors.h"
#include "battle_commands.h"
#include <algorithm>

namespace seraph {
namespace {
ConstBattleImageView item(const BattlePersistentState& g,int id) {
    if(id<0 || id>=640 || !g.items.count(id))throw Unsupported("Equipment requires an original item owner");
    return g.items.at(id).view();
}
unsigned owner(const BattleState& b) {
    const auto slot=battleActorSlot(b.view().u64(0x6e20));
    if(!slot || *slot<0 || *slot>=5 || b.actor(unsigned(*slot)).i32(0x14)!=0)
        throw Unsupported("Battle equipment requires its live party actor");
    return unsigned(*slot);
}
bool both(const BattlePersistentState& g,ConstBattleImageView m,int id) {
    const auto f=item(g,id).u16(0x26);return (f&1U) || ((m.u8(0x12c)&2U) && (f&2U));
}
bool weapon(unsigned type) {return type>=1 && type<=15;}
int quantity(const FieldItemInventory& bag,int id) {
    if(id<0 || id>=640 || bag.activeBag>=3)throw Unsupported("Equipment inventory owner outside original bounds");
    return bag.counts.at(bag.activeBag).at(unsigned(id));
}
}
bool equipmentTakesBothHands(const BattlePersistentState& g,ConstBattleImageView m,int part) {
    if(part<0 || part>=2)return false;const int id=m.i16(0x4e +2*part);return id!=0 && both(g,m,id);
}
bool equipmentPartSelectable(const BattlePersistentState& g,ConstBattleImageView m,int part) {
    if(part<0 || part>=5)return false;
    if(m.u32(0x58)&(1U<<part))return false;
    return part>=2 || !equipmentTakesBothHands(g,m,int(part==0));
}
bool equipmentAllowed(const BattlePersistentState& g,ConstBattleImageView m,unsigned jobClass,int id,int part,bool battle) {
    if(id<1 || id>=640 || part<0 || part>=5)return false;
    if(!equipmentPartSelectable(g,m,part))return false;
    const auto it=item(g,id);const auto jobs=it.u32(0x5c);
    const bool jobAllowed=((jobs>>(jobClass&31U))>>1)&1U;
    if(jobs && !jobAllowed)return false;
    const unsigned type=it.u8(0x10);
    if(type>=1 && type<=14) {
        if(part>=2)return false;const int other=m.i16(0x4e +2*int(part==0));
        const bool dual=m.u8(0x12c)&4U;
        if(it.u16(0x26)&1U) {
            if(battle && other)return false;
            if(!battle && other && !dual && item(g,other).u8(0x10)!=16)return false;
        }
        if(other && weapon(item(g,other).u8(0x10)) && (!dual || (battle && !(it.u16(0x26)&4U))))return false;
    } else if(type==16) {
        if(part>=2)return false;const int other=m.i16(0x4e +2*int(part==0));
        if(other && item(g,other).u8(0x10)==16)return false;
    } else if(type>=17 && type<=19) {if(part!=2)return false;}
    else if(type>=20 && type<=22) {if(part!=3)return false;}
    else if(type==23) {if(part!=4)return false;}
    else return false;
    return jobs?jobAllowed:((m.u32(0x128)>>((type-1)&31U))&1U)!=0;
}
int addEquipmentInventoryItem(FieldItemInventory& bag,const BattlePersistentState& g,int id,int amount) {
    if(item(g,id).u8(0x10)==25)return amount;
    const int old=quantity(bag,id);const auto sum=fieldCalculate(old,1,amount);
    const int now=std::clamp(sum,0,99);bag.counts.at(bag.activeBag).at(unsigned(id))=now;
    auto& slots=bag.slots.at(bag.activeBag);
    if(!now){const auto at=std::find(slots.begin(),slots.end(),id);if(at!=slots.end())*at=0;}
    else if(!old){const auto at=std::find(slots.begin(),slots.end(),0);if(at!=slots.end())*at=id;}
    return fieldCalculate(sum,2,now);
}
EquipmentResult equipMemberItem(FieldItemInventory& bag,BattlePersistentState& g,MemberStatusImage& member,unsigned jobClass,int id,int part) {
    auto m=member.view();if(!equipmentAllowed(g,m,jobClass,id,part,false) || !quantity(bag,id))return {};
    if(part<2 && both(g,m,id)) {
        const unsigned other=0x4e +2*unsigned(part==0);const int old=m.i16(other);
        if(old){if(addEquipmentInventoryItem(bag,g,old,1))return {false,true};m.put16(other,0);}
    }
    addEquipmentInventoryItem(bag,g,id,-1);const int old=m.i16(0x4e +2*part);
    if(old && addEquipmentInventoryItem(bag,g,old,1)) {addEquipmentInventoryItem(bag,g,id,1);return {false,true};}
    m.put16(0x4e +2*part,id);return {true,false};
}
void checkBattleEquipmentMenu(BattleState& b,const BattlePersistentState& g,const FieldItemInventory& bag,unsigned jobClass) {
    auto v=b.view();const int mode=v.i32(0x6e18),count=v.i32(0x6fc8);
    if(mode<4 || mode>5 || count<0 || count>640)throw Unsupported("Battle equipment list outside its original owner");
    const auto m=g.members.at(b.actor(owner(b)).i32(0x10)).view();
    for(int i=0;i<count;++i){const int id=v.i32(0x6fcc+4*i);
        v.put8(0x79cc+i,id==0 || (id>0 && quantity(bag,id)>0 && equipmentAllowed(g,m,jobClass,id,mode-4,true)));}
}
void startBattleEquipmentMenu(BattleState& b,const BattlePersistentState& g,const FieldItemInventory& bag,unsigned jobClass,int hand) {
    if(hand<0 || hand>1)throw Unsupported("Battle equipment hand outside original pair");
    auto v=b.view();const auto m=g.members.at(b.actor(owner(b)).i32(0x10)).view();
    if(!equipmentPartSelectable(g,m,hand)) {
        if(equipmentPartSelectable(g,m,0))hand=0;else if(equipmentPartSelectable(g,m,1))hand=1;
    }
    v.put32(0x6e18,4+hand);
    for(unsigned off=0x6fc8;off<0x79cc;++off)v.put8(off,255);
    for(unsigned off=0x79cc;off<0x7c4c;++off)v.put8(off,0);
    unsigned n=0;
    for(const int id:bag.slots.at(bag.activeBag))if(id>0 && quantity(bag,id)>0 && equipmentAllowed(g,m,jobClass,id,hand,true)) {
        if(n>=640)throw Unsupported("Battle equipment candidate list exceeds its owner");v.put32(0x6fcc+4*n++,id);
    }
    const int old=m.i16(0x4e +2*hand);
    if(old>0 && quantity(bag,old)<99){const unsigned at=n+(~n&1U);if(at>=640)throw Unsupported("Battle equipment Remove row exceeds its owner");v.put32(0x6fcc+4*at,0);n=at+1;}
    n=std::max(n,2U);n+=n&1U;v.put32(0x6fc8,n);
    checkBattleEquipmentMenu(b,g,bag,jobClass);
}
EquipmentResult changeBattleEquipment(BattleState& b,BattlePersistentState& g,FieldItemInventory& bag,const BattleMemberTables& tables,int id) {
    const unsigned slot=owner(b);auto a=b.actor(slot);const int mode=b.view().i32(0x6e18),part=mode-4;
    if(part<0 || part>1)throw Unsupported("Battle equipment commit requires the selected hand");
    auto& member=g.members.at(a.i32(0x10));auto m=member.view();if(m.u32(0x58)&(1U<<part))return {};
    const auto jobClass=tables.jobs.at(m.u8(0x34)).equipClass;EquipmentResult result;
    if(id==0){const int old=m.i16(0x4e +2*part);result.bagFull=addEquipmentInventoryItem(bag,g,old,1)!=0;
        if(!result.bagFull){m.put16(0x4e +2*part,0);result.changed=true;}}
    else if(id>0 && quantity(bag,id)>0 && equipmentAllowed(g,m,jobClass,id,part,true))result=equipMemberItem(bag,g,member,jobClass,id,part);
    if(result.changed) {
        refreshBattleMemberEquipment(g,member,tables);setBattleMemberStatus(a,member,a.i32(0x10));
        setBattleEquipmentParam(a,&member,g,{m.i16(0x4e),m.i16(0x50)});setBattlePlayerAbility(g,tables.initial.passives,a);
    }
    return result;
}
}
