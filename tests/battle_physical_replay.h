#pragma once
#include "battle_state_replay.h"
#include "battle_physical.h"
namespace physical_test {
using namespace seraph;
using battle_test::require;
inline bool supports(const std::string& f) {
    return f=="elem" || f=="race" || f=="rev" || f=="rangeback" || f=="hit" || f=="crit" ||
        f=="pdmg" || f=="swing" || f=="addst" || f=="addhp" || f=="addmp" || f=="div";
}
inline void bindMembers(battle_test::RoutineState& s) {
    for(const auto& [slot,m]:s.actorMembers) {s.game.members.emplace(slot,m);s.battle.actor(unsigned(slot)).put64(8,std::uint64_t(slot)+1);}
}
inline void replay(const oracle::Node& c) {
    const auto& shape=c.at("state");auto s=battle_test::decode(shape),e=battle_test::decode(shape);
    bindMembers(s);bindMembers(e);
    const auto& args=c.at("args");const auto kind=c.at("case").string();const auto& want=c.at("expect");
    const auto a=unsigned(args.at("a").number()),t=unsigned(args.at("t").number());
    const auto n=[&](const char* k){return std::int32_t(args.at(k).number());};
    const auto boolean=[&](const char* k){return args.at(k).type=='t';};
    std::int32_t result=0;
    if(kind=="elem") result=calcBattleElementPoint(s.battle,t,std::uint32_t(n("elem")),boolean("phys"));
    else if(kind=="race") result=calcBattleRacePoint(s.battle.actor(t),std::uint32_t(n("mask")));
    else if(kind=="rev") result=calcBattleRevisionDamage(s.battle,s.game,a,n("dmg"),boolean("phys"));
    else if(kind=="rangeback") result=battleAttackRangeBack(s.battle,s.game,a);
    else if(kind=="hit") result=battlePhysicalAttackHit(s.battle,s.game,a,t);
    else if(kind=="crit") {
        BattlePhysicalServices service;service.isBothHand=[&](unsigned hand,int slot){return s.bothHand.count({int(hand),slot})!=0;};
        result=checkBattleCritical(s.battle,s.game,a,service);
    } else if(kind=="pdmg") result=calcBattlePhysicalAttackDamage(s.battle,s.game,a,t,n("pct"));
    else if(kind=="swing") setBattleNormalPhysicalAttack(s.battle,s.game,a,t,boolean("heal"));
    else if(kind=="addst") result=calcBattleAttackAddStatus(s.battle,s.game,a,t);
    else if(kind=="addhp") addBattleDamageHP(s.battle,t,n("v"));
    else if(kind=="addmp") addBattleDamageMP(s.battle,t,n("v"));
    else if(kind=="div") result=calcBattleTargetDivDamage(n("side"),n("dmg"),n("n"));
    else throw std::runtime_error("Unknown physical fixture");
    require(result==want.at("ret").number(),"Physical ARM return differs: got "+std::to_string(result)+" expected "+std::to_string(want.at("ret").number()));
    require(s.game.random.used()==std::size_t(want.at("rand_used").number()),"Physical ARM RNG count differs");
    require(want.at("hooks").array.empty(),"Unexpected physical ARM callee hook");
    for(const auto& [slot,changes]:want.at("actors").object) {
        battle_test::unruns(e.battle.actor(unsigned(std::stoul(slot))),changes.at("b"));
        require(changes.at("member").type=='n' || changes.at("member").array.empty(),"Unexpected physical member mutation");
    }
    require(want.at("bc").at(0).number()==s.battle.view().u32(0x7df0) &&
        want.at("bc").at(1).number()==s.battle.view().i32(0x7db8) &&
        want.at("bc").at(2).number()==s.battle.view().i32(0x6ce8),"Physical ARM BC output differs");
    if(s.battle.words!=e.battle.words) {
        const auto at=std::mismatch(s.battle.words.begin(),s.battle.words.end(),e.battle.words.begin()).first-s.battle.words.begin();
        throw std::runtime_error("Physical complete ARM image differs at byte "+std::to_string(at*4));
    }
    for(const auto& [id,m]:s.game.members) require(m.words==e.game.members.at(id).words,"Physical mutated member owner");
    require(battle_test::same(battle_test::encode(s,shape),battle_test::encode(e,shape)),"Physical mutated unrelated ownership");
    require(want.at("bcx").object.empty() && want.at("extra").object.empty() && want.at("queues").type=='n',"Unexpected physical external output");
    require(battle_test::same(want.at("targets"),battle_test::pointerList(s,0x7f10,s.battle.view().u32(0x7f08))) &&
        battle_test::same(want.at("cur_targets"),battle_test::pointerList(s,0x7ea0,s.battle.view().u32(0x7e9c))),"Physical target lists differ");
    for(const auto& [slot,who]:want.at("hit_by").object)
        require(battle_test::same(who,battle_test::slotNode(battleActorSlot(s.battle.actor(unsigned(std::stoul(slot))).u64(0x4f0)))),"Physical last-attacker owner differs");
    require(want.at("loot").at(0).number()==s.battle.view().i32(0x7e04) && want.at("loot").at(1).number()==s.battle.view().i32(0x7e08),"Physical changed loot");
}
}
