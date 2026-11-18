#include "field_equipment.h"
#include "field_menu.h"
#include <algorithm>

namespace seraph {
namespace {
std::int64_t signed64(std::uint64_t n){return n<=INT64_MAX?std::int64_t(n):-1-std::int64_t(~n);}
std::int32_t signed32(std::uint32_t n){return n<=INT32_MAX?std::int32_t(n):-1-std::int32_t(~n);}
bool both(ConstBattleImageView m,ConstBattleImageView item){const auto f=item.u16(0x26);return (f&1)||((m.u8(0x12c)&2)&&(f&2));}
}
unsigned fieldEquipmentSortFlags(int part,int mode){
    constexpr unsigned flags[]{0,1,2,0,1,2,1,5,2,1,5,2,1,5,2};
    if(part<0||part>=5||mode<0||mode>=3)throw Unsupported("Equipment sort requires an original part and mode");return flags[3*part+mode];
}
void fieldEquipmentList(FieldEquipmentList& out,const BattlePersistentState& g,ConstBattleImageView member,unsigned jobClass,const FieldItemInventory& bag,int part,bool remove,unsigned flags){
    out={};if(remove)out.ids.push_back(0);
    // MakeSort intentionally follows slot order and does not check quantities.
    for(int id:bag.slots.at(bag.activeBag))if(id&&equipmentAllowed(g,member,jobClass,id,part,false)){if(out.ids.size()>=640)throw Unsupported("Equipment candidates exceed their original scratch owner");out.ids.push_back(id);}
    out.keys.resize(out.ids.size());const unsigned first=remove?1:0;
    for(unsigned pass=0;pass<3;++pass){std::uint32_t rank=0;std::int64_t last=0;
        for(unsigned p=0;p<out.ids.size();++p){const int id=out.ids[p];if(!id){out.keys[p]=0;continue;}const auto item=g.items.at(id).view();std::uint64_t high=0;
            if(pass){const auto previous=out.keys[p]>>10;if(last<previous){++rank;last=previous;}high=std::uint64_t(rank)<<32;}
            std::uint32_t key=0;if(!pass){const auto t=item.u8(0x10);key=((flags&1)^unsigned(!(t>=1&&t<=15)))<<8;if(flags&2)key|=t;}
            else{const bool magic=unsigned(pass!=2)==((flags&4)>>2);const unsigned off=magic?0x3c:0x38;const auto sum=std::uint32_t(item.i16(off))*256U+std::uint32_t(item.i16(off+2));key=0xffffU-sum;}
            out.keys[p]=signed64(high+std::uint64_t(std::int64_t(signed32(key<<10)))+std::uint32_t(id));
        }
        // Original QuickSort stops a partition on equal keys, including duplicate
        // bag-slot IDs. A library sort changes later dense-rank passes in that case.
        std::vector<std::array<int,2>> stack;if(out.ids.size()>first)stack.push_back({int(first),int(out.ids.size())-1});
        while(!stack.empty()){const auto range=stack.back();stack.pop_back();const int low=range[0],high=range[1];if(low>=high)continue;
            const auto pivot=(out.keys[low+(high-low)/2]+out.keys[low]+out.keys[high])/3;int i=low,j=high,ai=0,steps=0;
            for(;;){ai=i;while(out.keys[ai]<pivot)++ai;int bj=j;while(pivot<out.keys[bj])--bj;steps=ai-i+1;
                if(bj<=ai||out.keys[ai]==out.keys[bj])break;std::swap(out.keys[ai],out.keys[bj]);std::swap(out.ids[ai],out.ids[bj]);i=ai;j=bj;
            }
            if(high<=low+1||(low+1)-i==steps)continue;if(ai-1!=low&&low<=ai-1)stack.push_back({low,ai-1});if(high>ai)stack.push_back({ai,high});
        }
    }
}
std::array<std::int32_t,13> fieldEquipmentStats(ConstBattleImageView m){
    std::array<std::int32_t,13> out;for(unsigned i=0;i<13;++i)out[i]=m.i32(0x1f0+4*i);
    auto strength=m.u32(0x1f8);if(m.i32(0x1f8)>99)strength=100+((strength-100)>>1);
    const auto lv=std::uint32_t(m.i8(0x114)+1);const auto adjusted=signed32(lv+((lv&0xc000)>>14));
    const auto quarter=adjusted>=0?adjusted/4:int((std::int64_t(adjusted)-3)/4);
    out[7]=signed32(m.u32(0x20c)+std::uint32_t(quarter)+strength+3);return out;
}
void setFieldEquipmentStats(BattleImageView menu,ConstBattleImageView m){const auto stats=fieldEquipmentStats(m);for(unsigned i=0;i<stats.size();++i)menu.put32(0x33c+4*i,stats[i]);}
void previewFieldEquipment(BattleImageView menu,BattlePersistentState& g,int id,int part,int item,const std::function<void(int)>& refresh){
    if(part<0||part>=5||!refresh)throw Unsupported("Equipment comparison requires original slot and refresh owners");
    auto m=g.members.at(id).view();const int otherPart=part==0?1:0;int other=0;
    if(part<2&&both(m,g.items.at(item).view())){other=m.i16(0x4e +2*otherPart);if(other)m.put16(0x4e +2*otherPart,0);}
    const int old=m.i16(0x4e +2*part);m.put16(0x4e +2*part,item);refresh(id);setFieldEquipmentStats(menu,g.members.at(id).view());m.put16(0x4e +2*part,old);if(other)m.put16(0x4e +2*otherPart,other);refresh(id);
    // Native preview restores the slots, while the first HP/MP clamp persists.
}
EquipmentResult removeFieldEquipment(FieldItemInventory& bag,BattlePersistentState& g,MemberStatusImage& member,int part){
    if(part<0||part>=5)return {};auto m=member.view();const int old=m.i16(0x4e +2*part);if(!old)return {};
    if(addEquipmentInventoryItem(bag,g,old,1))return {false,true};m.put16(0x4e +2*part,0);return {true,false};
}
void stepFieldEquipment(BattleImageView v,FieldEquipmentList& list,FieldItemServices& s,const BattleMemberTables& tables,unsigned key,unsigned repeat,std::string& notice){
    auto sound=[&](int id){if(s.sound)s.sound(id,false);};
    auto current=[&](){return s.party.at(v.i32(0x38));};auto commitStats=[&]{for(unsigned i=0;i<13;++i)v.put32(0x308+4*i,v.u32(0x33c+4*i));};
    auto rebuild=[&](int keep,bool preview){const int id=current(),part=v.i32(0x2c);const auto m=s.game.members.at(id).view();
        fieldEquipmentList(list,s.game,m,tables.jobs.at(m.u8(0x34)).equipClass,s.bag,part,true,fieldEquipmentSortFlags(part,v.i32(0x2d4)));
        list.cursor=list.ids.size()>1?1:0;if(keep>=0&&keep<int(list.ids.size()))list.cursor=keep;v.put32(0x30,list.cursor);v.put32(0xbe8,list.ids.size());v.put32(0xbe4,0);
        if(preview)previewFieldEquipment(v,s.game,id,part,list.ids.at(list.cursor),s.equipment);
    };
    const int phase=v.i32(0x40),part=v.i32(0x2c),id=current();auto m=s.game.members.at(id).view();
    if(!phase){v.put32(0x2c,0);v.put32(0x40,1);rebuild(-1,false);return;}
    if(phase!=1&&phase!=2&&phase!=10&&phase!=11)throw Unsupported("Equipment screen requires its original phase owner");
    if(phase>=10&&!(key&0x7f03fe))return;
    if(key&0x200000){v.put32(0x2d4,(v.u32(0x2d4)+1)%3);sound(1);notice.clear();v.put32(0x40,phase==1||phase==10?10:11);rebuild(-1,phase==2||phase==11);return;}
    if(phase==1||phase==10){
        if(key&0x100020){if(!v.i32(0x28)&&equipmentPartSelectable(s.game,s.game.members.at(m.i8(0x30)).view(),part)){sound(1);notice.clear();v.put32(0x40,2);rebuild(-1,true);}else{sound(3);notice="This slot cannot be changed.";}}
        else if(key&0x400000){sound(1);notice.clear();v.put32(0x14,0);}
        else if(repeat&(0x82|0x208)){const int direction=repeat&0x82?-1:1,slot=fieldMenuNextMember(s.party,v.i32(0x38)+direction,direction);if(slot!=v.i32(0x38)){sound(1);notice.clear();s.equipment(s.party[slot]);v.put32(0x38,slot);setFieldEquipmentStats(v,s.game.members.at(s.party[slot]).view());commitStats();rebuild(-1,false);}}
        else{const int delta=repeat&0x20004?-1:repeat&0x80100?1:0;if(delta){sound(1);notice.clear();v.put32(0x2c,(part+delta+5)%5);rebuild(-1,false);}}
        if(v.i32(0x40)==10&&v.i32(0x14)==5)v.put32(0x40,1);return;
    }
    bool refresh=false;int keep=-1;
    if(key&0x100020){sound(1);keep=list.cursor;const int item=list.ids.at(list.cursor);EquipmentResult result;
        if(!item)result=removeFieldEquipment(s.bag,s.game,s.game.members.at(id),part);
        else{v.put32(0x2b4,0);result=equipMemberItem(s.bag,s.game,s.game.members.at(id),tables.jobs.at(m.u8(0x34)).equipClass,item,part);v.put32(0x2b4,result.bagFull);}
        if(result.changed){sound(1);notice.clear();s.equipment(id);commitStats();refresh=true;if(item)v.put32(0x40,1);}
        else{sound(3);notice=result.bagFull?"There is no room for the returned equipment.":item?"Unable to equip this item.":"Nothing equipped.";if(result.bagFull){refresh=true;s.equipment(id);}}
    }else if(key&0x400000){sound(1);notice.clear();v.put32(0x40,1);refresh=true;}
    else{const int delta=repeat&0x20004?-1:repeat&0x80100?1:0,next=list.cursor+delta;if(delta&&next>=0&&next<int(list.ids.size())){sound(1);notice.clear();list.cursor=next;}}
    if(v.i32(0x30)!=list.cursor){v.put32(0x30,list.cursor);previewFieldEquipment(v,s.game,id,part,list.ids.at(list.cursor),s.equipment);}
    if(v.i32(0x40)==11&&v.i32(0x14)==5)v.put32(0x40,2);if(refresh)rebuild(keep,false);
}
}
