#pragma once
#include "field_runtime.h"
#include "oracle_data.h"
#include <algorithm>
namespace handover_test {
inline int word(std::int64_t v) {const auto u=std::uint32_t(v);return u<=INT32_MAX?int(u):int(std::int64_t(u)-0x100000000LL);}
inline void require(bool ok,const char* why) {if(!ok) throw std::runtime_error(why);}
inline seraph::Bytes bytes(const std::string& s) {seraph::Bytes b;for(std::size_t i=0;i<s.size();i+=2) b.data.push_back(std::uint8_t(std::stoul(s.substr(i,2),nullptr,16)));return b;}
inline int replay(const oracle::Node& doc) {
    using namespace seraph;int count=0;
    for(const auto& v:doc.at("vectors").array) {
        const auto family=v.at("family").string();if(family=="pause") continue;
        const auto& s=v.at("state");const auto& e=v.at("expect");FieldBanks banks(0);const auto c=bytes(s.at("desc").string());
        for(const auto& [k,n]:s.at("words").object) {const auto i=unsigned(std::stoul(k));banks.setVariable(i<128?0:2,i<128?int(i):int(i-128),word(n.number()));}
        BattleEncounter battle;
        if(family=="getref") {
            battle.at(0x7dec)=std::uint32_t(s.at("result_word").number());unsigned prints=0;
            require(fieldBattleReference(banks,c,battle,word(s.at("type").number()),word(s.at("index").number()),&prints)==word(e.at("value").number()),"Battle reference differs from ARM");
            require((prints!=0)==(e.at("printed").type=='t'),"Battle reference diagnostic differs from ARM");
        } else {
            require(family=="encount","Unexpected handover family");
            for(const auto& [k,n]:s.at("bc").object) battle.at(unsigned(std::stoul(k,nullptr,16)))=std::uint32_t(n.number());
            battle.setAutoOn(std::uint8_t(s.at("auto").number()));std::array<int,10> work{};for(unsigned i=0;i<10;++i) work[i]=word(s.at("work").at(i).number());
            const auto op=bytes(s.at("op").string()),form=bytes(s.at("form").string());
            FieldEvent event{};event.header[1]=1;event.commands.push_back({0,op.data});FieldMachine vm({event},1);
            require(vm.step(banks)==FieldOutcome::service && vm.service()->opcode==0x50,"Native battle packet decode");
            std::array<int,7> p;std::copy_n(vm.service()->arguments.begin(),7,p.begin());
            std::vector<std::string> hooks;FormationSource source;
            source.load=[&]{hooks.push_back("BufferControl::Load");};source.get=[&]()->const Bytes&{hooks.push_back("BufferControl::Get");return form;};source.release=[&]{hooks.push_back("BufferControl::Release");};
            source.partyParameter=[](unsigned)->std::optional<int>{return 0;}; // The oracle's explicitly fresh heap; production leaves unspecified cells unknown.
            fieldScriptEncounter(battle,p,banks,c,word(s.at("bank").number()),word(s.at("party_count").number()),source,work);
            for(const auto& [k,n]:e.at("bc").object) if(battle.at(unsigned(std::stoul(k,nullptr,16)))!=std::uint32_t(n.number())) throw std::runtime_error("Battle encounter ARM word "+k+" case "+std::to_string(count));
            require(battle.autoOn()==e.at("auto").number(),"Formation Auto toggle differs from ARM");
            const auto& ep=e.at("party");require(battle.party.has_value()==(ep.type!='n'),"Formation party pointer differs from ARM");
            if(battle.party) {require(battle.party->size()==ep.array.size(),"Formation party size");for(unsigned i=0;i<ep.array.size();++i) require((*battle.party)[i].member==word(ep.at(i).at(0).number()) && (*battle.party)[i].parameter==word(ep.at(i).at(1).number()),"Formation party row differs from ARM");}
            for(unsigned i=0;i<10;++i) require(work[i]==word(e.at("work").at(i).number()),"Encounter scratch differs from ARM");
            require(hooks.size()==e.at("hooks").array.size(),"Formation resource call count");for(unsigned i=0;i<hooks.size();++i) require(hooks[i]==e.at("hooks").at(i).at(0).string() && e.at("hooks").at(i).array.size()==1,"Formation resource call order");
            require(e.at("null").number()==0,"Unexpected original NULL guard");
        }
        ++count;
    }
    require(count==120,"Frozen handover complete subset count");return count;
}
}
