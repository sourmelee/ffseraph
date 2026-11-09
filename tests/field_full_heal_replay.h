#pragma once
#include "field_runtime.h"
#include "oracle_data.h"

namespace full_heal_test {
inline void require(bool ok,const char* why) {if(!ok) throw std::runtime_error(why);}
inline int word(std::int64_t n) {const auto u=std::uint32_t(n);return u<=0x7fffffffU?int(u):int(std::int64_t(u)-0x100000000LL);}
inline seraph::FieldEvent event(const std::vector<std::uint8_t>& packet) {
    seraph::FieldEvent e{};e.header[1]=10;e.header[7]=1;e.header[8]=4;e.commands={{100,packet},{102,{0x57}}};return e;
}
inline seraph::MemberStatusImage member(int hp,int maxHp,int mp,int maxMp,std::uint32_t status) {
    seraph::MemberStatusImage m;for(unsigned i=0;i<m.words.size();++i) m.words[i]=0x93450000U+i;
    auto v=m.view();v.put32(0x118,hp);v.put32(0x1f0,maxHp);v.put32(0x11c,mp);v.put32(0x1f4,maxMp);v.put32(0x120,status);return m;
}
// Full party/member and selection projections only. The original fixture's raw
// 16-word script frame and pre-seeded scratch do not have a complete native
// representation here; these records must remain pending in the full inventory.
inline std::array<unsigned,2> projections(const oracle::Node& document) {
    using namespace seraph;std::array<unsigned,2> counts{};
    for(const auto& record:document.at("vectors").array) {
        const auto& state=record.at("state");const auto encoded=state.at("op").string();
        const bool condition=encoded.substr(0,2)=="12";
        if(!condition && encoded.substr(0,2)!="13")continue;
        const auto& expected=record.at("expect");require(encoded.size()==(condition?10:4),"Party vitals packet inventory changed");
        std::vector<std::uint8_t> packet;
        for(std::size_t i=0;i<encoded.size();i+=2)packet.push_back(std::uint8_t(std::stoul(encoded.substr(i,2),nullptr,16)));
        std::array<std::optional<MemberStatusImage>,8> members;std::array<int,8> ids{};
        const unsigned offsets[]{0x118,0x1f0,0x11c,0x1f4,0x120};
        for(unsigned slot=0;slot<8;++slot) {
            ids[slot]=word(state.at("party_ids").at(slot).number());const auto& row=state.at("party").at(slot);if(row.type=='n') continue;
            require(row.array.size()==5,"Party vitals row inventory");members[slot]=member(0,0,0,0,0);
            for(unsigned i=0;i<5;++i) members[slot]->view().put32(offsets[i],row.at(i).number());
        }
        const auto before=members;const auto idsBefore=ids;FieldBanks banks(0);
        for(unsigned i=0;i<state.at("bank2").array.size();++i) banks.setVariable(2,int(i),word(state.at("bank2").at(i).number()));
        const auto banksBefore=banks;
        FieldPartyMembers party{[&]{return ids;},[&](unsigned slot)->MemberStatusImage*{return members.at(slot)?&*members[slot]:nullptr;}};
        FieldMachine vm({event(packet)},10);const auto workBefore=vm.scriptWork();
        require(vm.step(banks)==FieldOutcome::service,"Party vitals portable request missing");
        if(condition)vm.applyMemberConditionService(party);else vm.applyFullHealService(party);
        for(unsigned slot=0;slot<8;++slot) {
            const auto& wanted=expected.at("party").at(slot);require(bool(members[slot])==(wanted.type!='n'),"Party vitals changed null member ownership");
            if(!members[slot]) continue;
            auto projected=*before[slot];for(unsigned i=0;i<5;++i) projected.view().put32(offsets[i],wanted.at(i).number());
            require(members[slot]->words==projected.words,"Complete member image differs from frozen ARM party output");
        }
        require(ids==idsBefore,"Party vitals changed party IDs");
        for(int i=0;i<512;++i) require(banks.variable(2,i)==banksBefore.variable(2,i),"Party vitals changed work/page banks");
        require(vm.scriptWork()==workBefore && !vm.waiting() && !vm.service() && vm.depth()==1 && vm.location().block==1,"Party vitals changed scratch/wait or failed synchronous continuation");
        require(expected.at("hooks").array.empty() && expected.at("null").number()==0,"Party vitals fixture has unsupported hook/null output");
        require(expected.at("work").array.size()==10 && expected.at("frame").array.size()==16,"Party vitals raw script output shape changed");
        ++counts[condition?1:0];
    }
    require(counts==std::array<unsigned,2>{50,35},"Frozen party vitals subset inventory");return counts;
}
}
