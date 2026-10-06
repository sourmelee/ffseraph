#include "battle_actor_replay.h"
#include "field_story.h"
#include <iostream>
using namespace seraph;
using oracle::Node;
using battle_test::require;
namespace {
template<class Image> void image(Image& out,const Node& n) {out.view().copy(0,battle_test::hex(n.string()));}
void model(const Node& c) {
    const auto& kind=c.at("kind").string();
    if(kind=="scene_prefix") {
        BattleState b;image(b,c.at("battle"));initBattleSceneActorPrefix(b,3,unsigned(c.at("party_slots").number()));
        require(battle_test::hex(b.view().bytes())==c.at("expect").string(),"Complete source-composed SceneInit prefix differs");return;
    }
    BattleImage<0x840> actor;image(actor,c.at("actor"));auto a=actor.view();MemberStatusImage member;BattlePersistentState game;BattleState battle;
    if(c.object.count("member")) image(member,c.at("member"));
    if(c.object.count("items")) for(const auto& [key,value]:c.at("items").object) image(game.items[std::stoi(key)],value);
    if(kind=="init") initBattleActor(a);
    else if(kind=="member") setBattleMemberStatus(a,member,int(c.at("id").number()));
    else if(kind=="hands") setBattleEquipmentParam(a,&member,game,{int(c.at("hands").at(0).number()),int(c.at("hands").at(1).number())});
    else if(kind=="enemy") {
        BattleMonsterImage monster;image(monster,c.at("monster"));std::vector<std::uint32_t> rand;
        for(const auto& n:c.at("rand").array) rand.push_back(std::uint32_t(n.number()));game.random.inject(rand);
        setBattleEnemyNumbers(a,monster,int(c.at("id").number()),game.random);
        require(game.random.used()==std::size_t(c.at("rand_used").number()),"Enemy speed RNG draws differ");
    } else if(kind=="player") {
        battle.view().put32(0x7de0,c.at("time_unit").number());battle.view().put32(0x7e8c,c.at("atb_base").number());
        setBattlePlayerNumbers(a,member,int(c.at("id").number()));
        // Same isolated callees as derive.player_to_btlact: no model/menu changes.
        const auto& hooks=c.at("hooks").array;
        require(hooks.size()==3 && hooks[0].at(0).string()=="SetBtlPlayerAbility" && hooks[1].at(0).string()=="SetBtlPlayerModel" && hooks[2].at(0).string()=="SetStatusPal","Isolated player service order differs");
        finishBattlePlayerNumbers(a,member,battle,game);
    } else if(kind=="params") {
        for(unsigned side=0;side<2;++side) for(unsigned k=0;k<6;++k) battle.view().put32(0x11c+24*side+4*k,c.at("side").at(side).at(k).number());
        const auto before=actor.words;
        for(const auto& p:c.at("params").array) require(battleCharacterParam(battle,a,int(p.at(0).number()),int(p.at(1).number()))==p.at(2).number(),"Frozen boosted/side stat projection differs");
        require(actor.words==before,"Character parameter query mutated actor");return;
    } else throw std::runtime_error("Unknown frozen actor model projection");
    if(kind=="member" || kind=="player") {require(a.u64(8)==std::uint64_t(c.at("id").number())+1,"Portable persistent member handle differs");a.put64(8,0);}
    const auto got=battle_test::hex(a.bytes());const auto want=c.at("expect").string();
    if(got!=want) {const auto at=std::mismatch(got.begin(),got.end(),want.begin()).first-got.begin();throw std::runtime_error(kind+" complete image differs at byte "+std::to_string(at/2));}
}
void guardsAndRetail(const std::filesystem::path& root) {
    FieldStoryRuntime story(root);const auto* member=&story.battlePersistent.members.at(0);const auto before=member->words;
    BattleState b;auto a=b.actor(0);initBattleActor(a);setBattlePlayerNumbers(a,*member,0);finishBattlePlayerNumbers(a,*member,b,story.battlePersistent);
    require(member->words==before && a.u64(8)==1 && a.u8(0)==1 && a.i32(0x10)==0 && a.i32(0x14)==0,"Retail actor lost real Sol record association");
    require(a.i32(0x28)==3 && a.i32(0x2c)==71 && a.i32(0x30)==71 && a.i32(0x34)==21 && a.i32(0x38)==21 && a.i32(0x4c)==12 && a.i32(0x54)==100,"Retail Sol actor values differ");
    require(a.i32(0x160)==1 && a.i32(0x164)==20 && a.i32(0x168)==0 && a.i32(0x16c)==story.battlePersistent.items.at(20).view().u8(0x10) && a.u8(0x15c)==0,"Retail Sol hand identity differs");
    const auto solHandType=a.i32(0x16c);
    auto enemy=b.actor(5);initBattleActor(enemy);story.battlePersistent.random.inject({0xffffffff});
    setBattleEnemyNumbers(enemy,story.battlePersistent.monsters.at(48),48,story.battlePersistent.random);
    require(enemy.i32(0x28)==2 && enemy.i32(0x30)==43 && enemy.i32(0x34)==5 && enemy.i32(0x14)==1 && enemy.i32(0x10)==48,"Retail formation enemy48 derivation differs");
    bool stopped=false;try {setBattleEquipmentParam(a,member,story.battlePersistent,{-1,0});} catch(const Unsupported&) {stopped=true;}
    require(stopped,"Out-of-table hand item was silently synthesized");
    const auto words=b.words;stopped=false;try {initBattleSceneActorPrefix(b,3,6);} catch(const Unsupported&) {stopped=true;}
    require(stopped && b.words==words,"Invalid scene party count mutated battle owner");
    std::cout<<"RETAIL numeric Sol/member0 level3 HP71 MP21 ATK12 hand20/type"<<solHandType<<"; enemy48 level2 HP43 MP5; not live InitBtl completion\n";
}
}
int main(int argc,char** argv) {
    try {
        require(argc==4,"Expected frozen original vectors, model projections and retail assets");unsigned arm=0,projections=0;
        const auto doc=oracle::load(std::filesystem::path(argv[1])/"battle_oracle_vectors.fov").at("document");
        for(const auto& c:doc.at("cases").array) if(actor_test::supports(c.at("case").string())) {actor_test::replay(c);++arm;}
        const auto modelDoc=oracle::load(argv[2]);require(modelDoc.at("authority").string()=="35d1207868f7ef3b072d0d529b5b08a56b4bdb96","Actor model authority changed");
        for(const auto& c:modelDoc.at("cases").array) {model(c);++projections;}
        guardsAndRetail(argv[3]);
        std::cout<<arm<<" existing original ARM actor records; "<<projections<<" frozen model/source projections; 1 grouped retail/guard case, 0 failures\n";return 0;
    } catch(const std::exception& e) {std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
