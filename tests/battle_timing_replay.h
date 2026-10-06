#pragma once
#include "battle_state_replay.h"
#include "battle_timing.h"
namespace timing_test {
using namespace seraph;
using battle_test::require;
using oracle::Node;
inline bool supports(const std::string& kind) {
    return kind=="startatb" || kind=="basetimer" || kind=="atbwait" || kind=="timer";
}
inline void replay(const Node& c) {
    auto s=battle_test::decode(c.at("state"));auto expected=battle_test::decode(c.at("state"));
    const auto& e=c.at("expect");const auto kind=c.at("case").string();std::int32_t ret=0;
    std::vector<std::string> hooks;
    BattleATBServices services;
    services.clearWaitEffect=[&](unsigned) {hooks.push_back("ClsWaitEffect");};
    services.startAction=[&](unsigned,int action,bool pushed) {
        require(action==0x10 && pushed,"ARM wait action operands differ");hooks.push_back("SetStartAction");
    }; // Only the two callees FFOracle's isolated timing oracle also stubs.
    if(kind=="timer") ret=battleMyTimer(s.battle,s.battle.actor(unsigned(c.at("args").at("t").number())));
    else if(kind=="basetimer") initBattleBaseTimer(s.battle,unsigned(s.partyCount));
    else if(kind=="atbwait") {BattleATBWaitWork work;initBattleATBWait(work,s.battle,unsigned(c.at("args").at("t").number()),services);}
    else if(kind=="startatb") {BattleStartATBWork work;setBattleStartATB(work,s.battle,unsigned(s.partyCount),s.game.random,services);}
    else throw std::runtime_error("Unsupported timing fixture kind");
    require(ret==e.at("ret").number(),"ARM timing return differs");
    require(s.game.random.used()==std::size_t(e.at("rand_used").number()),"ARM timing RNG use differs");
    require(hooks.size()==e.at("hooks").array.size(),"ARM timing hook count differs");
    for(unsigned i=0;i<hooks.size();++i) require(hooks[i]==e.at("hooks").at(i).string(),"ARM timing hook order differs");
    for(const auto& [slot,changes]:e.at("actors").object) {
        battle_test::unruns(expected.battle.actor(unsigned(std::stoul(slot))),changes.at("b"));
        require(changes.at("member").type=='n' || changes.at("member").array.empty(),"Unexpected timing member delta");
    }
    for(const auto& [key,value]:e.at("bcx").object) expected.setScalar(key,std::uint32_t(value.number()));
    require(e.at("bc").at(0).number()==s.battle.view().u32(0x7df0) &&
        e.at("bc").at(1).number()==s.battle.view().i32(0x7db8) &&
        e.at("bc").at(2).number()==s.battle.view().i32(0x6ce8),"ARM timing BC output differs");
    require(s.battle.words==expected.battle.words,"Complete ARM BattleClass/actor image differs");
    require(s.actorMembers.size()==expected.actorMembers.size(),"ARM timing member ownership changed");
    for(const auto& [id,m]:s.actorMembers) require(m.words==expected.actorMembers.at(id).words,"Timing mutated persistent member");
    require(battle_test::same(battle_test::encode(s,c.at("state")),battle_test::encode(expected,c.at("state"))),"Timing mutated unrelated routine ownership");
    require(e.at("queues").type=='n' && e.at("extra").object.empty(),"Unexpected timing queue/external delta");
    require(battle_test::same(e.at("targets"),battle_test::pointerList(s,0x7f10,s.battle.view().u32(0x7f08))) &&
        battle_test::same(e.at("cur_targets"),battle_test::pointerList(s,0x7ea0,s.battle.view().u32(0x7e9c))),"ARM timing target ownership differs");
    for(const auto& [slot,who]:e.at("hit_by").object)
        require(battle_test::same(who,battle_test::slotNode(battleActorSlot(s.battle.actor(unsigned(std::stoul(slot))).u64(0x4f0)))),"ARM timing last-attacker ownership differs");
    require(e.at("loot").at(0).number()==s.battle.view().i32(0x7e04) && e.at("loot").at(1).number()==s.battle.view().i32(0x7e08),"ARM timing changed loot");
}
}
