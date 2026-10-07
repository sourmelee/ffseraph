#pragma once
#include "battle_state_replay.h"
#include "battle_screen.h"

namespace screen_test {
using namespace seraph;
using battle_test::require;
using oracle::Node;
inline bool supports(const std::string& kind) {
    return kind=="shake" || kind=="scrfx" || kind=="bgexec";
}
inline void replay(const Node& c) {
    const auto& shape=c.at("state");auto s=battle_test::decode(shape),expected=battle_test::decode(shape);
    const auto& e=c.at("expect");const auto kind=c.at("case").string();
    if(kind=="shake") battleShakeExec(s.battle,unsigned(c.at("args").at("base").number()),s.game.random);
    else if(kind=="scrfx") battleScreenEffectExec(s.battle,unsigned(c.at("args").at("base").number()));
    else if(kind=="bgexec") battleBackgroundExec(s.battle,s.game.random);
    else throw std::runtime_error("Unsupported screen fixture kind");
    require(e.at("ret").number()==0,"ARM screen return differs");
    require(s.game.random.used()==std::size_t(e.at("rand_used").number()),"ARM screen RNG use differs");
    // All reached callees are native in these isolated original routines; the
    // fixtures therefore expect no stubbed presentation hook or hook arguments.
    require(e.at("hooks").array.empty(),"Unexpected ARM screen presentation hook");
    if(e.object.count("hook_args")) require(e.at("hook_args").array.empty(),"Unexpected ARM screen hook operands");
    for(const auto& [slot,changes]:e.at("actors").object) {
        battle_test::unruns(expected.battle.actor(unsigned(std::stoul(slot))),changes.at("b"));
        require(changes.at("member").type=='n' || changes.at("member").array.empty(),"Unexpected screen member delta");
    }
    for(const auto& [key,value]:e.at("bcx").object) expected.setScalar(key,std::uint32_t(value.number()));
    for(const auto& [key,value]:e.at("bcw").object)
        expected.battle.view().put32(std::stoul(key,nullptr,16),std::uint32_t(value.number()));
    require(e.at("bc").at(0).number()==s.battle.view().u32(0x7df0) &&
        e.at("bc").at(1).number()==s.battle.view().i32(0x7db8) &&
        e.at("bc").at(2).number()==s.battle.view().i32(0x6ce8),"ARM screen BC output differs");
    require(s.battle.words==expected.battle.words,"Complete ARM screen BattleClass/actor image differs");
    require(s.actorMembers.size()==expected.actorMembers.size(),"Screen member ownership changed");
    for(const auto& [id,m]:s.actorMembers) require(m.words==expected.actorMembers.at(id).words,"Screen mutated persistent member");
    require(battle_test::same(battle_test::encode(s,shape),battle_test::encode(expected,shape)),"Screen mutated unrelated routine ownership");
    require(e.at("queues").type=='n' && e.at("extra").object.empty(),"Unexpected screen queue/external delta");
    require(battle_test::same(e.at("targets"),battle_test::pointerList(s,0x7f10,s.battle.view().u32(0x7f08))) &&
        battle_test::same(e.at("cur_targets"),battle_test::pointerList(s,0x7ea0,s.battle.view().u32(0x7e9c))),"ARM screen target ownership differs");
    for(const auto& [slot,who]:e.at("hit_by").object)
        require(battle_test::same(who,battle_test::slotNode(battleActorSlot(s.battle.actor(unsigned(std::stoul(slot))).u64(0x4f0)))),"ARM screen last-attacker ownership differs");
    require(e.at("loot").at(0).number()==s.battle.view().i32(0x7e04) && e.at("loot").at(1).number()==s.battle.view().i32(0x7e08),"Screen changed loot");
}
}
