#include "battle_startup.h"
#include <cmath>
#include <iostream>
#include <limits>
#include <random>

using namespace seraph;
namespace {
void require(bool ok,const char* why) {if(!ok) throw std::runtime_error(why);}
template<class F> void unsupported(F call) {
    try {call();}catch(const Unsupported&) {return;}
    throw std::runtime_error("Expected explicit startup ownership/controller boundary");
}
Bytes constants() {Bytes b;b.data.resize(12);return b;}
FieldEffects effects() {
    return FieldEffects([](int,int)->std::shared_ptr<const EffectData> {return {};},
        [](int,int) {return std::vector<std::array<int,2>>{};});
}
struct Fixture {
    BattleState battle;
    FieldSceneServices scene{constants()};
    BattleAllocationTags tags;
    FieldEffects manager{effects()};
    std::array<BattlePlayerModel,13> models;
    BattleInitWork party;
    BattleEnemyWork enemies;
    BattleInitTailWork tail;
    std::vector<std::string> records;
    Fixture() {
        std::mt19937 random(70);for(auto& word:battle.words) word=random();
        for(unsigned i=0;i<13;++i) battle.actor(i).put8(0,0);
        battle.view().put32(0x7dd0,31);battle.view().put32(0x7de8,26);
        const int p=manager.objectPool.allocate(),e=manager.objectPool.allocate();
        require(p==31 && e==30,"Original allocator order");
        party.playerBeforeModel.emplace();auto& player=*party.playerBeforeModel;
        player.index=p;player.actorSlot=0;player.memberId=0;
        player.present=player.active=player.complete=true;player.autoRelease=false;
        enemies.objects[0].emplace();auto& enemy=*enemies.objects[0];
        enemy.index=e;enemy.actorSlot=5;enemy.enemyId=48;
        enemy.present=enemy.active=enemy.complete=true;enemy.autoRelease=false;
        for(unsigned slot:{0U,5U}) {
            auto a=battle.actor(slot);a.put8(0,1);a.put32(4,slot);
            a.put32(0x10,slot?48:0);a.put32(0x14,slot?1:0);
            a.put64(0x648,std::uint64_t(slot?e:p)+1);
            auto& m=models[slot];m.placement.home=m.placement.current=slot?
                std::array<float,3>{156,140,0}:std::array<float,3>{400,80,0};
            m.placement.flip=slot?0:1;
            auto& o=manager.objects[slot?e:p];o.x=m.placement.current[0];o.y=m.placement.current[1];
        }
        enemies.templates[0].controllers[0].clock.phase=23;
        enemies.templates[0].controllers[1].clock.phase=29;
        scene.currentMapBgm=91;scene.playingBgm=31;
        scene.soundEffectReservation=FieldSoundEffectReservation{66,2,true,false};
        tags.set(2);
    }
    void finish() {
        finishBattleInitTail(tail,battle,scene,tags,manager,models,party,enemies,
            [&](const char* text) {records.emplace_back(text);});
    }
};
void allocationTags() {
    BattleAllocationTags tags;
    require(tags.current==1 && tags.count==0,"Original initial allocation category");
    tags.set(2);tags.set(7);
    require(tags.current==7 && tags.count==2 && tags.previous[0]==1 && tags.previous[1]==2,
        "Nested allocation categories did not retain their actual predecessors");
    tags.restore();require(tags.current==2 && tags.count==1,"Inner allocation restore");
    tags.restore();require(tags.current==1 && tags.count==0,"Outer allocation restore");
    tags.restore();require(tags.current==0 && tags.count==0,"Empty resetMemoryListType must select category0");
    tags.restore();require(tags.current==0 && tags.count==0,"Repeated empty category restore");
    for(unsigned i=0;i<tags.previous.size();++i) tags.set(int(i)+20);
    const auto prior=tags.previous;const auto current=tags.current;const auto count=tags.count;
    unsupported([&] {tags.set(99);});
    require(tags.previous==prior && tags.current==current && tags.count==count,"Allocation overflow guard partially mutated categories");
}
void soundReservation() {
    FieldSceneServices scene(constants());scene.currentMapBgm=91;
    scene.soundEffectReservation=FieldSoundEffectReservation{66,2,true,false};
    for(std::optional<int> playing:{std::optional<int>{},std::optional<int>{31},std::optional<int>{32}}) {
        scene.playingBgm=playing;
        for(bool force:{false,true}) {
            scene.reserveBgm(31,force);const auto& r=*scene.soundReservation;
            const std::optional<bool> restart=force?std::optional<bool>{true}:
                playing?std::optional<bool>{*playing!=31}:std::optional<bool>{};
            require(r.id==31 && r.mode==0 && !r.sourceFlag1c && r.restart==restart,
                "Original BGM force/same/different/unknown playback reservation");
            require(scene.currentMapBgm==91 && scene.playingBgm==playing &&
                scene.soundEffectReservation->id==66 && scene.soundEffectReservation->kind==2 &&
                scene.soundEffectReservation->pending && !scene.soundEffectReservation->reused,
                "BGM leaf changed the field map track, playback or unrelated sound reservation");
        }
    }
    scene.playingBgm=131;scene.reserveBgm(131,false);
    require(scene.soundReservation->id==131 && scene.soundReservation->restart==false && scene.currentMapBgm==91,
        "Native sound leaf inherited field-opcode BGM id filtering");
    scene.reserveBgm(-1,false);require(scene.soundReservation->id==-1 && scene.soundReservation->restart==true,
        "Native sound leaf must preserve its original signed id");
}
void completeTail() {
    for(unsigned flags:{0U,1U,7U,8U,26U}) {
        Fixture f;f.battle.view().put32(0x7de8,flags);
        f.models[0].placement.offset={3,-2,4};f.models[0].visible=false;
        f.models[5].visible=false;
        auto expected=f.battle;auto v=expected.view();
        v.put32(0x6e08,0);v.put32(0x6dec,1);v.put64(0x6e00,0);v.put32(0x6dfc,(flags&7)==0);
        const auto pool=f.manager.objectPool.used,free=f.manager.objectPool.free;
        const auto objects=f.manager.objects;
        f.finish();
        require(f.tail.completed && f.tail.stage==5 && f.tail.result==1 &&
            f.tail.objectOrder==std::vector<int>{31,30},"Completed tail/result or original manager insertion order");
        require(f.records==std::vector<std::string>{"InitBtl.ReserveBGM","InitBtl.tailScalars",
            "InitBtl.resetMemoryListType","InitBtl.AnmManager.Exec","InitBtl.ObjManager.Exec","InitBtl.complete"},
            "Original BGM/scalar/category/standalone/object manager tail order");
        require(f.battle.words==expected.words,"InitBtl tail changed BC bytes beyond original scalar stores");
        require(f.tags.current==1 && !f.tags.count && f.scene.soundReservation->id==31 &&
            f.scene.soundReservation->restart==false && f.scene.currentMapBgm==91,"Tail sound/category ordering");
        require(f.models[0].clock.phase==1 && f.models[5].clock.phase==1 &&
            f.models[0].clock.sequence==0 && f.models[5].clock.sequence==0 &&
            f.models[0].clock.rate==1 && f.models[5].clock.rate==1,"Embedded controllers must tick once in object manager");
        require(f.models[0].presentation.valid && f.models[5].presentation.valid &&
            f.models[0].presentation.position==std::array<float,3>{403,78,4} &&
            f.models[5].presentation.position==std::array<float,3>{156,140,0} &&
            f.models[0].presentation.flip==1 && !f.models[5].presentation.flip,"Original cached render position+offset/flip");
        require(f.models[0].placement.current==std::array<float,3>{400,80,0} &&
            f.models[5].placement.current==std::array<float,3>{156,140,0} &&
            !f.models[0].visible && !f.models[5].visible,"Manager must not reveal or move stationary embedded owners");
        const auto& p=*f.party.playerBeforeModel;const auto& e=*f.enemies.objects[0];
        require(p.executions==1 && e.executions==1 && !p.autoRelease && !e.autoRelease &&
            p.active && e.active && p.present && e.present && p.complete && e.complete,
            "Object executions/release flags or actor ownership changed");
        require(f.enemies.templates[0].controllers[0].clock.phase==23 &&
            f.enemies.templates[0].controllers[1].clock.phase==29,"Object manager ticked enemy template controllers");
        require(f.manager.objectPool.used==pool && f.manager.objectPool.free==free &&
            f.manager.animationPool.used.empty() && f.manager.controllerPool.used.empty(),"Tail changed separate manager ownership");
        for(unsigned i=0;i<objects.size();++i) require(f.manager.objects[i].x==objects[i].x &&
            f.manager.objects[i].y==objects[i].y,"Cached render offset must not overwrite object current position");
        const auto records=f.records;const auto calls0=f.models[0].calls,calls5=f.models[5].calls;
        f.finish();
        require(f.battle.words==expected.words && f.records==records && f.models[0].calls==calls0 &&
            f.models[5].calls==calls5 && p.executions==1 && e.executions==1 &&
            f.models[0].clock.phase==1 && f.models[5].clock.phase==1 && f.tags.current==1,
            "Completed tail replayed sound, stores, category restore or controller execution");
    }
}
void retainedResume() {
    Fixture f;f.battle.actor(5).put64(0x648,0);
    unsupported([&] {f.finish();});
    require(f.tail.stage==4 && !f.tail.completed && f.tail.result==0 && f.tail.objectOrder.empty() &&
        f.models[0].clock.phase==0 && f.models[5].clock.phase==0 &&
        !f.models[0].presentation.valid && !f.models[5].presentation.valid &&
        !f.party.playerBeforeModel->executions && !f.enemies.objects[0]->executions,
        "Second binding failure partially executed the first object");
    require(f.scene.soundReservation->id==31 && f.tags.current==1 && !f.tags.count &&
        f.battle.view().i32(0x6dec)==1 && !f.battle.view().i32(0x6e08),"Retained manager must follow completed preceding phases");
    const auto records=f.records;const auto calls=f.models[0].calls;
    f.scene.reserveBgm(77,true);f.battle.view().put32(0x6e08,99);f.tags.current=7;
    const auto stopped=f.battle.words;
    unsupported([&] {f.finish();});
    require(f.records==records && f.models[0].calls==calls && f.battle.words==stopped &&
        f.scene.soundReservation->id==77 && f.tags.current==7 && !f.party.playerBeforeModel->executions,
        "Retained retry replayed BGM/scalar/category work or partial object execution");
    f.battle.actor(5).put64(0x648,31);f.finish();
    require(f.tail.completed && f.tail.result==1 && f.tail.objectOrder==std::vector<int>{31,30} &&
        f.scene.soundReservation->id==77 && f.battle.view().i32(0x6e08)==99 && f.tags.current==7 &&
        f.party.playerBeforeModel->executions==1 && f.enemies.objects[0]->executions==1,
        "Binding repair must resume the manager without replaying earlier tail phases");
    for(unsigned kind=0;kind<3;++kind) {
        Fixture bad;
        if(kind==0) bad.models[5].placement.moving=true;
        if(kind==1) bad.models[5].clock.phase=std::numeric_limits<float>::quiet_NaN();
        if(kind==2) bad.models[5].clock.rate=std::numeric_limits<float>::infinity();
        unsupported([&] {bad.finish();});
        require(bad.tail.stage==4 && bad.tail.objectOrder.empty() && !bad.party.playerBeforeModel->executions &&
            !bad.enemies.objects[0]->executions && bad.models[0].clock.phase==0 && !bad.models[0].presentation.valid,
            "Unsupported movement/nonfinite clock caused partial manager mutation");
    }
}
void movementTiming() {
    Fixture f;auto& m=f.models[0];auto& p=m.placement;
    p.current={400,80,0};p.offset={3,-2,4};p.from=p.current;p.to={376,84,4};p.duration=2;p.elapsed=0;p.moving=true;p.interpolation=3;
    std::vector<int> order;
    const auto tick=[&]{execBattleObjects(f.battle,f.manager,f.models,f.party,f.enemies,order);};
    tick();require(p.current==std::array<float,3>{388,82,2} && p.moving && p.elapsed==1 &&
        m.presentation.position==std::array<float,3>{403,78,4},"Movement must cache first, then linearly step all axes");
    tick();require(p.current==p.to && p.moving && p.elapsed==2 && m.clock.sequence==0,
        "Reaching destination must retain movement and defer completion animation");
    tick();require(!p.moving && p.interpolation==-1 && m.clock.sequence==3 && m.clock.phase==1,
        "Following tick must complete movement, reset selected animation, then advance its clock");
    require(f.manager.objects[31].x==376 && f.manager.objects[31].y==84,
        "Borrowed effect object must track current actor position, not cached draw position");
}
void managerGates() {
    Fixture f;f.models[0].clock.enabled=false;f.models[0].clock.phase=7;
    f.enemies.objects[0]->updateEnabled=false;f.models[5].clock.phase=9;
    f.finish();
    require(f.party.playerBeforeModel->executions==1 && f.enemies.objects[0]->executions==1 &&
        f.models[0].clock.phase==7 && f.models[0].presentation.valid &&
        f.models[5].clock.phase==9 && !f.models[5].presentation.valid,
        "Disabled embedded clock/update gate or unconditional active-object counter differs");
    Fixture inactive;inactive.enemies.objects[0]->active=false;inactive.finish();
    require(inactive.party.playerBeforeModel->executions==1 && !inactive.enemies.objects[0]->executions &&
        inactive.models[0].clock.phase==1 && inactive.models[5].clock.phase==0 &&
        !inactive.models[5].presentation.valid,"Object manager must skip inactive allocated object execution");
    Fixture standalone;const int animation=standalone.manager.animationPool.allocate();
    unsupported([&] {standalone.finish();});
    require(standalone.tail.stage==3 && !standalone.tail.completed && standalone.tail.objectOrder.empty() &&
        !standalone.party.playerBeforeModel->executions && !standalone.enemies.objects[0]->executions &&
        standalone.models[0].clock.phase==0 && standalone.tags.current==1,
        "Unsupported standalone animation owner advanced into object manager");
    standalone.manager.animationPool.release(animation);standalone.finish();
    require(standalone.tail.completed && standalone.models[0].clock.phase==1 && standalone.models[5].clock.phase==1,
        "Empty standalone manager must resume into one embedded-controller tick");
}
void forwardMovement() {
    Fixture f;auto a=f.battle.actor(0);auto& m=f.models[0];auto& p=m.placement;
    a.put32(0xb8,0);a.put32(0xbc,0);a.put32(0x640,80);m.clock.sequence=7;
    moveBattleActorForward(f.battle,0,m,f.manager);
    require(p.home==std::array<float,3>{376,80,0} && p.duration==2 && p.moving && p.interpolation==-1 && m.clock.sequence==13 && !p.flip,"Forward movement must use original two-tick delta and no completion pose");
    std::vector<int> order;for(int i=0;i<3;++i) execBattleObjects(f.battle,f.manager,f.models,f.party,f.enemies,order);
    require(!p.moving && p.current[0]==376 && m.clock.sequence==13,"Forward movement completion must preserve walking pose until action selects another");
    p.current={380,80,0};m.clock.sequence=7;moveBattleActorForward(f.battle,0,m,f.manager);
    require(p.current[0]==376 && m.clock.sequence==7 && !p.moving,"Sub-twelve forward delta snaps without setting a negative animation id");
    p.current={400,80,0};a.put32(0xb8,0x400);moveBattleActorForward(f.battle,0,m,f.manager);
    require(p.current[0]==400 && !p.moving,"Off-field movement guard");
    a.put32(0xb8,0);a.put32(0xbc,0x8000);moveBattleActorForward(f.battle,0,m,f.manager);
    require(p.home[0]==400 && !p.moving,"Reverse-facing party destination uses400");
}
void scriptedBasePosition() {
    for(const auto fixture:std::array<std::array<int,6>,6>{{
        {0,0,0,0,168,-18}, {1,0,0,0,412,78}, {1,0,1,1,472,78},
        {1,5,0,0,206,288}, {2,0,0,0,12,-2}, {255,0,0,0,194,191}}}) {
        const auto [mode,slot,edition,row,x,y]=fixture;
        Fixture f;
        auto actor=f.battle.actor(slot);
        auto& model=f.models[slot];
        auto& p=model.placement;
        auto& object=f.manager.objects[actor.u64(0x648)-1];
        object.x=156.875f;object.y=-16.75f;
        actor.put32(0x63c,194);actor.put32(0x640,191);actor.put32(0xa0,row);
        p.from={55,60,5};p.to={12,-2,0};p.elapsed=1;p.duration=5;p.moving=true;p.flip=1;
        p.home={401,214,3};p.current={156.875f,-16.75f,6};model.clock.sequence=13;
        const auto before=p;
        setBattleScriptActorPosition(actor,model,f.manager,unsigned(mode),12,-2,edition);
        require(actor.i32(0x63c)==x&&actor.i32(0x640)==y&&p.home==std::array<float,3>{float(x),float(y),0},
            "SET_POS updates the original base and home coordinates");
        require(p.current==before.current&&p.from==before.from&&p.to==before.to&&p.elapsed==1&&p.duration==5&&
            p.moving&&p.flip==1&&model.clock.sequence==13&&object.x==before.current[0]&&object.y==before.current[1],
            "SET_POS preserves current coordinates, facing, and queued motion");
    }
    Fixture missing;
    auto actor=missing.battle.actor(0);
    actor.put64(0x648,0);
    const auto before=missing.battle.words;
    unsupported([&]{setBattleScriptActorPosition(actor,missing.models[0],missing.manager,2,360,150,0);});
    require(missing.battle.words==before,"Missing object fails before updating base coordinates");
}
}
int main() {
    try {
        allocationTags();soundReservation();completeTail();retainedResume();managerGates();movementTiming();forwardMovement();scriptedBasePosition();
        std::cout<<"8 grouped source/category/BGM/tail/manager/movement contracts, 0 failures\n";
        return 0;
    } catch(const std::exception& e) {std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
