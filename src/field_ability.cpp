#include "field_ability.h"
#include "battle_commands.h"
#include "field_equipment_auto.h"
#include "field_formation.h"
#include "field_menu.h"
#include <algorithm>

namespace seraph {
namespace {
constexpr unsigned okKey=0x100020,backKey=0x400000,sortKey=0x200000;
constexpr unsigned upKey=0x20004,downKey=0x80100,prevKey=0x82,nextKey=0x208;

int innateCount(ConstBattleImageView member) {
    const int count=member.i16(0x2f4);
    if(count<0 || count>6)throw Unsupported("Ability innate list exceeds its original six entries");
    return count;
}
bool equips(int id,const std::vector<PassiveRecord>& defs) {
    return id>0 && (defs.at(id).body[16]&7);
}
void sound(FieldItemServices& s,int id) {
    if(s.sound)s.sound(id,false);
}
}

AbilitySlots readAbilitySlots(ConstBattleImageView member) {
    AbilitySlots slots;
    slots.capacity=member.u16(0x302);
    if(slots.capacity>slots.cells.size())throw Unsupported("Ability capacity exceeds recovered six cells");
    for(unsigned cell=0;cell<slots.cells.size();++cell)slots.cells[cell]=member.i16(0x304+2*cell);
    return slots;
}

void sortFieldAbilities(BattlePersistentState& game,const BattleMemberTables& tables,int mode) {
    const auto& defs=tables.initial.passives;
    const auto key=[&](int id) {
        const auto& ability=defs.at(id).body;
        std::uint32_t bits=unsigned(id)+1;
        if(mode>1)bits|=(unsigned(ability[0])+1)<<28;
        if(mode!=0)bits|=((unsigned(ability[22])+1)<<16)|((ability[23]&1?1U:2U)<<24);
        if(std::uint32_t(mode)-1U>1U) {
            unsigned order=1;
            bool found=false;
            for(unsigned job=0;job<std::min<std::size_t>(20,tables.jobs.size())&&!found;++job) {
                const auto& learn=tables.jobs[job].learn;
                const auto teaches=std::find_if(learn.begin(),learn.end(),[&](const BattleJobLearn& entry){
                    if(entry.kind!=1)return false;
                    const auto family=defs.at(entry.id).body[4];
                    return family?family==ability[4]:entry.id==id;
                });
                if(teaches!=learn.end()){order+=job*21+unsigned(teaches-learn.begin());found=true;}
            }
            bits|=order<<16;
        }
        return bits<=INT32_MAX?std::int64_t(bits):std::int64_t(bits)-0x100000000LL;
    };
    // The learned list has one entry per ID. ID+1 makes these keys unique.
    std::vector<std::pair<std::int64_t,int>> ordered;
    for(int i=0;i<game.selectAbilityCount;++i) {
        const int id=game.selectAbilities.at(i);
        ordered.emplace_back(key(id),id);
    }
    std::sort(ordered.begin(),ordered.end());
    for(std::size_t i=0;i<ordered.size();++i)game.selectAbilities[i]=ordered[i].second;
}

bool FieldAbilityList::covered(int id)const {
    return id>0 && id<=128 && (equipped[(id-1)/32]&(1U<<((id-1)%32)));
}
void markFieldAbilities(FieldAbilityList& list,const BattlePersistentState& game,ConstBattleImageView member,
    const std::vector<PassiveRecord>& defs) {
    const auto slots=readAbilitySlots(member);
    const int innate=innateCount(member);
    list.equipped.fill(0);
    for(int i=0;i<game.selectAbilityCount;++i) {
        const int id=game.selectAbilities.at(i);
        if(id<1 || id>128)throw Unsupported("Ability selection outside the learned list");
        const auto& ability=defs.at(id).body;
        const auto covers=[&](int other) {
            if(other<=0)return false;
            const auto& active=defs.at(other).body;
            return other==id || (ability[4] && ability[4]==active[4] && ability[5]<active[5]);
        };
        bool set=std::any_of(slots.cells.begin(),slots.cells.begin()+slots.capacity,covers);
        for(int row=0;row<innate&&!set;++row)set=covers(member.i16(0x2f6+2*row));
        if(set)list.equipped[(id-1)/32]|=1U<<((id-1)%32);
    }
}

bool canChangeFieldAbilities(ConstBattleImageView member) {
    return (member.u8(0xbc)&1) || member.i16(0x302)>0;
}
void openFieldAbility(BattleImageView menu,FieldAbilityList& list,FieldItemServices& s,const BattleMemberTables& tables) {
    const auto& member=s.game.members.at(s.party.at(menu.i32(0x38)));
    const auto m=member.view();
    createMemberSelectAbilityList(s.game,tables.initial.passives,member,false);
    sortFieldAbilities(s.game,tables,std::max(0,menu.i32(0x2d0)));
    markFieldAbilities(list,s.game,m,tables.initial.passives);
    const auto slots=readAbilitySlots(m);
    menu.put32(0x28,slots.capacity?innateCount(m):0);
    menu.put32(0x2c,0);
    menu.put32(0xbe4,0);
    menu.put32(0xbe8,s.game.selectAbilityCount+1);
    menu.put32(0x3d0,m.u32(0x12c)&7);
    for(unsigned cell=0;cell<slots.capacity;++cell)menu.put32(0x3d4+4*cell,slots.cells[cell]);
    menu.put32(0x40,0);
}

void stepFieldAbility(BattleImageView menu,FieldAbilityList& list,FieldItemServices& s,const BattleMemberTables& tables,
    unsigned trigger,unsigned repeat,std::string& notice,bool afterJob) {
    const int phase=menu.i32(0x40);
    if(phase==0x14 || phase==0x15) {
        if(!(trigger&0x7f03fe))return;
        menu.put32(0x40,phase-0x14);
        stepFieldAbility(menu,list,s,tables,trigger,repeat,notice,afterJob);
        return;
    }
    const int position=menu.i32(0x38),id=s.party.at(position);
    auto m=s.game.members.at(id).view();
    const auto& defs=tables.initial.passives;
    const int innate=innateCount(m),row=menu.i32(0x28);
    auto slots=readAbilitySlots(m);
    const int delta=repeat&upKey?-1:repeat&downKey?1:0;
    const auto buzz=[&](const char* reason){notice=reason;sound(s,3);};
    if(trigger&sortKey) {
        const int mode=(menu.i32(0x2d0)+1)%3;
        sortFieldAbilities(s.game,tables,mode);
        markFieldAbilities(list,s.game,m,defs);
        menu.put32(0x2d0,mode);
        menu.put32(0x2c,0);
        menu.put32(0xbe4,0);
        menu.put32(0x40,0x14+phase);
        notice.clear();
        sound(s,1);
        return;
    }
    if(phase==0) {
        if(trigger&okKey) {
            sound(s,1);
            if(row<innate || row>=innate+int(slots.capacity))buzz("Choose an editable ability cell.");
            else{menu.put32(0x40,1);notice.clear();}
            return;
        }
        const bool back=trigger&backKey;
        if(afterJob&&back){
            if(removeAllFieldEquipment(s,position)){
                menu.put32(0x14,5);
                menu.put32(0x44,3);
                notice.clear();
                sound(s,1);
            }else buzz("There is no room for the returned equipment.");
            return;
        }
        const int direction=afterJob?0:repeat&prevKey?-1:repeat&nextKey?1:0;
        int next=position;
        if(!back && direction) {
            if(s.reserveNavigation)next=fieldMenuNextMember(s.party,position+direction,direction);
            else do{next=(next+direction+int(fieldFormationPartySize))%int(fieldFormationPartySize);}while(s.party.at(next)==-1);
        }
        if(back || next!=position) {
            sound(s,1);
            if(!back)menu.put32(0x3c,next);
            if(menu.u32(0x3d0)!=(m.u32(0x12c)&7)) {
                if(!removeAllFieldEquipment(s,position)){
                    buzz("There is no room for the returned equipment.");
                    return;
                }
                // SetEquipStrongForAbility transitions after Remove All succeeds,
                // even when Optimize has to leave a locked item in place.
                optimizeFieldEquipment(s,tables,id);
                s.equipment(id);
                s.job(id);
                s.equipment(id);
                menu.put32(0x14,5);
                notice="Equipment updated for the new abilities.";
            }else if(back) {
                s.job(id);
                menu.put32(0x14,0);
                notice.clear();
            }else {
                menu.put32(0x38,next);
                openFieldAbility(menu,list,s,tables);
                notice.clear();
            }
            return;
        }
        if(delta && row>=0) {
            const int total=innate+int(slots.capacity);
            int nextRow=row+delta;
            while(nextRow>=innate && nextRow<total && slots.cells[nextRow-innate]<0)nextRow+=delta;
            if(nextRow>=0 && nextRow<total){menu.put32(0x28,nextRow);notice.clear();sound(s,1);}
        }
        return;
    }
    if(phase!=1)throw Unsupported("Ability screen requires its original rows or list state");
    if(trigger&backKey) {
        menu.put32(0x40,0);
        notice.clear();
        sound(s,1);
        return;
    }
    const int cursor=menu.i32(0x2c);
    if(!(trigger&okKey)) {
        const int next=std::clamp(cursor+delta,0,s.game.selectAbilityCount);
        if(next!=cursor) {
            menu.put32(0x2c,next);
            // Eleven rows of 24 pixels in the desktop list.
            menu.put32(0xbe4,std::clamp(menu.i32(0xbe4),24*std::max(0,next-10),24*next));
            notice.clear();
            sound(s,1);
        }
        return;
    }
    sound(s,1);
    const int cell=row-innate;
    const int old=slots.cells.at(cell),incoming=cursor?s.game.selectAbilities.at(cursor-1):0;
    if(!incoming && old<1){buzz("This cell is empty.");return;}
    if(list.covered(incoming)){buzz("This ability or a stronger rank is already active.");return;}
    const auto bagFull=[&]{return !canRemoveAllFieldEquipment(s.game,s.bag,id);};
    if((equips(incoming,defs)||equips(old,defs)) && bagFull()) {
        buzz("There is no room for the returned equipment.");
        return;
    }
    if(!incoming)releaseAbilitySlot(slots,cell);
    else {
        int start=cell;
        if(!abilitySlotFits(slots,cell,incoming,defs)) {
            start=findUpperAbilitySlot(slots,cell,incoming,defs);
            if(start<0){buzz("This ability does not fit.");return;}
        }else {
            const int width=defs.at(incoming).body[0];
            const auto first=slots.cells.begin()+cell;
            if(std::any_of(first,first+width,[&](int ability){return equips(ability,defs);}) && bagFull()) {
                buzz("There is no room for the returned equipment.");
                return;
            }
        }
        if(!setAbilitySlot(slots,start,incoming,defs))throw Unsupported("Ability placement lost its verified fit");
        menu.put32(0x28,innate+start);
    }
    for(unsigned index=0;index<slots.capacity;++index)m.put16(0x304+2*index,slots.cells[index]);
    s.equipment(id);
    markFieldAbilities(list,s.game,m,defs);
    menu.put32(0x40,0);
    notice.clear();
}
}
