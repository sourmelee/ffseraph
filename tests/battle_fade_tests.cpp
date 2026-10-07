#include "battle_fade.h"
#include "battle_render.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include <random>

using namespace seraph;
namespace {
void require(bool ok,const char* why) {if(!ok) throw std::runtime_error(why);}
template<class F> void unsupported(F call) {
    try {call();}catch(const Unsupported&) {return;}
    throw std::runtime_error("Expected explicit fade/group boundary");
}
BattleState image() {
    BattleState b;std::mt19937 random(71);for(auto& word:b.words) word=random();
    for(unsigned slot=0;slot<13;++slot) b.actor(slot).put8(0,0);
    return b;
}
void actor(BattleState& b,unsigned slot,int side,int id=48,unsigned status=0,unsigned state=0) {
    auto a=b.actor(slot);a.put8(0,1);a.put32(4,slot);a.put32(0x14,side);a.put32(0x10,id);
    a.put32(0xb4,status);a.put32(0xb8,state);a.put64(0x648,slot+1);
    a.put32(0x63c,156);a.put32(0x640,140);a.put32(0xa0,9);
}
std::uint32_t gray(unsigned n) {
    return (n<<24)|(n<<16)|(n<<8)|std::min(n+128U,255U);
}
void callerFrame() {
    for(int current:{0,1,2,5}) for(int requested:{1,2,5}) for(unsigned counter:{0U,UINT32_MAX}) {
        auto b=image();auto v=b.view();v.put32(0x6de8,current);v.put32(0x6dec,requested);v.put32(0x7dbc,counter);
        auto expected=b;auto e=expected.view();if(current!=5) e.put32(0x7dbc,counter+1U);
        if(current!=requested) {e.put32(0x6de8,requested);e.put32(0x6df8,0);e.put64(0x6df0,0);}
        FieldBattleGame game;game.current=4;game.requested=4;game.returnMode=3;game.returnMap=300;
        game.requestFlag=2;game.encounterBusy=1;game.softReservation=std::array<int,2>{7,8};
        beginBattleSceneFrame(b,game);
        require(b.words==expected.words,"BattleScene caller adopted/reset/counted in the wrong order or changed unrelated BC bytes");
        require(game.softReservation==std::array<int,2>{0,0},"BattleScene caller must reserve soft keys0,0 before dispatch");
        require(game.current==4 && game.requested==4 && game.returnMode==3 && game.returnMap==300 &&
            game.requestFlag==2 && game.encounterBusy==1,"BattleScene caller changed unrelated field handover state");
    }
}
void fadeProgression() {
    auto b=image();auto v=b.view();v.put32(0x6de8,1);v.put32(0x6dec,1);v.put32(0x6df0,0);
    actor(b,0,0);actor(b,5,1);actor(b,7,2);
    std::array<BattlePlayerModel,13> models;BattleFadeWork work;
    for(unsigned slot:{0U,5U,7U}) {
        models[slot].baseColor=0x12345678;models[slot].presentation.color=0x01020304;
        models[slot].clock.phase=17;models[slot].clock.rate=2;models[slot].visible=false;
    }
    const auto calls0=models[0].calls,calls5=models[5].calls;
    auto expected=b;
    require(battleFadeWhiteAlpha(b)==255,"Fade start must retain full white overlay");
    for(unsigned frame=1;frame<=10;++frame) {
        expected.view().put32(0x6df0,frame);if(frame==10) expected.view().put32(0x6dec,2);
        stepBattleSceneFade(work,b,models);
        const unsigned n=frame<10?frame*255/10:255;
        require(b.words==expected.words && work.frames==frame,"Fade frame counter/request or complete-image preservation differs");
        require(models[0].presentation.color==0xffffffff && models[5].presentation.color==gray(n) &&
            models[7].presentation.color==gray(n),"Party-white versus nonparty gray/alpha source colors differ");
        for(unsigned slot:{0U,5U,7U}) require(models[slot].baseColor==0x12345678 && models[slot].clock.phase==17 &&
            models[slot].clock.rate==2 && !models[slot].visible,"Fade ticked/recolored base state or revealed a controller");
        require(models[0].calls==calls0 && models[5].calls==calls5,"Fade dispatched an animation/model service");
        require(battleFadeWhiteAlpha(b)==(10-frame)*255/10,"Source white overlay alpha after fade frame differs");
        require(!work.mainPending && !work.groupPreparations,"Fade prematurely entered BattleMain or prepared groups");
    }
    require(b.view().i32(0x6de8)==1 && b.view().i32(0x6dec)==2,"Tenth fade frame must request Main while retaining current Fade");
}
void fadeGates() {
    auto b=image();b.view().put32(0x6de8,1);b.view().put32(0x6dec,1);b.view().put32(0x6df0,0);
    actor(b,0,0);actor(b,1,0);b.actor(1).put8(0,0);
    actor(b,5,1);b.actor(5).put64(0x648,0);
    actor(b,6,1,48,192); // Fade observes presence/object, not alive/Stone status.
    std::array<BattlePlayerModel,13> models;BattleFadeWork work;
    for(auto& model:models) model.presentation.color=0x10203040;
    stepBattleSceneFade(work,b,models);
    require(models[0].presentation.color==0xffffffff && models[6].presentation.color==gray(25) &&
        models[1].presentation.color==0x10203040 && models[5].presentation.color==0x10203040,
        "Fade presence/nonnull-object gate incorrectly used status, slot or visibility");
    for(unsigned slot:{2U,3U,4U,7U,8U,9U,10U,11U,12U}) require(models[slot].presentation.color==0x10203040,
        "Fade colored an absent actor");
    for(int state:{0,2,3,5}) {
        auto other=b;other.view().put32(0x6de8,state);
        require(battleFadeWhiteAlpha(other)==0,"Fade overlay helper must not draw outside state1");
        const auto before=other.words;const auto color=models[0].presentation.color;const auto frames=work.frames;
        unsupported([&] {stepBattleSceneFade(work,other,models);});
        require(other.words==before && models[0].presentation.color==color && work.frames==frames,
            "Unsupported scene dispatch partially mutated fade work");
    }
    for(int timer:{0,1,9,10}) {
        b.view().put32(0x6df0,timer);
        require(battleFadeWhiteAlpha(b)==unsigned(std::max(0,std::min(255,(10-timer)*255/10))),
            "White overlay clamps after source integer division");
    }
    for(int timer:{-1,10,INT32_MAX}) {
        b.view().put32(0x6df0,timer);const auto before=b.words;
        const auto color=models[0].presentation.color;const auto frames=work.frames;
        unsupported([&] {stepBattleSceneFade(work,b,models);});
        require(b.words==before && models[0].presentation.color==color && work.frames==frames,
            "Unsupported startup fade counter mutated scene/cache work");
    }
    for(int timer:{-1,11}) {b.view().put32(0x6df0,timer);unsupported([&] {battleFadeWhiteAlpha(b);});}
    BattlePlayerModel staticModel;staticModel.textures={19};staticModel.presentation.color=0xff8040c8U;
    staticModel.baseColor=0x01020304;staticModel.clock.phase=17;
    auto commands=battleModelDraw(staticModel,{156,140});
    require(commands.size()==1 && commands[0].color==0xff8040c8U && staticModel.baseColor==0x01020304 &&
        staticModel.clock.phase==17,"Static drawing must read cached color without updating base color/clock");
    BattlePlayerModel animated;animated.singleImage=false;animated.textures={14};
    animated.presentation.color=0xff8040c8U;animated.baseColor=0x01020304;
    auto data=std::make_shared<BattleAnimation>();animated.data=data;
    data->frames={{0,0,0,32,48}};data->sequences={{{{1,{{0,0,0,0,0x804020ffU,0}}}}, {}}};
    commands=battleModelDraw(animated,{400,80});
    require(commands.size()==1 && commands[0].color==0x802008c8U && animated.clock.phase==0 &&
        animated.baseColor==0x01020304 && animated.presentation.color==0xff8040c8U,
        "Animated sprite tint must multiply cached RGBA per channel with integer division");
}
void groupRoster() {
    auto b=image();actor(b,0,0,1);
    actor(b,5,1,48);actor(b,6,1,12);actor(b,7,1,48);
    actor(b,8,1,99,0,0x10000);actor(b,9,1,14,0,0x10000);
    actor(b,10,1,16,64);actor(b,11,1,17,128);actor(b,12,1,18);b.actor(12).put8(0,0);
    auto expected=b;
    for(unsigned i=0;i<5;++i) {expected.view().put32(0x816c+i*8,UINT32_MAX);expected.view().put32(0x8170+i*8,0);}
    expected.view().put32(0x816c,48);expected.view().put32(0x8170,2);
    expected.view().put32(0x8174,12);expected.view().put32(0x8178,1);
    expected.view().put32(0x817c,223);expected.view().put32(0x8180,2);
    for(unsigned slot:{5U,6U,7U,8U,9U}) expected.actor(slot).put32(0xa0,0);
    std::vector<unsigned> reads;
    prepareBattleEnemyGroups(b,[&](unsigned slot) {reads.push_back(slot);return std::array<float,2>{32,48};});
    require(b.words==expected.words,"Normal repeated ids/special group/dead/Stone/absent roster or table reset differs");
    require(reads==std::vector<unsigned>{5,6,7,8,9},"Group preparation did not CheckEnemyPosition before grouping live enemies");
    auto empty=image();const auto before=empty;auto emptyExpected=before;
    for(unsigned i=0;i<5;++i) {emptyExpected.view().put32(0x816c+i*8,UINT32_MAX);emptyExpected.view().put32(0x8170+i*8,0);}
    prepareBattleEnemyGroups(empty,{});require(empty.words==emptyExpected.words,"Empty roster did not clear precisely five group pairs");
}
void groupAliasAndPreflight() {
    auto b=image();for(unsigned slot=5;slot<13;++slot) actor(b,slot,1,int(slot)+100,0,slot==12?0x10000:0);
    auto expected=b;
    for(unsigned i=0;i<5;++i) {expected.view().put32(0x816c+i*8,int(i)+105);expected.view().put32(0x8170+i*8,1);}
    // Five ordinary group ids fill the table; further ordinary ids are dropped.
    // The special entry is still written at index5, aliasing later BC words.
    expected.view().put32(0x8194,223);expected.view().put32(0x8198,1);
    for(unsigned slot=5;slot<13;++slot) expected.actor(slot).put32(0xa0,0);
    prepareBattleEnemyGroups(b,[](unsigned) {return std::array<float,2>{32,48};});
    require(b.words==expected.words,"Sixth special group must preserve the original8194/8198 alias and drop excess normal ids");
    auto separate=image();actor(separate,5,1,223);actor(separate,6,1,3,0,0x10000);
    prepareBattleEnemyGroups(separate,[](unsigned) {return std::array<float,2>{32,48};});
    require(separate.view().i32(0x816c)==223 && separate.view().i32(0x8170)==1 &&
        separate.view().i32(0x8174)==223 && separate.view().i32(0x8178)==1,
        "A normal monster223 must not merge with the separately appended special group");
    auto negative=image();actor(negative,5,1,-1);actor(negative,6,1,99,0,0x10000);
    prepareBattleEnemyGroups(negative,[](unsigned) {return std::array<float,2>{32,48};});
    require(negative.view().i32(0x816c)==223 && negative.view().i32(0x8170)==1 &&
        negative.view().i32(0x8174)==-1 && !negative.view().i32(0x8178),
        "Signed id-1 matches the empty sentinel before allocation; special must overwrite index0");
    auto bad=image();actor(bad,5,1);actor(bad,6,1);const auto retained=bad.words;
    unsupported([&] {prepareBattleEnemyGroups(bad,{});});require(bad.words==retained,"Missing row geometry reset group tables before CheckEnemyPosition");
    unsupported([&] {prepareBattleEnemyGroups(bad,[](unsigned slot) {
        return std::array<float,2>{slot==6?std::numeric_limits<float>::infinity():32,48};
    });});
    require(bad.words==retained,"Second invalid row geometry partially reset rows or group tables");
    prepareBattleEnemyGroups(bad,[](unsigned) {return std::array<float,2>{32,48};});
    require(bad.view().i32(0x816c)==48 && bad.view().i32(0x8170)==2 &&
        bad.actor(5).i32(0xa0)==0 && bad.actor(6).i32(0xa0)==0,"Repaired row geometry could not perform original grouping");
}
}
int main() {
    try {
        callerFrame();fadeProgression();fadeGates();groupRoster();groupAliasAndPreflight();
        std::cout<<"5 grouped source/caller/fade/group/color contracts, 0 failures; no new ARM vectors\n";
        return 0;
    }catch(const std::exception& e) {std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
