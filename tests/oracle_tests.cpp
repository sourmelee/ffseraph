#include "battle_physical_replay.h"
#include "oracle_data.h"
#include "battle_table_replay.h"
#include "battle_member_replay.h"
#include "battle_actor_replay.h"
#include "battle_command_replay.h"
#include "battle_timing_replay.h"
#include "battle_screen_replay.h"
#include "battle_scheduler_start_replay.h"
#include "battle_script_runtime_replay.h"
#include <iostream>
#include <algorithm>

using namespace seraph;
using oracle::Node;
Bytes hex(const std::string& value) {
    if(value.size()%2) throw std::runtime_error("Odd hex fixture");
    Bytes b;
    auto nibble=[](char c) -> unsigned {
        if(c>='0' && c<='9') return unsigned(c-'0');
        if(c>='a' && c<='f') return unsigned(c-'a'+10);
        if(c>='A' && c<='F') return unsigned(c-'A'+10);
        throw std::runtime_error("Non-hex fixture");
    };
    for(std::size_t i=0;i<value.size();i+=2) b.data.push_back(std::uint8_t(nibble(value[i])*16+nibble(value[i+1])));
    return b;
}
template<class A> void assign(A& array,const Node& values) {
    for(const auto& [key,value]:values.object) {
        auto index=std::stoul(key);
        array.at(index)=typename A::value_type(value.number());
    }
}
void bscVector(const Node& v,std::size_t start,const Bytes& padding) {
    Bytes bytes; bytes.data.resize(start,0);
    auto code=hex(v.at("code").string()); bytes.data.insert(bytes.data.end(),code.data.begin(),code.data.end());
    for(unsigned i=0;i<32;++i) bytes.data.insert(bytes.data.end(),padding.data.begin(),padding.data.end());
    State s; s.rosterKnown=true; s.ownerSlot=s.selectedSlot=5;
    s.partySize=unsigned(v.at("party").number()); s.targetSlots=std::vector<int>{}; s.scriptMode=4;
    for(const auto& a:v.at("actors").array) {
        Actor actor{int(a.at(0).number()),int(a.at(1).number())+1,int(a.at(2).number()),true,{},{}};
        actor.scriptStatus=std::array<std::uint32_t,10>{};
        if(actor.slot==5) assign(*actor.scriptStatus,v.at("status"));
        s.actors.push_back(actor);
    }
    assign(s.variables,v.at("vars")); assign(s.flags,v.at("flags"));
    std::vector<std::array<int,2>> actions;
    // Match the upstream oracle's isolated callee boundary, never a gameplay default.
    s.queueAction=[&](int type,int id) { actions.push_back({type,id}); return false; };
    s.endAction=[](unsigned) {}; // Upstream stubs the lifecycle service in this fixture.
    s.randomWord=[&] { return std::uint32_t(v.at("rand").number()); };
    const auto& e=v.at("expect");
    auto expectedVars=s.variables; auto expectedFlags=s.flags;
    assign(expectedVars,e.at("vars")); assign(expectedFlags,e.at("flags"));
    std::vector<std::array<int,2>> expectedActions;
    for(const auto& a:e.at("actions").array) expectedActions.push_back({int(a.at(0).number()),int(a.at(1).number())});
    ScriptMachine vm(bytes,start,0,bytes.data.size());
    Outcome outcome=Outcome::running;
    unsigned steps=0;
    while(outcome==Outcome::running && steps++<100000) outcome=vm.step(s).outcome;
    if(outcome==Outcome::running) throw std::runtime_error("Native vector did not yield or finish");
    const int top=outcome==Outcome::finished ? -1 : 0;
    const int ret=outcome==Outcome::yielded ? 1 : 0;
    if(ret!=e.at("ret").number() || top!=e.at("top").number() || s.selectedSlot!=e.at("selected").number())
        throw std::runtime_error("Return/top/selected mismatch");
    if(top<0 ? e.at("pc").type!='n' : std::int64_t(vm.pc())!=e.at("pc").number())
        throw std::runtime_error("Saved PC mismatch: native " + std::to_string(vm.pc()));
    if(s.variables!=expectedVars || s.flags!=expectedFlags || actions!=expectedActions)
        throw std::runtime_error("Variable/flag/action output mismatch");
    const auto actor=std::find_if(s.actors.begin(),s.actors.end(),[](const Actor& a) { return a.slot==5; });
    for(const auto& [key,value]:e.at("status").object)
        if(actor==s.actors.end() || actor->scriptStatus->at(std::stoul(key))!=std::uint32_t(value.number()))
            throw std::runtime_error("Status output mismatch");
}
int main(int argc,char** argv) {
    if(argc!=2) { std::cerr << "Expected imported fixture directory\n"; return 1; }
    unsigned passed=0,failed=0,pending=0;
    try {
        const std::filesystem::path root=argv[1];
        for(const auto& name:{"bsc_vm_vectors","job_oracle_vectors","battle_oracle_vectors","command_oracle_vectors","shop_oracle_vectors","action_oracle_vectors"}) {
            auto package=oracle::load(root/(std::string(name)+".fov")); const auto& doc=package.at("document");
            std::cout << "SOURCE " << package.at("source").string() << " sha256=" << package.at("sha256").string() << '\n';
            std::map<std::string,std::array<unsigned,3>> counts;
            for(const auto& section:{"vectors","cases","equip","loaders"}) {
                auto found=doc.object.find(section); if(found==doc.object.end()) continue;
                std::size_t index=0;
                for(const auto& v:found->second.array) {
                    std::string family=section;
                    for(const auto& key:{"family","case","fn"}) {
                        auto field=v.object.find(key); if(field!=v.object.end()) { family=field->second.string(); break; }
                    }
                    const bool loader=std::string(name)=="battle_oracle_vectors" && std::string(section)=="loaders";
                    const bool equip=std::string(name)=="battle_oracle_vectors" && std::string(section)=="equip";
                    const bool job=std::string(name)=="job_oracle_vectors" && member_test::supports(family);
                    const bool actor=std::string(name)=="battle_oracle_vectors" && actor_test::supports(family);
                    const bool command=std::string(name)=="command_oracle_vectors" && command_test::supports(family);
                    const bool timing=std::string(name)=="battle_oracle_vectors" && timing_test::supports(family);
                    const bool screen=std::string(name)=="battle_oracle_vectors" && screen_test::supports(family);
                    const bool scheduler=std::string(name)=="battle_oracle_vectors" && scheduler_start_test::supports(family);
                    const bool physical=std::string(name)=="battle_oracle_vectors" && physical_test::supports(family);
                    const bool script=std::string(name)=="battle_oracle_vectors" && script_runtime_test::supports(family);
                    if(std::string(name)!="bsc_vm_vectors" && !loader && !equip && !job && !actor && !command && !timing && !screen && !scheduler && !script && !physical) { ++pending; ++counts[family][2]; ++index; continue; }
                    try {
                        if(loader) table_test::replay(v);
                        else if(equip) member_test::replayEquip(v);
                        else if(job) member_test::replayJob(v);
                        else if(actor) actor_test::replay(v);
                        else if(command) command_test::replay(v);
                        else if(timing) timing_test::replay(v);
                        else if(screen) screen_test::replay(v);
                        else if(scheduler) scheduler_start_test::replay(v);
                        else if(script) script_runtime_test::replay(v);
                        else if(physical) physical_test::replay(v);
                        else bscVector(v,std::size_t(doc.at("program_offset").number()),hex(doc.at("padding").string()));
                        ++passed; ++counts[family][0];
                    } catch(const std::exception& error) {
                        ++failed; ++counts[family][1];
                        if(failed<=12) std::cout << "FAIL " << family << '[' << index << "]: " << error.what() << '\n';
                    }
                    ++index;
                }
            }
            for(const auto& [family,c]:counts)
                std::cout << "  " << family << ": " << c[0] << " pass, " << c[1] << " fail, " << c[2] << " not implemented\n";
        }
    } catch(const std::exception& error) { ++failed; std::cerr << "ERROR " << error.what() << '\n'; }
    std::cout << "FFOracle native conformance: " << passed << " passed, " << failed << " failed, " << pending << " not implemented\n";
    return failed ? 1 : 0;
}
