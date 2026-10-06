#include "battle_init.h"
#include "battle_actors.h"
#include "battle_tables.h"
#include "field_name.h"
#include "battle_command_replay.h"
#include <fstream>
#include <iostream>
#include <random>

using namespace seraph;
namespace {
void require(bool ok,const char* why) {if(!ok) throw std::runtime_error(why);}
void prefixes(const std::filesystem::path& source) {
    std::ifstream input(source);std::string magic;std::getline(input,magic);
    require(magic=="SERAPH_BATTLE_INIT_SOURCE_V1","InitBtl source format");
    struct Store {unsigned at,size;std::uint64_t value;};std::vector<Store> stores;Store row;
    while(input>>std::hex>>row.at>>std::dec>>row.size>>std::hex>>row.value) stores.push_back(row);
    require(input.eof() && stores.size()==21,"Original InitBtl direct-store inventory");
    std::mt19937 rng(20261006);BattlePersistentState g;
    for(unsigned setting=0;setting<6;++setting) {
        BattleState actual;for(auto& word:actual.words) word=rng();auto expected=actual;auto v=expected.view();
        for(const auto& s:stores) for(unsigned i=0;i<s.size;++i) v.put8(s.at+i,s.value>>(8*i));
        for(unsigned slot=0;slot<13;++slot) initBattleActor(expected.actor(slot)); // Previously verified actor leaf.
        static constexpr std::array<int,6> speed{60,76,90,100,112,124},message{16,24,32,40,48,56};
        v.put32(0x7de0,speed[setting]);v.put32(0x7de4,message[5-setting]);
        g.configBattleSpeed=int(setting);g.configMessageSpeed=int(5-setting);initBattleWorkPrefix(actual,g);
        require(actual.words==expected.words,"Complete BC prefix image differs from extracted source stores/tables");
        require(!actual.actor(0).u8(0),"Work prefix created an actor");
        actual.view().put32(0x7dfc,91);initBattlePartyPrefix(actual,5);
        require(!actual.view().u32(0x7dfc) && actual.actor(3).u32(4)==expected.actor(3).u32(4),"Party reset changed slot identity");
    }
    std::cout<<"6 complete-image InitBtl source/timing comparisons; 21 extracted stores; actor leaf reused; not whole ARM InitBtl\n";
}
void abilityEdges() {
    BattlePersistentState g;auto& member=g.members[2];member.view().put8(0x30,2);
    std::vector<PassiveRecord> defs(140);
    for(int id:{3,4,5,127,128}) {defs[id].body[6]=1;auto v=member.view();if(id<128) v.put8(0x9c+id/8,v.u8(0x9c+id/8)|(1U<<(id&7)));}
    defs[3].body[4]=defs[4].body[4]=1;defs[3].body[5]=1;defs[4].body[5]=2;defs[4].body[6]=0;
    defs[5].body[17]=4;g.bagSide=1;g.sharedAbilities[1][0]|=1U<<6;defs[6].body[6]=9;
    require(createMemberSelectAbilityList(g,defs,member,true)==3 && g.selectAbilities[0]==4 && g.selectAbilities[1]==6 && g.selectAbilities[2]==127,"Original replacement-before-command filter/hidden/id128/shared side differs");
    // Draw two abilities, retrying the consumed cell, then rebuild from cache.
    defs.assign(8,{});defs[3].body[6]=defs[4].body[6]=12;
    member.view().put8(0x9c,24);g.sharedAbilities={};g.random.inject({0,0,1});
    BattleImage<BattleState::actorSize> actor;auto a=actor.view();a.put32(0x10,2);a.put32(0xc0,0x40000000);
    setBattlePlayerAbility(g,defs,a);
    require(g.random.used()==3 && a.i32(0x3f4)==2 && a.i32(0x3f8)==3 && a.i32(0x3fc)==4 && a.i32(0x2b0)==2 && a.i32(0x2b4)==12 && a.i32(0x2b8)==12 && a.i32(0x2bc)==3 && a.i32(0x2c0)==4,"Memorandom retry/duplicates/count differs");
    const auto before=actor.words;const auto pool=g.selectAbilities;setBattlePlayerAbility(g,defs,a);
    require(actor.words==before && g.random.used()==3 && g.selectAbilities==pool,"Cached Memorandom rerolled or rebuilt scratch list");
    member.view().put16(0x412,3);member.view().put16(0x414,1);member.view().put16(0x416,1);member.view().put16(0x418,2);member.view().put32(0xac,2);a.put32(0xc0,0);
    setBattlePlayerAbility(g,defs,a);require(a.i32(0x2b0)==3 && !a.u8(0x3b5) && a.u8(0x3b6),"Duplicate command uses last slot seal state");
}
void actualMember(const std::filesystem::path& root) {
    const auto boot=Bytes::load(root/"boot_data.dat");const auto tables=battleMemberTables(boot);
    BattlePersistentState game;loadBattleTables(game,boot);
    const auto start=startingData(Bytes::load(root/"chara_set.dat"));const auto scenario=scenarioStarts(boot).at(0);
    initializeNewGameMembers(game,tables,start,scenario,fieldMemberNames(Bytes::load(root/"system_message.msd"),1));
    auto& sol=game.members.at(0);const auto* owner=&sol;const auto original=sol.words;
    sol.view().put32(0x118,23);sol.view().put32(0x11c,7);
    FieldEffects effects([](int,int)->std::shared_ptr<const EffectData>{return {};},[](int,int){return std::vector<std::array<int,2>>{};});
    BattleState battle;for(unsigned slot=0;slot<13;++slot) {initBattleActor(battle.actor(slot));battle.actor(slot).put32(4,slot);}
    initBattleWorkPrefix(battle,game);initBattlePartyPrefix(battle,5);
    const auto object=setBattlePlayerBeforeModel(battle,3,0,0,5,game,tables,effects);const auto a=battle.actor(3);
    require(object==31 && effects.objectPool.used==std::vector<int>{31} && a.u64(0x648)==32,"Real object pool provenance");
    require(&game.members.at(0)==owner && a.i32(4)==3 && a.i32(0x640)==206 && !battle.actor(0).u8(0),"Party hole compacted or persistent owner replaced");
    require(a.i32(0x30)==23 && a.i32(0x38)==7 && a.i32(0x4c)==12 && a.i32(0x2b0)==4 && a.i32(0x2b4)==1,"Real refreshed Sol stats/vitals/commands differ");
    require(!a.u8(0x628) && !a.u8(0x834) && a.i32(0x164)==-1 && !battle.view().u32(0x7dfc),"Model/equipment tail/count falsely completed");
    sol.view().put32(0x118,71);sol.view().put32(0x11c,21);require(sol.words==original,"Battle refresh mutated unrelated persistent member bytes");
    require(game.random.used()==0,"Normal party derivation consumed RNG");
    const auto unchanged=battle.words;require(setBattlePlayerBeforeModel(battle,1,-1,0,5,game,tables,effects)==-1 && battle.words==unchanged && effects.objectPool.used.size()==1,"Negative member allocated an object");
}
}
int main(int argc,char** argv) {
    try {
        if(argc!=4) throw std::runtime_error("Expected frozen command fixture, source projection and retail root");
        unsigned count=0;const auto package=oracle::load(argv[1]);
        for(const auto& c:package.at("document").at("cases").array) if(command_test::supports(c.at("case").string())) {command_test::replay(c);++count;}
        require(count==30,"Pinned ARM ability inventory changed");
        prefixes(argv[2]);abilityEdges();actualMember(argv[3]);
        std::cout<<count<<" complete ARM btlability actors/pools/RNG/member images; 2 grouped edge/retail contracts, 0 failures\n";return 0;
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
