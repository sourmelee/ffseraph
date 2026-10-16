#pragma once
#include "field_runtime.h"
#include "oracle_data.h"

namespace party_join_test {
inline void require(bool ok,const char* why) {if(!ok) throw std::runtime_error(why);}
inline int word(std::int64_t n) {const auto u=std::uint32_t(n);return u<=0x7fffffffU?int(u):int(std::int64_t(u)-0x100000000LL);}
inline seraph::FieldEvent event(const std::vector<std::uint8_t>& packet) {
    seraph::FieldEvent e{};e.header[1]=10;e.header[7]=1;e.header[8]=4;e.commands={{100,packet},{100+packet.size(),{0x57}}};return e;
}
inline seraph::MemberStatusImage member(int hp,std::uint32_t status,int value,unsigned seed=0) {
    seraph::MemberStatusImage m;for(unsigned i=0;i<m.words.size();++i) m.words[i]=0x93450000U+seed*0x1000U+i;
    auto v=m.view();v.put32(0x118,hp);v.put32(0x120,status);v.put32(0x134,value);return m;
}
inline void seedScratch(seraph::FieldMachine& vm) {
    // The actual VM is mutable. Test-only access seeds the original oracle's
    // 0x5a scratch pattern, so failing to clear any of the ten words is visible.
    const_cast<std::array<std::int32_t,10>&>(vm.scriptWork()).fill(0x5a5a5a5a);
}
// Every output of the 113 opcode-0x18 records is represented and compared.
// Opcodes 0x14 and 0x17 are deliberately excluded and remain pending.
inline unsigned replay(const oracle::Node& document) {
    using namespace seraph;unsigned count=0,index=0;
    for(const auto& record:document.at("vectors").array) {
        ++index;const auto& state=record.at("state");const auto encoded=state.at("op").string();if(encoded.substr(0,2)!="18") continue;
        try {
            const auto& expected=record.at("expect");require(encoded.size()==14,"Party-member packet length changed");
            const std::array<const char*,7> keys{{"tables","members","entry","work","hooks","prints","null"}};
            require(expected.object.size()==keys.size(),"Party-member expected output shape changed");for(const auto key:keys) expected.at(key);
            std::vector<std::uint8_t> packet;for(unsigned i=0;i<encoded.size();i+=2) packet.push_back(std::uint8_t(std::stoul(encoded.substr(i,2),nullptr,16)));
            require(state.at("tables").array.size()==2 && state.at("members").array.size()==24 && state.at("entry").array.size()==3,"Party-member input ownership shape changed");
            std::array<std::array<int,8>,2> tables{};std::array<MemberStatusImage,24> members;std::array<int,3> entry{};
            const auto side=word(state.at("side").number());require(side>=0 && side<2,"Party-member side outside frozen fixture");
            for(unsigned t=0;t<2;++t) {
                require(state.at("tables").at(t).array.size()==8 && expected.at("tables").at(t).array.size()==8,"Party-member table size changed");
                for(unsigned slot=0;slot<8;++slot) tables[t][slot]=word(state.at("tables").at(t).at(slot).number());
            }
            const unsigned offsets[]{0x118,0x120,0x134};
            for(unsigned i=0;i<24;++i) {
                const auto& row=state.at("members").at(i);require(row.array.size()==3,"Party-member row size changed");members[i]=member(0,0,0,i);
                for(unsigned k=0;k<3;++k) members[i].view().put32(offsets[k],row.at(k).number());
            }
            for(unsigned i=0;i<3;++i) entry[i]=word(state.at("entry").at(i).number());
            const auto beforeMembers=members;const auto beforeTables=tables;const auto beforeEntry=entry;const auto beforeSide=side;
            FieldBanks banks(0);for(unsigned i=0;i<state.at("bank2").array.size();++i) banks.setVariable(2,int(i),word(state.at("bank2").at(i).number()));
            const auto beforeBanks=banks;std::vector<int> controlHooks;unsigned nullDereferences=0;
            FieldPartyTable party{[&]() -> std::array<int,8>& {return tables[side];},[&](int id)->MemberStatusImage*{
                if(id<0 || id>=24) {++nullDereferences;throw std::runtime_error("Frozen party opcode attempted an invalid member dereference");}return &members[unsigned(id)];
            },[&](int slot){controlHooks.push_back(slot);}};
            FieldMachine vm({event(packet)},10);seedScratch(vm);
            require(vm.step(banks)==FieldOutcome::service && vm.service() && vm.service()->opcode==0x18,"Party-member owned request missing");
            std::vector<std::int32_t> arguments{packet[1]};for(unsigned k=0;k<4;++k) arguments.push_back((packet[2]&(1U<<k))?beforeBanks.variable(2,packet[3+k]):packet[3+k]);
            require(vm.service()->arguments==arguments,"Party-member VM argument decoding differs");vm.applyPartyMemberService(party);
            for(unsigned t=0;t<2;++t) for(unsigned slot=0;slot<8;++slot) require(tables[t][slot]==word(expected.at("tables").at(t).at(slot).number()),"Party table differs from frozen ARM");
            require(tables[unsigned(1-side)]==beforeTables[unsigned(1-side)],"Party-member changed inactive side");
            require(expected.at("members").array.size()==members.size(),"Party-member output member inventory changed");
            for(unsigned i=0;i<24;++i) {
                auto wanted=beforeMembers[i];const auto& row=expected.at("members").at(i);require(row.array.size()==3,"Party-member output row changed");
                for(unsigned k=0;k<3;++k) wanted.view().put32(offsets[k],row.at(k).number());
                require(members[i].words==wanted.words,"Party-member complete persistent image differs from frozen ARM");
            }
            require(expected.at("entry").array.size()==entry.size() && entry==beforeEntry && side==beforeSide,"Party-member changed entry-list/side ownership");
            for(unsigned i=0;i<3;++i) require(entry[i]==word(expected.at("entry").at(i).number()),"Party-member entry bits differ");
            require(expected.at("work").array.size()==10,"Party-member script work shape changed");
            for(unsigned i=0;i<10;++i) require(vm.scriptWork()[i]==word(expected.at("work").at(i).number()),"Party-member script scratch differs from frozen ARM");
            for(int i=0;i<512;++i) require(banks.variable(2,i)==beforeBanks.variable(2,i),"Party-member changed bank2 or aliased persistent pages");
            const auto& wantedHooks=expected.at("hooks").array;require(controlHooks.size()==wantedHooks.size(),"Party-member control hook count differs");
            for(unsigned i=0;i<controlHooks.size();++i) require(wantedHooks[i].array.size()==2 && wantedHooks[i].at(0).string()=="FieldClass::SetControlMember" && controlHooks[i]==word(wantedHooks[i].at(1).number()),"Party-member control hook order/argument differs");
            require(party.diagnostics==std::uint32_t(expected.at("prints").number()) && nullDereferences==std::uint32_t(expected.at("null").number()),"Party-member diagnostic/null output differs");
            require(!vm.waiting() && !vm.service() && vm.depth()==1 && vm.location().block==1,"Party-member did not continue synchronously after owned mutation");++count;
        } catch(const std::exception& e) {throw std::runtime_error("field_party record "+std::to_string(index)+": "+e.what());}
    }
    require(count==113,"Frozen opcode-0x18 inventory changed");return count;
}
}
