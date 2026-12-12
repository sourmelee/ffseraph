#include "field_job.h"
#include "field_ability.h"
#include "field_equipment_auto.h"
#include "field_formation.h"
#include "field_menu.h"
#include <algorithm>

namespace seraph {
namespace {
constexpr unsigned okKey=0x100020,backKey=0x400000;
constexpr unsigned upKey=0x20004,downKey=0x80100,leftKey=0x10010,rightKey=0x40040;
constexpr unsigned prevKey=0x82,nextKey=0x208;
constexpr unsigned stats=0x1d4;

void refreshEquipment(BattlePersistentState& game,MemberStatusImage& member,const BattleMemberTables& tables) {
    refreshBattleMemberEquipment(game,member,tables);
    std::array<std::uint8_t,32> personal{};
    for(unsigned i=0;i<personal.size();++i)personal[i]=member.view().u8(0x5c+i);
    setMemberMagicStatus(member,tables,resolvedMagicKnowledge(tables.initial.categories,tables.initial.links,
        game.sharedMagic.at(game.bagSide),personal));
}
bool allMastered(ConstBattleImageView m,const BattleMemberTables& tables) {
    if(!hasFieldJobLevels(m))return false;
    for(unsigned i=0;i<std::min<std::size_t>(20,tables.jobs.size());++i){
        const auto& job=tables.jobs[i];
        if((job.flags&1)&&(job.sideMask&m.u8(0x32))&&m.i8(0xc4+i)<20)return false;
    }
    return true;
}
int nextGridCell(int current,int count,unsigned repeat) {
    if(count<2)return current;
    if(repeat&rightKey)return (current+1)%count;
    if(repeat&leftKey)return (current+count-1)%count;
    if(repeat&upKey){
        if(current>=4)return std::min(current,11)-4;
        if(current+8<count)return current+8;
        return current+4<count?current+4:current;
    }
    if(repeat&downKey){
        if(current<4)return current+4<count?current+4:current;
        if(current<8)return current+4<count?current+4:current-4;
        return std::min(current,11)-8;
    }
    return current;
}
void previewJob(BattleImageView menu,FieldItemServices& s,const BattleMemberTables& tables,int id,int job) {
    auto& live=s.game.members.at(id);
    auto member=live;
    auto bag=s.bag;
    auto m=member.view();
    std::array<int,5> equipment{};
    for(unsigned part=0;part<equipment.size();++part){
        equipment[part]=m.i16(0x4e +2*part);
        m.put16(0x4e +2*part,0);
    }
    const auto saved=readAbilitySlots(m);
    const int hp=m.i32(0x118),mp=m.i32(0x11c),old=m.u8(0x34);
    for(unsigned i=0;i<7;++i)menu.put32(0x308+4*i,m.u32(stats+4*i));
    changeFieldJob(member,bag,s.game,tables,job);
    for(unsigned i=0;i<7;++i)menu.put32(0x33c+4*i,m.u32(stats+4*i));
    changeFieldJob(member,bag,s.game,tables,old);
    auto slots=readAbilitySlots(m);
    for(unsigned cell=0;cell<slots.cells.size();++cell)
        if(saved.cells[cell])setAbilitySlot(slots,int(cell),saved.cells[cell],tables.initial.passives);
    for(unsigned cell=0;cell<slots.cells.size();++cell)m.put16(0x304+2*cell,slots.cells[cell]);
    for(unsigned part=0;part<equipment.size();++part)m.put16(0x4e +2*part,equipment[part]);
    m.put32(0x118,hp);
    m.put32(0x11c,mp);
    refreshEquipment(s.game,member,tables);
    // The two original changes regrant missed knowledge and count empty gear
    // slots as item 0. Keep those effects along with the restored loadout.
    live=member;
    s.bag=std::move(bag);
}
}

bool hasFieldJobLevels(ConstBattleImageView member) {
    return (member.u8(0xbc)&1)!=0;
}
int fieldJobChoice(ConstBattleImageView menu) {
    const int index=menu.i32(0x28);
    return index>=0&&index<menu.i32(0x3c0)?menu.i32(0x370+4*index):0;
}
void buildFieldJobList(BattleImageView menu,ConstBattleImageView member,
    const BattlePersistentState& game,const BattleMemberTables& tables) {
    menu.put32(0x3c0,0);
    if(!hasFieldJobLevels(member))return;
    std::vector<int> jobs;
    for(unsigned i=1;i<std::min<std::size_t>(20,tables.jobs.size());++i)
        if((game.learnedJobs&(1U<<i))&&(tables.jobs[i].sideMask&member.u8(0x32)))jobs.push_back(int(i));
    // Original exchange sort. Equal keys can be displaced by an earlier swap.
    for(std::size_t i=0;i<jobs.size();++i)
        for(std::size_t k=i+1;k<jobs.size();++k)
            if(tables.jobs[jobs[k]].menuOrder<tables.jobs[jobs[i]].menuOrder)std::swap(jobs[k],jobs[i]);
    menu.put32(0x74,0);
    for(unsigned i=0;i<jobs.size();++i){
        menu.put32(0x370+4*i,jobs[i]);
        if(jobs[i]==member.u8(0x34))menu.put32(0x74,i);
    }
    menu.put32(0x3c0,jobs.size());
    menu.put8(0x3c4,0);
}
void openFieldJob(BattleImageView menu,FieldItemServices& s,const BattleMemberTables& tables) {
    menu.put32(0x24,0);
    menu.put32(0x28,0);
    menu.put32(0x40,0);
    menu.put32(0xbe4,0);
    menu.put32(0xbe8,0);
    buildFieldJobList(menu,s.game.members.at(s.party.at(menu.i32(0x38))).view(),s.game,tables);
}
void changeFieldJob(MemberStatusImage& member,FieldItemInventory& bag,BattlePersistentState& game,
    const BattleMemberTables& tables,int job,const std::function<void()>& equipStatus) {
    if(job<0||std::size_t(job)>=tables.jobs.size()||job>=20)throw Unsupported("Job is outside the original member table");
    auto m=member.view();
    for(unsigned part=0;part<5;++part){
        addEquipmentInventoryItem(bag,game,m.i16(0x4e +2*part),1);
        m.put16(0x4e +2*part,0);
    }
    m.put8(0x34,job);
    initializeBattleMemberJob(game,member,tables,equipStatus);
}
void commitFieldJob(BattleImageView menu,FieldItemServices& s,const BattleMemberTables& tables) {
    const int id=s.party.at(menu.i32(0x38));
    auto member=s.game.members.at(id);
    auto bag=s.bag;
    changeFieldJob(member,bag,s.game,tables,fieldJobChoice(menu));
    s.game.members.at(id)=member;
    s.bag=std::move(bag);
    menu.put32(0x44,0);
}

void stepFieldJob(BattleImageView menu,FieldItemServices& s,const BattleMemberTables& tables,
    unsigned trigger,unsigned repeat,std::string& notice,bool desktopGrid,int* preferredColumn) {
    const int phase=menu.i32(0x40),position=menu.i32(0x38),id=s.party.at(position);
    auto m=s.game.members.at(id).view();
    const auto sound=[&](int effect){if(s.sound)s.sound(effect,false);};
    const auto buzz=[&](const char* message){notice=message;sound(3);};
    const bool confirm=trigger&okKey,back=trigger&backKey;
    const bool horizontal=repeat&(leftKey|rightKey);
    const int count=menu.i32(0x3c0),job=fieldJobChoice(menu);
    if(phase==1 && !m.u8(0xc5) && allMastered(m,tables)){
        m.put8(0xc5,20);
        s.job(id);
        notice="Freelancer mastered.";
        sound(2);
        return;
    }
    if(phase<=1 && !confirm && !back && (repeat&(prevKey|nextKey))){
        auto party=s.party;
        if(!s.reserveNavigation)std::fill(party.begin()+fieldFormationPartySize,party.end(),-1);
        const int direction=repeat&prevKey?-1:1;
        const int next=fieldMenuNextMember(party,position+direction,direction);
        if(next!=position){
            sound(1);
            notice.clear();
            s.equipment(party.at(next));
            menu.put32(0x38,next);
            const auto nextMember=s.game.members.at(party.at(next)).view();
            if(phase==1&&!hasFieldJobLevels(nextMember))menu.put32(0x40,0);
            else{
                buildFieldJobList(menu,nextMember,s.game,tables);
                menu.put32(0x28,0);
            }
            return;
        }
    }
    if(phase==0){
        if(confirm){
            if(!hasFieldJobLevels(m))buzz("This member cannot change jobs.");
            else if(!count)buzz("No jobs available for this member.");
            else{menu.put32(0x40,1);notice.clear();sound(1);}
        }else if(back){menu.put32(0x14,0);notice.clear();sound(1);}
        else if(horizontal){menu.put32(0x24,menu.u32(0x24)^1);notice.clear();sound(1);}
    }else if(phase==1){
        if(back){menu.put32(0x40,0);notice.clear();sound(1);}
        else if(confirm && count>0){
            if(menu.i32(0x24)==0){
                previewJob(menu,s,tables,id,job);
                menu.put32(0x2c,0);
                menu.put32(0x30,0);
                menu.put32(0xbe4,0);
                menu.put32(0x40,2);
                notice.clear();
                sound(1);
            }else if(m.i32(0xc0)>0 && (tables.jobs.at(job).flags&1) && m.i8(0xd8+job)<20){
                menu.put32(0x40,10);
                menu.put32(0x34,1);
                notice.clear();
                sound(1);
            }else buzz("This cap requires 1 JP and a job with a cap below 20.");
        }else if(count>0){
            const int cursor=menu.i32(0x28);
            const int next=desktopGrid?fieldMenuGridCursor(cursor,count,4,repeat,preferredColumn):nextGridCell(cursor,count,repeat);
            if(cursor!=next){menu.put32(0x28,next);notice.clear();sound(1);}
        }
    }else if(phase==2){
        if(confirm){
            menu.put32(0x3c8,0);
            if(job==m.u8(0x34))buzz("This member already has that job.");
            else if(!removeAllFieldEquipment(s,position))buzz("There is no room for the returned equipment.");
            else{
                menu.put32(0x14,2);
                menu.put32(0x44,2);
                notice.clear();
                sound(1);
            }
        }else if(back){menu.put32(0x40,1);notice.clear();sound(1);}
        else if((trigger&(leftKey|rightKey))&&job>=2){
            int highest=0;
            for(unsigned i=0;i<fieldFormationPartySize;++i){
                const int other=s.party[i];
                if(other>=0)highest=std::max(highest,int(s.game.members.at(other).view().i8(0xc4+job)));
            }
            menu.put32(0x6c8,highest);
            menu.put32(0xbe4,0);
            menu.put32(0xbe8,20);
            menu.put32(0x2c,menu.u32(0x2c)^1);
            sound(1);
        }
    }else if(phase==10){
        if(back || confirm){
            if(!back && menu.i32(0x34)==0){
                m.put8(0xd8+job,m.u8(0xd8+job)+1);
                m.put32(0xc0,m.i32(0xc0)-1);
                notice="Job level cap raised.";
                sound(2);
            }else{notice.clear();sound(1);}
            menu.put32(0x40,1);
        }else if(horizontal||(repeat&(upKey|downKey))){
            menu.put32(0x34,menu.u32(0x34)^1);
            sound(1);
        }
    }
}
}
