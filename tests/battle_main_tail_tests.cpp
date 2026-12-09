#include "battle_main_tail.h"
#include <algorithm>
#include <iostream>
#include <random>

using namespace seraph;
namespace {
void require(bool ok,const char* why) {if(!ok) throw std::runtime_error(why);}
template<class F> std::string unsupported(F call) {
    try {call();}catch(const Unsupported& e) {return e.what();}
    throw std::runtime_error("Expected explicit original Main-tail boundary");
}
FieldEffects effects() {
    return FieldEffects([](int,int)->std::shared_ptr<const EffectData> {return {};},
        [](int,int) {return std::vector<std::array<int,2>>{};});
}
struct Fixture {
    BattleState battle;
    FieldEffects manager{effects()};
    std::array<BattlePlayerModel,13> models;
    BattleInitWork party;
    BattleEnemyWork enemies;
    PaletteControllers palettes;
    BattleRandom random;
    BattleMainWork work;
    std::vector<std::string> records;
    Fixture() {
        std::mt19937 r(72);for(auto& word:battle.words) word=r();
        for(unsigned slot=0;slot<13;++slot) battle.actor(slot).put8(0,0);
        battle.view().put64(0x28,0);battle.view().put64(0x30,0);
        for(unsigned base:{0x50U,0x7cU,0xa8U}) for(unsigned i=0;i<11;++i) battle.view().put32(base+4*i,0);
        for(unsigned base:{0xe4U,0x100U}) for(unsigned i=0;i<7;++i) battle.view().put32(base+4*i,0);
        const int p=manager.objectPool.allocate(),e=manager.objectPool.allocate();
        require(p==31 && e==30,"Original tail allocator order");
        party.playerBeforeModel.emplace();auto& player=*party.playerBeforeModel;
        player.index=p;player.actorSlot=0;player.memberId=0;
        player.present=player.active=player.complete=true;
        enemies.objects[0].emplace();auto& enemy=*enemies.objects[0];
        enemy.index=e;enemy.actorSlot=5;enemy.enemyId=48;
        enemy.present=enemy.active=enemy.complete=true;
        for(unsigned slot:{0U,5U}) {
            auto a=battle.actor(slot);a.put8(0,1);a.put32(4,slot);a.put32(0x10,slot?48:0);a.put32(0x14,slot?1:0);
            a.put32(0xb4,0);a.put32(0xb8,0);a.put8(0x505,0);a.put8(0x83d,0);
            a.put64(0x648,std::uint64_t(slot?e:p)+1);
            auto& m=models[slot];m.placement.home=m.placement.current=slot?
                std::array<float,3>{156,140,0}:std::array<float,3>{400,80,0};
            m.placement.flip=slot?0:1;m.clock.phase=1;m.baseColor=0xff123456U;
            m.statusOffsetY=6;m.displayFlags=0x80000003U;m.visible=false;
            auto& o=manager.objects[slot?e:p];o.x=m.placement.current[0];o.y=m.placement.current[1];
        }
        player.executions=enemy.executions=1;
        enemies.templates[0].controllers[0].clock.phase=23;
        enemies.templates[0].controllers[1].clock.phase=29;
    }
    void finish() {
        finishBattleMainTail(work,battle,manager,models,party,enemies,palettes,random,
            [&](const char* text) {records.emplace_back(text);});
    }
};
const std::vector<std::string> tailOrder={
    "BattleMain.StatusDispExec","BattleMain.directEffects","BattleMain.AnmManager.Exec",
    "BattleMain.ObjManager.Exec","BattleMain.EfcEvent.Initialize","BattleMain.EfcEvent.Initialize",
    "BattleMain.EfcManager.Exec","BattleMain.ParticleManager.Exec","BattleMain.actorShake",
    "BattleMain.objectShakeOffsets","BattleMain.BtlBgExec","BattleMain.ScreenEffectC",
    "BattleMain.ScreenEffectB","BattleMain.PaletteExec","BattleMain.complete"
};
void statusDisplays() {
    for(int side:{0,1,2}) for(unsigned status:{0U,64U,128U,0x2000U})
        for(unsigned state:{0U,4U,0x400U,0x404U}) {
        Fixture f;auto a=f.battle.actor(0);a.put32(0x14,side);a.put32(0xb4,status);a.put32(0xb8,state);
        a.put32(0x1dc,0x81);f.models[0].placement.offset={3,4,5};
        const auto before=f.battle.words;
        const auto flags=(!(status&0xc0) && !(state&0x400) && side==0 && (state&4))?0x80000081U:0x80000000U;
        battleStatusDisplay(f.battle,f.models,f.manager);
        require(f.battle.words==before && f.models[0].statusOffsetY==0 && f.models[0].displayFlags==flags,
            "Status display clears/barrier OR/side/dead/Stone/suppression or full BC preservation differs");
        require(f.models[0].placement.offset==std::array<float,3>{3,4,5} && f.models[0].clock.phase==1 &&
            !f.models[0].visible,"Status display overwrote object shake offset, clock or visibility");
    }
    Fixture f;f.battle.actor(5).put32(0xb4,0x2000);f.battle.actor(5).put8(0x505,1);
    const auto before=f.battle.words;battleStatusDisplay(f.battle,f.models,f.manager);
    require(f.battle.words==before && f.models[5].statusOffsetY==0,"Enemy floating branch must assign zero without player sine/home mutation");
    f.models[2].statusOffsetY=7;f.models[2].displayFlags=15;
    battleStatusDisplay(f.battle,f.models,f.manager);
    require(f.models[2].statusOffsetY==7 && f.models[2].displayFlags==15,"Status display mutated an absent actor");
}
void statusPreflight() {
    for(unsigned kind=0;kind<2;++kind) {
        Fixture f;
        if(kind==0) f.battle.actor(5).put64(0x648,0);
        else {f.battle.actor(5).put32(0x14,0);f.battle.actor(5).put32(0xb4,0x2000);f.battle.actor(5).put8(0x505,1);}
        const auto before=f.battle.words;
        const auto why=unsupported([&] {battleStatusDisplay(f.battle,f.models,f.manager);});
        require(!why.empty() && f.battle.words==before && f.models[0].statusOffsetY==6 && f.models[5].statusOffsetY==6 &&
            f.models[0].displayFlags==0x80000003U && f.models[5].displayFlags==0x80000003U,
            "Later missing owner/player floating boundary partially cleared an earlier actor");
    }
    Fixture suppressed;suppressed.battle.actor(0).put32(0xb4,0x2080);suppressed.battle.actor(0).put8(0x505,1);
    battleStatusDisplay(suppressed.battle,suppressed.models,suppressed.manager);
    require(suppressed.models[0].statusOffsetY==0,"Stone floating actor must stay on the suppressed neutral source branch");
}
void completeTail() {
    Fixture f;f.battle.view().put32(0,UINT32_MAX);
    const auto before=f.battle;const auto used=f.manager.objectPool.used,free=f.manager.objectPool.free;
    const auto objects=f.manager.objects;const auto calls0=f.models[0].calls,calls5=f.models[5].calls;
    auto expected=before;expected.view().put32(0,0);f.finish();
    require(f.battle.words==expected.words && f.work.completedFrames==1 && f.work.objectOrder==std::vector<int>{31,30} &&
        f.records==tailOrder,"Original Main tail call order, used-list order or wrapping frame counter differs");
    require(f.models[0].clock.phase==2 && f.models[5].clock.phase==2 &&
        f.party.playerBeforeModel->executions==2 && f.enemies.objects[0]->executions==2,
        "Main tail must execute each embedded controller/object once");
    require(f.models[0].presentation.valid && f.models[5].presentation.valid &&
        f.models[0].presentation.position==std::array<float,3>{400,80,0} &&
        f.models[5].presentation.position==std::array<float,3>{156,140,0} &&
        f.models[0].presentation.flip==1 && f.models[5].presentation.flip==0 &&
        f.models[0].presentation.color==0xff123456U && f.models[5].presentation.color==0xff123456U,
        "Main object manager did not cache native placement/facing/base color");
    require(!f.models[0].visible && !f.models[5].visible && f.models[0].calls==calls0 && f.models[5].calls==calls5 &&
        f.enemies.templates[0].controllers[0].clock.phase==23 && f.enemies.templates[0].controllers[1].clock.phase==29,
        "Main tail revealed/rebound owners or ticked enemy template controllers");
    require(f.manager.objectPool.used==used && f.manager.objectPool.free==free && f.manager.animationPool.used.empty() &&
        f.manager.controllerPool.used.empty() && f.manager.particlePool.used.empty() && f.random.used()==0,
        "Neutral Main tail changed separate manager ownership or used shared RNG");
    for(unsigned i=0;i<objects.size();++i) require(f.manager.objects[i].x==objects[i].x && f.manager.objects[i].y==objects[i].y,
        "Stationary Main tail changed scene-object position");
    for(unsigned frame=2;frame<=5;++frame) f.finish();
    require(f.work.completedFrames==5 && f.battle.view().u32(0)==4 && f.models[0].clock.phase==6 && f.models[5].clock.phase==6 &&
        f.party.playerBeforeModel->executions==6 && f.enemies.objects[0]->executions==6 && f.random.used()==0,
        "Five Main tail frames must count/tick five times while preserving the initializer tick");
}
void cacheBeforeShake() {
    Fixture f;auto v=f.battle.view();v.put32(0x100,1);v.put32(0x104,9);v.put32(0x108,10);
    v.put32(0x10c,4);v.put32(0x110,8);v.put32(0x114,1);v.put32(0x118,2);
    f.battle.actor(0).put8(0x83d,1);f.models[0].placement.offset={7,8,9};f.models[5].placement.offset={-1,2,3};
    f.random.inject({3,7});auto expected=f.battle;
    expected.view().put32(0x100,3);expected.view().put32(0x104,3);expected.view().put32(0x108,7);expected.view().put32(0x114,0);
    expected.view().put32(0,expected.view().u32(0)+1U);f.finish();
    require(f.battle.words==expected.words && f.random.used()==2,"Reached actor shake word/RNG sequence differs");
    require(f.models[0].presentation.position==std::array<float,3>{407,88,9} &&
        f.models[5].presentation.position==std::array<float,3>{155,142,3},"ObjExec must cache previous object offsets before new actor shake");
    require(f.models[0].placement.offset==std::array<float,3>{3,7,0} &&
        f.models[5].placement.offset==std::array<float,3>{0,0,0},"Shake assignment must read x/y104/108 and respect actor83d, not counter/period114/118");
    require(f.models[0].statusOffsetY==0 && f.models[5].statusOffsetY==0,"Status offset must stay separate from new object shake offsets");
    f.finish();
    require(f.models[0].presentation.position==std::array<float,3>{403,87,0} &&
        f.models[5].presentation.position==std::array<float,3>{156,140,0} && f.random.used()==2,
        "Next stationary object frame must cache prior shake without another RNG draw before its period");
}
void unknownTailAndPalette() {
    for(unsigned kind=0;kind<6;++kind) {
        Fixture f;
        if(kind==0) f.battle.view().put64(0x28,1);
        if(kind==1) f.battle.view().put64(0x30,1);
        if(kind==2) f.manager.animationPool.allocate();
        if(kind==3) f.manager.controllerPool.allocate();
        if(kind==4) f.manager.particlePool.allocate();
        if(kind==5) const_cast<PaletteController&>(f.palettes.controller(14)).eventMode=1; // Fixture-only raw controller state.
        const auto counter=f.battle.view().u32(0);const auto why=unsupported([&] {f.finish();});
        require(!why.empty() && f.work.completedFrames==0 && f.battle.view().u32(0)==counter &&
            std::find(f.records.begin(),f.records.end(),"BattleMain.complete")==f.records.end(),
            "Unported direct/standalone/effect/particle/palette owner was acknowledged as an empty tail");
        const unsigned expectedStage=kind<2?1:kind==2?2:kind==3?6:kind==4?7:13;
        require(f.work.tailStage==expectedStage,"Unported manager/event retained the wrong original tail phase");
        const auto records=f.records;const auto image=f.battle.words;
        const auto phase0=f.models[0].clock.phase,phase5=f.models[5].clock.phase;
        const auto exec0=f.party.playerBeforeModel->executions,exec5=f.enemies.objects[0]->executions;
        const auto order=f.work.objectOrder;
        f.models[0].statusOffsetY=99; // A later callee may change work owned by a completed earlier stage.
        unsupported([&] {f.finish();});
        require(f.work.tailStage==expectedStage && f.work.completedFrames==0 && f.records==records &&
            f.battle.words==image && f.models[0].clock.phase==phase0 && f.models[5].clock.phase==phase5 &&
            f.party.playerBeforeModel->executions==exec0 && f.enemies.objects[0]->executions==exec5 &&
            f.work.objectOrder==order && f.models[0].statusOffsetY==99,
            "Retained late-tail retry replayed completed status/object/screen phases");
        if(kind==0) f.battle.view().put64(0x28,0);
        if(kind==1) f.battle.view().put64(0x30,0);
        if(kind==2) f.manager.animationPool.release(f.manager.animationPool.used.front());
        if(kind==3) f.manager.controllerPool.release(f.manager.controllerPool.used.front());
        if(kind==4) f.manager.particlePool.release(f.manager.particlePool.used.front());
        if(kind==5) const_cast<PaletteController&>(f.palettes.controller(14)).eventMode=0;
        f.finish();
        require(f.work.completedFrames==1 && !f.work.tailStage && f.battle.view().u32(0)==counter+1U &&
            f.records==tailOrder && f.models[0].clock.phase==2 && f.models[5].clock.phase==2 &&
            f.party.playerBeforeModel->executions==2 && f.enemies.objects[0]->executions==2 &&
            f.work.objectOrder==std::vector<int>{31,30} && f.models[0].statusOffsetY==99,
            "Resolved tail callee must resume to one completed frame without replaying its earlier manager tick");
    }
    Fixture f;f.palettes.loadImage(14,true,7);f.palettes.setChange(14,1,{31,63,127,255},4,2,true);
    const auto controller=f.palettes.controller(14);const auto texture=f.palettes.texture(14);
    require(controller.eventMode==0 && controller.flags==1 && controller.elapsed==0,"Fixture change work must be distinct from PaletteExec event mode");
    f.finish();
    const auto& after=f.palettes.controller(14);const auto& image=f.palettes.texture(14);
    require(after.eventMode==0 && after.flags==controller.flags && after.elapsed==0 && after.duration==4 && after.loops==2 &&
        after.reverse==controller.reverse && image.valid && image.references==7 && image.color.blend==texture.color.blend &&
        image.color.multiply==texture.color.multiply && image.color.add==texture.color.add,
        "Neutral PaletteExec improperly ran PaletteSync's active-change state machine");
    f.palettes.sync();require(f.palettes.controller(14).elapsed==1,"Independent PaletteSync must still advance change work at the outer frame tail");
}
}
// SetBtlBgEffect's slots 0 and 1 (BC+0x28 / +0x30) are run by BattleMain itself, slot 0 first.
void directBackgroundEffects() {
    Fixture f;std::vector<int> ran;
    f.battle.view().put64(0x28,3);f.battle.view().put64(0x30,1);
    finishBattleMainTail(f.work,f.battle,f.manager,f.models,f.party,f.enemies,f.palettes,f.random,
        [&](const char* text) {f.records.emplace_back(text);},{},{},[&](int id){ran.push_back(id);});
    require(ran==std::vector<int>{2,0} && f.work.completedFrames==1 && f.records==tailOrder,
        "BattleMain runs background effects 0 then 1 directly and completes its tail");
    Fixture g;g.battle.view().put64(0x28,std::uint64_t(g.manager.controllers.size())+1);
    require(!unsupported([&]{finishBattleMainTail(g.work,g.battle,g.manager,g.models,g.party,g.enemies,g.palettes,g.random,{},{},{},[](int){});}).empty(),
        "A background handle past the controller pool is refused");
}
int main() {
    try {
        statusDisplays();statusPreflight();completeTail();cacheBeforeShake();unknownTailAndPalette();directBackgroundEffects();
        std::cout<<"6 grouped source/status/tail/manager/shake/palette/background contracts, 0 failures; no new ARM vectors\n";
        return 0;
    }catch(const std::exception& e) {std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
