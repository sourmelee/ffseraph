#pragma once
#include "battle_state_replay.h"
#include "battle_members.h"
#include "battle_commands.h"
namespace member_test {
using namespace seraph;
using oracle::Node;
inline void check(bool ok,const char* message) {if(!ok) throw std::runtime_error(message);}
inline BattleMemberTables tables(const Node& c) {
    BattleMemberTables t;
    auto found=c.object.find("jobs");if(found!=c.object.end()) for(const auto& j:found->second.array) {
        BattleJobDefinition d;d.base.flags=std::uint32_t(j.at(1).number());d.base.baseSlotCount=std::uint8_t(j.at(4).number());d.flags=unsigned(j.at(8).number());
        for(unsigned i=0;i<7;++i) d.base.growth[i]=std::uint8_t(j.at(2).at(i).number());for(unsigned i=0;i<6;++i) d.base.innateAbilities[i]=std::uint8_t(j.at(5).at(i).number());
        for(unsigned i=0;i<20;++i) {const auto& e=j.at(6).at(i);d.learn[i]={int(e.at(0).number()),int(e.at(1).number()),int(e.at(2).number())};}t.jobs.push_back(d);
    }
    found=c.object.find("defs");if(found!=c.object.end()) for(const auto& d:found->second.array) {
        PassiveRecord p;p.body[0]=std::uint8_t(d.at(0).number());p.body[4]=std::uint8_t(d.at(1).number());p.body[5]=std::uint8_t(d.at(2).number());p.body[6]=std::uint8_t(d.at(3).number());
        p.body[7]=std::uint8_t(std::uint16_t(d.at(4).number())>>8);p.body[8]=std::uint8_t(d.at(4).number());p.body[17]=std::uint8_t(d.at(5).number());t.initial.passives.push_back(p);
    }
    found=c.object.find("rows");if(found!=c.object.end()) for(const auto& r:found->second.array) t.initial.levels.push_back({int(r.at(0).number()),int(r.at(1).number()),int(r.at(2).number()),int(r.at(3).number())});
    found=c.object.find("cmds");if(found!=c.object.end()) for(const auto& r:found->second.array) t.initial.commands.push_back(std::uint32_t(r.number()));
    found=c.object.find("magic");if(found!=c.object.end()) for(const auto& r:found->second.array) {t.initial.categories.push_back(std::uint8_t(r.at(0).number()));t.magicLevels.push_back(std::uint8_t(r.at(1).number()));}
    return t;
}
inline MemberStatusImage member(const Node& input) {
    MemberStatusImage m;auto v=m.view();v.put8(0x34,input.at("job").number());v.put8(0x32,input.at("side").number());v.put32(0xbc,input.at("sys").number());v.put32(0xc0,input.at("jp").number());
    for(unsigned i=0;i<20;++i) {v.put8(0xc4+i,input.at("lv").at(i).number());v.put8(0xd8+i,input.at("cap").at(i).number());v.put16(0xec+2*i,input.at("ap").at(i).number());}
    for(const auto& group:{std::pair<const char*,unsigned>{"ab",0x9c},{"mg",0x5c}}) for(const auto& n:input.at(group.first).array) {const auto id=unsigned(n.number());v.put8(group.second+id/8,v.u8(group.second+id/8)|(1U<<(id&7)));}
    return m;
}
inline bool supports(const std::string& fn) {return fn=="SetJobStatus" || fn=="InitMemberAbilitySlot" || fn=="Passives" || fn=="CreateMemberSelectAbilityList";}
inline void replayJob(const Node& c) {
    auto t=tables(c);const auto& fn=c.at("fn").string();
    if(fn=="CreateMemberSelectAbilityList") {
        BattlePersistentState game;auto& m=game.members[0];
        for(const auto& n:c.at("learned").array) {const auto id=unsigned(n.number());auto v=m.view();v.put8(0x9c+id/8,v.u8(0x9c+id/8)|(1U<<(id&7)));}
        const auto before=m.words;game.selectAbilities.fill(-93);game.selectAbilityCount=113;
        const auto n=createMemberSelectAbilityList(game,t.initial.passives,m,c.at("commands_only").type=='t');
        check(n==int(c.at("list").array.size()) && game.selectAbilityCount==n,"ARM selectable ability count differs");
        for(int i=0;i<128;++i) check(game.selectAbilities[std::size_t(i)]==(i<n?c.at("list").at(unsigned(i)).number():0),"Complete ARM selectable list differs");
        check(m.words==before,"Selectable list mutated member");
    } else if(fn=="SetJobStatus") {
        auto m=member(c.at("member"));auto v=m.view();v.put32(0x38,c.at("exp").number());for(const auto& [k,n]:c.at("bonus").object) v.put16(std::stoul(k,nullptr,16),n.number());
        std::vector<std::string> trace;setMemberJobStatus(m,t,[&]{trace.push_back("equip_status");});
        check(v.u8(0x114)==c.at("level_index").number() && v.u16(0x302)==c.at("capacity").number(),"ARM job level/capacity differ");
        for(unsigned i=0;i<7;++i) check(v.i32(0x1b8+4*i)==c.at("plain").at(i).number() && v.i32(0x1d4+4*i)==c.at("final").at(i).number(),"ARM plain/final job stats differ");
        check(trace.size()==c.at("trace").array.size(),"ARM job callee count differs");for(unsigned i=0;i<trace.size();++i) check(trace[i]==c.at("trace").at(i).string(),"ARM job call order differs");
    } else if(fn=="InitMemberAbilitySlot") {
        auto m=member(c.at("member"));std::array<std::uint8_t,16> shared{};for(const auto& n:c.at("shared").array) {const auto id=unsigned(n.number());shared[id/8]|=std::uint8_t(1U<<(id&7));}
        initMemberAbilitySlots(m,t,shared,false);const auto v=m.view();check(v.u16(0x2f4)==c.at("innate").array.size(),"ARM innate count differs");for(unsigned i=0;i<c.at("innate").array.size();++i) check(v.u16(0x2f6+2*i)==c.at("innate").at(i).number(),"ARM innate list differs");
    } else if(fn=="Passives") {
        t.jobs.resize(1);MemberStatusImage m;auto v=m.view();v.put16(0x302,c.at("capacity").number());v.put16(0x2f4,c.at("innate").array.size());
        for(unsigned i=0;i<c.at("innate").array.size();++i) v.put16(0x2f6+2*i,c.at("innate").at(i).number());for(unsigned i=0;i<6;++i) v.put16(0x304+2*i,c.at("slots").at(i).number());
        for(const auto& n:c.at("learned").array) {const auto id=unsigned(n.number());v.put8(0x9c+id/8,v.u8(0x9c+id/8)|(1U<<(id&7)));}
        std::vector<bool> known(t.initial.categories.size());for(const auto& n:c.at("known_magic").array) known.at(std::size_t(n.number()))=true;
        std::vector<int> items;for(const auto& n:c.at("item_abilities").array) items.push_back(int(n.number()));setMemberPassiveStatus(m,t,items,known,{});setMemberMagicStatus(m,t,known);
        check(v.u16(0x310)==c.at("selected").array.size(),"ARM passive count differs");for(unsigned i=0;i<c.at("selected").array.size();++i) check(v.i16(0x312+2*i)==c.at("selected").at(i).number(),"ARM selected passive differs");
        for(unsigned i=0;i<20;++i) check(v.u16(0x28c+2*i)==c.at("levels").at(i).number(),"ARM command category levels differ");
        check(v.u16(0x412)==c.at("commands").array.size(),"ARM command count differs");for(unsigned i=0;i<c.at("commands").array.size();++i) check(v.u16(0x414+2*i)==c.at("commands").at(i).number(),"ARM command differs");
        std::vector<int> castable;for(unsigned i=0;i<known.size();++i) if(v.u8(0x2b4+i/8)&(1U<<(i&7))) castable.push_back(int(i));
        check(castable.size()==c.at("castable").array.size(),"ARM castable count differs");for(unsigned i=0;i<castable.size();++i) check(castable[i]==c.at("castable").at(i).number(),"ARM castable spell differs");
    } else throw std::runtime_error("Unknown native member family");
}
inline void replayEquip(const Node& c) {
    const auto& input=c.at("state");MemberStatusImage m;battle_test::unruns(m.view(),input.at("member"));auto expected=m;
    // Equipment expect.member is a delta, including explicit zero writes.
    // Apply it to the untouched input, then compare every output byte.
    battle_test::unruns(expected.view(),c.at("expect").at("member"));BattlePersistentState game;
    for(const auto& [k,n]:input.at("items").object) battle_test::unruns(game.items[std::stoi(k)].view(),n);
    std::vector<PassiveRecord> defs(1);for(const auto& [k,n]:input.at("abilities").object) {const auto id=unsigned(std::stoul(k));if(id>=defs.size()) defs.resize(id+1);for(unsigned j=0;j<3;++j) defs[id].body[1+j]=std::uint8_t(n.at(j).number());defs[id].body[6]=std::uint8_t(n.at(3).number());}
    std::array<int,5> recollect{};for(unsigned i=0;i<5;++i) recollect[i]=int(input.at("recollect").at(i).number());
    setMemberEquipmentStatus(m,game,defs,std::uint32_t(input.at("job_mask").number()),recollect,[&]{auto v=m.view();v.put32(0x124,input.at("f124").number());v.put32(0x12c,input.at("flags12c").number());for(const auto& [k,n]:input.at("mods").object) v.put32(0x138+4*std::stoul(k),n.number());});
    const auto a=m.view().bytes(),b=expected.view().bytes();if(a.data!=b.data) {const auto at=std::mismatch(a.data.begin(),a.data.end(),b.data.begin()).first-a.data.begin();throw std::runtime_error("Complete ARM equipment image differs at byte "+std::to_string(at)+" native="+std::to_string(a.data[at])+" ARM="+std::to_string(b.data[at]));}
}
}
