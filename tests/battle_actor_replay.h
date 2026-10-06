#pragma once
#include "battle_state_replay.h"
#include "battle_actors.h"
namespace actor_test {
using namespace seraph;
using oracle::Node;
inline bool supports(const std::string& family) {return family=="cparam" || family=="weapon";}
inline void replay(const Node& c) {
    auto s=battle_test::decode(c.at("state"));const auto& meta=c.at("args");
    const auto slot=unsigned(meta.at("a").number());auto actor=s.battle.actor(slot);
    const auto found=s.actorMembers.find(int(slot));const MemberStatusImage* member=found==s.actorMembers.end()?nullptr:&found->second;
    std::int32_t result=0;
    if(c.at("case").string()=="cparam") result=battleCharacterParam(s.battle,actor,int(meta.at("idx").number()),int(meta.at("k").number()));
    else if(c.at("case").string()=="weapon") setBattleUseWeaponParam(actor,member,s.game,int(meta.at("hand").number()));
    else throw std::runtime_error("Unsupported actor routine");
    const auto& e=c.at("expect");
    battle_test::require(result==e.at("ret").number(),"Actor routine ARM return differs");
    battle_test::require(s.game.random.used()==std::size_t(e.at("rand_used").number()),"Actor routine ARM RNG count differs");
    battle_test::require(e.at("hooks").array.empty(),"Unexpected isolated actor hook");
    // FFOracle's routine result carries changed-byte runs and preserves the input.
    auto expected=battle_test::decode(c.at("state"));
    for(const auto& [key,changes]:e.at("actors").object) {
        auto v=expected.battle.actor(unsigned(std::stoul(key)));
        for(const auto& run:changes.at("b").array) v.copy(std::size_t(run.at(0).number()),battle_test::hex(run.at(1).string()));
        battle_test::require(changes.at("member").type=='n' || changes.at("member").array.empty(),"Unexpected ARM member delta");
    }
    battle_test::require(s.battle.words==expected.battle.words,"Complete ARM actor/BattleClass image differs");
    battle_test::require(s.actorMembers.size()==expected.actorMembers.size(),"ARM member ownership changed");
    for(const auto& [id,m]:s.actorMembers) battle_test::require(m.words==expected.actorMembers.at(id).words,"Actor routine changed persistent member");
    for(const auto& key:{"bcx","bcw","scene","extra"}) if(e.object.count(key)) battle_test::require(e.at(key).object.empty(),"Unexpected ARM external-state delta");
    battle_test::require(e.at("queues").type=='n',"Unexpected ARM queue delta");
}
}
