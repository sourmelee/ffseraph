#include "checkpoint_compare.h"
#include <algorithm>
#include <sstream>

namespace seraph {
namespace {
std::string named(const std::function<std::string(int)>& lookup,const char* kind,int id){
    if(lookup){const auto name=lookup(id);if(!name.empty())return name+" ["+std::to_string(id)+"]";}
    return std::string(kind)+" "+std::to_string(id);
}
std::string memberName(const NativeSaveState& s,int id){
    if(id<0)return "Empty";
    if(std::size_t(id)<s.names.size()&&!s.names[id].empty())return s.names[id]+" ["+std::to_string(id)+"]";
    return "Member "+std::to_string(id);
}
std::string hex(std::uint32_t value){std::ostringstream out;out<<"0x"<<std::hex<<value;return out.str();}
}
CheckpointComparisonState inspectCheckpointEndpoint(const FieldStoryRuntime& r,std::uint64_t gameData){
    CheckpointComparisonState state;state.persistent=inspectNativeRuntime(r,gameData);
    if(r.battleGame.current!=4)return state;
    state.formation=r.battle.view().i32(0x7dc4);
    if(r.battleScene.initialized)for(unsigned slot=0;slot<5;++slot){
        const auto a=r.battle.actor(slot);if(!a.u8(0))continue;
        state.battleParty.push_back({a.i32(0x10),a.i32(0x30),a.i32(0x2c),a.i32(0x38),a.i32(0x34),a.u32(0xb4)});
    }
    return state;
}
std::vector<CheckpointChange> compareCheckpoints(const CheckpointComparisonState& before,const CheckpointComparisonState& after,const CheckpointNames& names){
    const auto& a=before.persistent;const auto& b=after.persistent;
    if(a.suspend||b.suspend)throw std::runtime_error("Verify the session endpoint before comparing it.");
    if(!nativeSaveGameDataCompatible(a.gameData,b.gameData))throw std::runtime_error("These checkpoints use different game data ("+std::to_string(a.gameData)+" and "+std::to_string(b.gameData)+").");
    std::vector<CheckpointChange> changes;
    const auto add=[&](const char* group,const std::string& label,std::string oldValue,std::string newValue){
        if(oldValue!=newValue)changes.push_back({group,label,std::move(oldValue),std::move(newValue)});
    };
    const auto number=[&](const char* group,const std::string& label,auto oldValue,auto newValue){
        if(oldValue!=newValue)add(group,label,std::to_string(oldValue),std::to_string(newValue));
    };
    number("Location","Chapter bank",a.story,b.story);number("Location","Frame",a.frames,b.frames);
    const auto location=[&](const auto& state){return names.location?names.location(state):"Map "+std::to_string(state.map);};
    if(a.map!=b.map||a.story!=b.story)add("Location","Area",location(a)+" ["+std::to_string(a.map)+"]",location(b)+" ["+std::to_string(b.map)+"]");
    const auto tile=[](const auto& state){return "("+std::to_string(state.x)+", "+std::to_string(state.y)+") / layer "+std::to_string(state.layer);};
    add("Location","Tile",tile(a),tile(b));
    number("Location","Debug profile",a.debugProfile,b.debugProfile);
    add("Battle","Formation",before.formation?std::to_string(*before.formation):"Field",after.formation?std::to_string(*after.formation):"Field");
    number("Party","Active group",a.activeParty+1,b.activeParty+1);
    for(unsigned group=0;group<a.groups.size();++group)for(unsigned slot=0;slot<a.groups[group].size();++slot){
        const int oldId=a.groups[group][slot],newId=b.groups[group][slot];
        if(oldId!=newId)add("Party","Group "+std::to_string(group+1)+" slot "+std::to_string(slot+1),memberName(a,oldId),memberName(b,newId));
    }
    for(int id=0;id<24;++id){
        const auto find=[&](const auto& state){return std::find_if(state.members.begin(),state.members.end(),[&](const auto& entry){return entry.id==id;});};
        const auto old=find(a),next=find(b);
        const auto label=memberName(next==b.members.end()?a:b,id);
        if(old==a.members.end()||next==b.members.end()){
            add("Member",label,old==a.members.end()?"Absent":"Present",next==b.members.end()?"Absent":"Present");continue;
        }
        add("Member",label+" name",memberName(a,id),memberName(b,id));
        const auto x=old->image.view(),y=next->image.view();
        number("Member",label+" level",x.i8(0x114)+1,y.i8(0x114)+1);
        if(x.u8(0x34)!=y.u8(0x34))add("Member",label+" job",named(names.job,"Job",x.u8(0x34)),named(names.job,"Job",y.u8(0x34)));
        number("Member",label+" EXP",x.u32(0x38),y.u32(0x38));
        number("Member",label+" JP",x.i32(0xc0),y.i32(0xc0));
        number("Vitals",label+" HP",x.i32(0x118),y.i32(0x118));number("Vitals",label+" max HP",x.i32(0x1f0),y.i32(0x1f0));
        number("Vitals",label+" MP",x.i32(0x11c),y.i32(0x11c));number("Vitals",label+" max MP",x.i32(0x1f4),y.i32(0x1f4));
        if(x.u32(0x120)!=y.u32(0x120))add("Vitals",label+" status",hex(x.u32(0x120)),hex(y.u32(0x120)));
        constexpr const char* slots[]{"right hand","left hand","head","body","accessory"};
        const auto gear=[&](int id){return id?named(names.item,"Item",id):"Empty";};
        for(unsigned slot=0;slot<std::size(slots);++slot){
            const int oldItem=x.u16(0x4e + 2*slot),newItem=y.u16(0x4e + 2*slot);
            if(oldItem!=newItem)add("Equipment",label+" "+slots[slot],gear(oldItem),gear(newItem));
        }
    }
    for(int id=0;id<24;++id){
        const auto find=[&](const auto& state){return std::find_if(state.battleParty.begin(),state.battleParty.end(),[&](const auto& member){return member.id==id;});};
        const auto old=find(before),next=find(after);
        const auto vitals=[](const auto& member){return std::to_string(member.hp)+"/"+std::to_string(member.maxHp)+" HP, "+
            std::to_string(member.mp)+"/"+std::to_string(member.maxMp)+" MP, status "+hex(member.status);};
        add("Battle vitals",memberName(b,id),old==before.battleParty.end()?"Absent":vitals(*old),next==after.battleParty.end()?"Absent":vitals(*next));
    }
    number("Inventory","Active bag",a.activeBag+1,b.activeBag+1);
    for(unsigned bag=0;bag<a.counts.size();++bag)for(unsigned id=0;id<a.counts[bag].size();++id)
        if(a.counts[bag][id]!=b.counts[bag][id])number("Inventory","Bag "+std::to_string(bag+1)+" "+named(names.item,"Item",id),a.counts[bag][id],b.counts[bag][id]);
    number("Gil","Active wallet",a.walletSide+1,b.walletSide+1);
    for(unsigned i=0;i<a.wallets.size();++i)number("Gil","Wallet "+std::to_string(i+1),a.wallets[i],b.wallets[i]);
    const auto bits=[&](const char* group,const std::string& prefix,unsigned word,std::uint32_t old,std::uint32_t next){
        if(old==next)return;
        for(unsigned bit=0;bit<32;++bit)if((old^next)&(1U<<bit))add(group,prefix+std::to_string(32*word+bit),old&(1U<<bit)?"Set":"Clear",next&(1U<<bit)?"Set":"Clear");
    };
    bits("Jobs","Learned job ",0,a.learnedJobs,b.learnedJobs);
    number("Story","Scenario page",a.page,b.page);
    for(unsigned page=0;page<a.flags1.size();++page){
        for(unsigned word=0;word<a.flags1[page].size();++word){
            bits("Story flags","Bank 1 page "+std::to_string(page)+" flag ",word,a.flags1[page][word],b.flags1[page][word]);
            bits("Story flags","Bank 3 page "+std::to_string(page)+" flag ",word,a.flags3[page][word],b.flags3[page][word]);
        }
        bits("Story flags","Bank 4 page "+std::to_string(page)+" flag ",0,a.flags4[page],b.flags4[page]);
        for(unsigned i=0;i<a.vars1[page].size();++i)number("Story variables","Bank 1 page "+std::to_string(page)+" index "+std::to_string(i),a.vars1[page][i],b.vars1[page][i]);
        for(unsigned i=0;i<a.vars4[page].size();++i)number("Story variables","Bank 4 page "+std::to_string(page)+" index "+std::to_string(i),a.vars4[page][i],b.vars4[page][i]);
    }
    bits("Story flags","Bank 5 flag ",0,a.flags5,b.flags5);
    if(a.map==b.map&&a.story==b.story){
        for(unsigned word=0;word<a.flags2.size();++word)bits("Map flags","Bank 2 flag ",word,a.flags2[word],b.flags2[word]);
        for(unsigned i=0;i<a.vars3.size();++i)number("Map variables","Bank 3 index "+std::to_string(i),a.vars3[i],b.vars3[i]);
    }
    number("RNG","Field draws",a.randomDraws,b.randomDraws);number("RNG","Battle draws",a.battleRandomUsed,b.battleRandomUsed);
    if(a.randomIndex!=b.randomIndex||a.random!=b.random)changes.push_back({"RNG","Field generator state","Before","Changed"});
    return changes;
}
}
