#pragma once
#include "battle_state_replay.h"
#include "battle_commands.h"
namespace command_test {
using namespace seraph;
using oracle::Node;
inline bool supports(const std::string& family) {return family=="btlability";}
inline void replay(const Node& c) {
    const auto& input=c.at("state");const auto& expect=c.at("expect");
    BattlePersistentState game;
    for(int id=0;id<input.at("member_count").number();++id) game.members[id];
    for(const auto& [key,runs]:input.at("members").object) battle_test::unruns(game.members[std::stoi(key)].view(),runs);
    const auto beforeMembers=game.members;
    std::vector<PassiveRecord> defs(std::size_t(input.at("ability_count").number()));
    for(const auto& [key,runs]:input.at("abilities").object) {
        BattleImage<0x30> image;battle_test::unruns(image.view(),runs);const auto v=image.view();auto& d=defs.at(std::stoul(key)).body;
        d[4]=v.u8(0x14);d[5]=v.u8(0x15);d[6]=v.u8(0x16);d[17]=v.u8(0x24);
    }
    game.bagSide=unsigned(input.at("bag_side").number());
    for(const auto& [key,bits]:input.at("bag_abilities").object) {
        const auto raw=battle_test::hex(bits.string());auto& target=game.sharedAbilities.at(std::stoul(key));
        battle_test::require(raw.data.size()==target.size(),"Shared ability owner size");std::copy(raw.data.begin(),raw.data.end(),target.begin());
    }
    std::vector<std::uint32_t> rng;for(const auto& word:input.at("rand").array) rng.push_back(std::uint32_t(word.number()));game.random.inject(rng);
    const auto& pool=input.at("pool").array;
    if(!pool.empty()) game.selectAbilityCount=int(pool[0].number());
    for(unsigned i=1;i<pool.size();++i) game.selectAbilities.at(i-1)=int(pool[i].number());
    auto expectedGame=game;const auto& expectedPool=expect.at("pool").array;
    expectedGame.selectAbilityCount=expectedPool.empty()?0:int(expectedPool[0].number());expectedGame.selectAbilities.fill(0);
    for(unsigned i=1;i<expectedPool.size();++i) expectedGame.selectAbilities.at(i-1)=int(expectedPool[i].number());
    BattleImage<BattleState::actorSize> actor;battle_test::unruns(actor.view(),input.at("actor"));auto expectedActor=actor;
    battle_test::unruns(expectedActor.view(),expect.at("actor"));
    setBattlePlayerAbility(game,defs,actor.view());
    battle_test::require(actor.words==expectedActor.words,"Complete ARM command actor image differs");
    battle_test::require(game.selectAbilityCount==expectedGame.selectAbilityCount && game.selectAbilities==expectedGame.selectAbilities,"Complete ARM scratch pool/count differs");
    battle_test::require(game.random.used()==std::size_t(expect.at("rand_used").number()),"ARM Memorandom RNG consumption differs");
    battle_test::require(expect.at("ret").number()==0 && expect.at("hooks").array.empty(),"Unexpected ARM command return/hook");
    battle_test::require(battle_test::same(input.at("menu"),expect.at("menu")),"Unimplemented menu mutation in ability fixture");
    battle_test::require(battle_test::same(input.at("memory"),expect.at("memory")),"Unimplemented Memory mutation in ability fixture");
    battle_test::require(expect.at("list").type=='n',"Unexpected command sublist output");
    for(const auto& [key,delta]:expect.at("members").object) battle_test::unruns(expectedGame.members.at(std::stoi(key)).view(),delta);
    for(const auto& [id,m]:game.members) battle_test::require(m.words==beforeMembers.at(id).words && m.words==expectedGame.members.at(id).words,"ARM command changed persistent member image");
}
}
