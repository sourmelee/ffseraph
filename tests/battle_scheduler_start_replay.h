#pragma once
#include "battle_state_replay.h"
#include "battle_scheduler_start.h"

namespace scheduler_start_test {
using namespace seraph;
using battle_test::require;
using oracle::Node;

inline bool supports(const std::string& kind) {
    // The frame-driver family requires damage/action/script/phase handlers that
    // are not supplied by this startup milestone. Only its isolated query is
    // wholly native here; no caller or pending work is acknowledged to advance.
    return kind=="actwait";
}

inline void replay(const Node& c) {
    require(supports(c.at("case").string()),"Unsupported scheduler-start fixture kind");
    const auto& shape=c.at("state");
    auto s=battle_test::decode(shape),expected=battle_test::decode(shape);
    const auto& e=c.at("expect");
    const int ret=checkBattleActionWait(s.battle)?1:0;

    require(ret==e.at("ret").number(),"ARM action-wait return differs");
    require(s.game.random.used()==std::size_t(e.at("rand_used").number()),"ARM action-wait RNG use differs");
    // Original CheckActionWait is a direct image query. It has no presentation
    // callee or RNG service, and must not step actions or scripts while polling.
    require(e.at("hooks").array.empty(),"Unexpected ARM action-wait hook");
    if(e.object.count("hook_args"))
        require(e.at("hook_args").array.empty(),"Unexpected ARM action-wait hook operands");

    for(const auto& [slot,changes]:e.at("actors").object) {
        battle_test::unruns(expected.battle.actor(unsigned(std::stoul(slot))),changes.at("b"));
        require(changes.at("member").type=='n' || changes.at("member").array.empty(),"Unexpected action-wait member delta");
    }
    for(const auto& [key,value]:e.at("bcx").object)
        expected.setScalar(key,std::uint32_t(value.number()));
    if(e.object.count("bcw"))
        for(const auto& [key,value]:e.at("bcw").object)
            expected.battle.view().put32(std::stoul(key,nullptr,16),std::uint32_t(value.number()));

    require(e.at("bc").at(0).number()==s.battle.view().u32(0x7df0) &&
        e.at("bc").at(1).number()==s.battle.view().i32(0x7db8) &&
        e.at("bc").at(2).number()==s.battle.view().i32(0x6ce8),"ARM action-wait BC output differs");
    require(s.battle.words==expected.battle.words,"Complete ARM action-wait BattleClass/actor image differs");
    require(s.actorMembers.size()==expected.actorMembers.size(),"Action-wait member ownership changed");
    for(const auto& [id,member]:s.actorMembers)
        require(member.words==expected.actorMembers.at(id).words,"Action-wait mutated persistent member");
    require(battle_test::same(battle_test::encode(s,shape),battle_test::encode(expected,shape)),"Action-wait mutated unrelated routine ownership");
    require(e.at("queues").type=='n' && e.at("extra").object.empty(),"Unexpected action-wait queue/external delta");
    require(battle_test::same(e.at("targets"),battle_test::pointerList(s,0x7f10,s.battle.view().u32(0x7f08))) &&
        battle_test::same(e.at("cur_targets"),battle_test::pointerList(s,0x7ea0,s.battle.view().u32(0x7e9c))),"ARM action-wait target ownership differs");
    for(const auto& [slot,who]:e.at("hit_by").object)
        require(battle_test::same(who,battle_test::slotNode(battleActorSlot(s.battle.actor(unsigned(std::stoul(slot))).u64(0x4f0)))),"ARM action-wait last-attacker ownership differs");
    // Frozen vectors.py:260 uses stolen_gil/item (actor.py:693-694), not the
    // independent exp_total/gil_total words at7e04/7e08. Those reward totals are
    // still covered above by the complete BattleClass/ownership comparison.
    require(e.at("loot").at(0).number()==s.battle.view().i32(0x7e10) &&
        e.at("loot").at(1).number()==s.battle.view().i32(0x7e14),"Action-wait changed stolen loot");
}
}
