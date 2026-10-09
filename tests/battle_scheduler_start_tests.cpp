#include "battle_scheduler_start.h"
#include "battle_appearance.h"
#include "battle_actors.h"
#include <iostream>
#include <random>

using namespace seraph;
namespace {
void require(bool ok,const char* why) {if(!ok) throw std::runtime_error(why);}
template<class F> void unsupported(F call) {
    try {call();}catch(const Unsupported&) {return;}
    throw std::runtime_error("Expected explicit battle scheduler implementation boundary");
}
BattleState image() {
    BattleState b;std::mt19937 random(73);for(auto& word:b.words) word=random();
    for(unsigned slot=0;slot<13;++slot) b.actor(slot).put8(0,0);
    auto v=b.view();v.put8(0x7db0,0);v.put8(0x7db4,0);v.put32(0x8130,17);
    for(unsigned k=0;k<13;++k) v.put32(0x8138+4*k,UINT32_MAX);
    v.put32(0x81c0,UINT32_MAX);v.put32(0x6dfc,0);v.put32(0x7de8,0);
    v.put32(0x7de4,32);v.put32(0x7d70,UINT32_MAX);return b;
}
void actionSequences() {
    auto b=image();b.view().put32(0x8134,0);
    // The thirteenth entry and an absent actor still participate. Depth-1
    // reads the preceding physical record, rather than treating it as no work.
    b.view().put32(0x8138+12*4,12);b.actor(12).put32(0x608,UINT32_MAX);
    b.actor(12).put32(0x4ec,9);
    auto expected=b;expected.view().put32(0x8130,9);
    require(checkBattleActionWait(b) && b.words==expected.words,
        "Pending-count/presence/depth-1 incorrectly hides original action sequence");
    b.view().put32(0x81c0,31);
    for(unsigned i=0;i<32;++i) b.view().put32(0x81d4+0x2c*i,UINT32_MAX);
    b.view().put32(0x81d4+0x2c*31,13);b.view().put32(0x8130,20);
    expected=b;expected.view().put32(0x8130,13);
    require(checkBattleActionWait(b) && b.words==expected.words,
        "CheckActionWait did not scan the last original script frame or preserve full BC");
    b.view().put32(0x8130,4);const auto lower=b.words;
    require(checkBattleActionWait(b) && b.words==lower,"CheckActionWait raised the current sequence");
    b.view().put32(0x81c0,UINT32_MAX);b.actor(12).put32(0x4ec,UINT32_MAX);
    expected=b;expected.view().put32(0x8130,UINT32_MAX);
    require(!checkBattleActionWait(b) && b.words==expected.words,"Idle sequence must lower to-1 and report no in-flight work");
    // All preflight reads finish before the sole sequence store.
    for(unsigned bad:{0,1,2}) {
        auto invalid=image();invalid.view().put32(0x8138,0);
        invalid.actor(0).put32(0x608,0);invalid.actor(0).put32(0x50c,3);
        if(bad==0) invalid.view().put32(0x8138+12*4,13);
        if(bad==1) {invalid.view().put32(0x8138+12*4,12);invalid.actor(12).put32(0x608,INT32_MAX);}
        if(bad==2) invalid.view().put32(0x81c0,32);
        const auto before=invalid.words;unsupported([&] {checkBattleActionWait(invalid);});
        require(invalid.words==before,"Invalid native owner partially lowered the sequence");
    }
}
void phaseZeroMessages() {
    for(unsigned flags:{0U,1U,2U,4U,3U,5U,6U,7U,0xffU}) {
        auto b=image();auto v=b.view();v.put32(0x7de8,flags);
        v.put32(0x7dec,0xdeadffff);v.put32(0x7df4,0x80000401);
        auto expected=b;auto x=expected.view();x.put32(0x8130,UINT32_MAX);
        x.put32(0x7dec,0xdeadbfff);x.put32(0x7df4,0x80000501);
        x.put64(0x6e04,0);x.put64(0x6dfc,1);
        const int id=flags&1?0x109:flags&2?0x10a:flags&4?0x10b:-1;
        if(id>=0) {x.put8(0x7c6c,1);x.put32(0x7d70,60);x.put32(0x7d74,UINT32_MAX);}
        else x.put32(0x7d70,80);
        unsigned messages=0;std::vector<std::string> order;BattleSchedulerStartWork work;
        BattleSchedulerStartServices services;
        services.record=[&](const char* phase) {order.emplace_back(phase);};
        services.startMessage=[&](int actual) {
            require(actual==id,"Initiative message precedence or ID differs");
            require(b.view().u32(0x7dec)==0xdeadbfff && b.view().u32(0x7df4)==0x80000401
                && b.view().u32(0x6dfc)==0,"Message call must follow roster clear and precede waits/phase stores");
            ++messages;b.view().put8(0x7c6c,1);b.view().put32(0x7d70,60);b.view().put32(0x7d74,UINT32_MAX);
        };
        stepBattleSchedulerStart(work,b,services);
        require(b.words==expected.words && messages==unsigned(id>=0) && work.passes==1 && !work.stage
            && !work.nextActor && !work.mainPending,"Phase0 changed unrelated bytes, duplicated a message, or used fallback40 after source30");
        auto wanted=std::vector<std::string>{"BattleScadule.DamageActionExec","BattleScadule.CheckActionWait"};
        if(id>=0) wanted.emplace_back("BattleScadule.StartTopMessage");wanted.emplace_back("BattleScadule.phase1");
        require(order==wanted,"Idle scheduler order must not call ReflectionDamage, action execution or CheckBattleEnd");
    }
}
void fallbackTimerAndAliases() {
    struct Case {std::uint32_t unit;std::int32_t oldTimer,expected;};
    const Case cases[]={{32,-1,80},{0,-1,1},{UINT32_MAX,-1,1},{0x40000000,-1,1},
        {0x40000001,-1,2},{32,0,0},{32,-2,-2},{32,-3,-3},{32,41,41}};
    for(const auto& test:cases) {
        auto b=image();auto v=b.view();v.put32(0x7de4,test.unit);v.put32(0x7d70,std::uint32_t(test.oldTimer));
        auto expected=b;auto x=expected.view();x.put32(0x8130,UINT32_MAX);
        x.put32(0x7dec,x.u32(0x7dec)&~0x4000U);x.put32(0x7df4,x.u32(0x7df4)|0x100U);
        x.put32(0x7d70,std::uint32_t(test.expected));x.put64(0x6e04,0);x.put64(0x6dfc,1);
        BattleSchedulerStartWork work;stepBattleSchedulerStart(work,b,{});
        require(b.words==expected.words && work.passes==1,"Fallback timer signed wrapping/truncation or64-bit phase aliases differ");
    }
}
void phaseOneNativeOwnersAndResume() {
    auto effects=FieldEffects([](int,int)->std::shared_ptr<const EffectData> {return {};},
        [](int,int) {return std::vector<std::array<int,2>>{};});
    BattleState b;auto v=b.view();v.put32(0x6dfc,1);v.put32(0x8130,UINT32_MAX);
    v.put32(0x81c0,UINT32_MAX);v.put32(0x7dec,0x4002);v.put32(0x7df0,0x30000);
    for(unsigned i=0;i<13;++i) v.put32(0x8138+i*4,UINT32_MAX);
    std::array<BattlePlayerModel,13> models;PaletteControllers palettes;
    for(unsigned slot:{0U,5U}) {
        auto a=b.actor(slot);initBattleActor(a);a.put8(0,1);a.put32(4,slot);a.put32(0x14,slot==0?0:1);
        a.put64(0x648,std::uint64_t(effects.objectPool.allocate())+1);a.put32(0x638,0);
        a.put32(0x63c,slot==0?400:156);a.put32(0x640,slot==0?80:140);
        models[slot].placement.home={float(a.i32(0x63c)),float(a.i32(0x640)),0};
        models[slot].placement.current=models[slot].placement.home;models[slot].placement.flip=1;
        models[slot].clock.phase=66;models[slot].clock.rate=1;models[slot].clock.enabled=true;
        models[slot].visible=false;
    }
    BattleSchedulerStartWork work;BattleSchedulerStartServices services;bool blocked=true;
    std::vector<unsigned> poses;std::vector<std::string> order;
    services.record=[&](const char* phase) {order.emplace_back(phase);};
    services.waitAnimation=[&](unsigned slot) {
        if(slot==5 && blocked) throw Unsupported("Retained destination wait-pose owner");
        poses.push_back(slot);setBattleWaitAnimation(b,b.actor(slot),models[slot],palettes);
    };
    unsupported([&] {stepBattleSchedulerStart(work,b,services);});
    require(work.stage==4 && work.nextActor==5 && !work.passes && !work.mainPending && poses==std::vector<unsigned>{0}
        && b.view().u32(0x7dec)==2 && b.view().u32(0x7df0)==0x30000 && b.view().u32(0x6dfc)==1,
        "Phase1 barrier lost earlier pose, cleared idle action flags, or advanced phase");
    const auto retained=b.words;const auto calls=models[0].calls;const auto records=order;
    unsupported([&] {stepBattleSchedulerStart(work,b,services);});
    require(b.words==retained && models[0].calls==calls && order==records && poses==std::vector<unsigned>{0},
        "Retained phase1 replayed the idle prefix or a completed earlier actor");
    blocked=false;stepBattleSchedulerStart(work,b,services);
    require(poses==std::vector<unsigned>{0,5} && work.passes==1 && !work.stage && !work.nextActor
        && b.view().u64(0x6dfc)==2 && !b.view().u64(0x6e04),"Phase1 did not finish original indexed actor order and phase stores");
    for(unsigned slot:{0U,5U}) require(models[slot].clock.sequence==0 && models[slot].clock.phase==0
        && models[slot].clock.rate==1 && models[slot].clock.enabled && !models[slot].visible
        && models[slot].placement.flip==0 && !models[slot].placement.moving
        && models[slot].placement.current==models[slot].placement.home,
        "Native wait selection must reset phase/facing without a manager tick, reveal or movement");
    const auto prefix=order;unsupported([&] {stepBattleSchedulerStart(work,b,services);});
    require(work.mainPending && work.stage==4 && work.passes==1 && b.view().u32(0x6dfc)==2,
        "Phase2 acknowledged unsupported BattleScaduleMain");
    const auto end=b.words;const auto last=order;unsupported([&] {stepBattleSchedulerStart(work,b,services);});
    require(b.words==end && order==last && order.size()==prefix.size()+2,
        "Retained phase2 repeated its successful scheduler prefix");
}
void explicitExecutionBoundaries() {
    for(unsigned request:{0U,1U}) {
        auto b=image();b.view().put8(request?0x7db4:0x7db0,1);const auto before=b.words;
        BattleSchedulerStartWork work;unsigned callbacks=0;BattleSchedulerStartServices services;
        services.startMessage=[&](int) {++callbacks;};services.waitAnimation=[&](unsigned) {++callbacks;};
        unsupported([&] {stepBattleSchedulerStart(work,b,services);});
        require(b.words==before && !work.passes && !callbacks && work.stage==(request?1U:0U),
            "Nonidle damage/apply request was silently acknowledged or mutated the battle");
    }
    auto busy=image();busy.view().put32(0x8134,1);busy.view().put32(0x8138,5);busy.actor(5).put32(0x608,0);busy.actor(5).put32(0x50c,3);
    auto expected=busy;expected.view().put32(0x8130,3);BattleSchedulerStartWork busyWork;
    unsupported([&] {stepBattleSchedulerStart(busyWork,busy,{});});
    require(busy.words==expected.words && busyWork.stage==6 && !busyWork.passes,
        "In-flight action must lower sequence then retain before action execution and roster clear");
    const auto stopped=busy.words;unsupported([&] {stepBattleSchedulerStart(busyWork,busy,{});});
    require(busy.words==stopped,"Unsupported in-flight action replay mutated its retained state");
    auto missing=image();missing.view().put32(0x7de8,2);BattleSchedulerStartWork waiting;
    unsupported([&] {stepBattleSchedulerStart(waiting,missing,{});});
    require(waiting.stage==4 && !waiting.passes && missing.view().u32(0x6dfc)==0,
        "Missing message service acknowledged initiative message/phase");
    unsigned messages=0;BattleSchedulerStartServices resume;
    resume.startMessage=[&](int id) {require(id==0x10a,"Resumed source message ID differs");++messages;missing.view().put32(0x7d70,60);};
    stepBattleSchedulerStart(waiting,missing,resume);
    require(messages==1 && waiting.passes==1 && missing.view().u32(0x6dfc)==1,
        "Repairing message service did not resume the preserved phase0");
    for(unsigned phase:{2U,3U,4U,5U,6U,7U}) {
        auto b=image();b.view().put32(0x6dfc,phase);auto e=b;e.view().put32(0x8130,UINT32_MAX);
        e.view().put32(0x7dec,e.view().u32(0x7dec)&~0x4000U);BattleSchedulerStartWork work;
        unsupported([&] {stepBattleSchedulerStart(work,b,{});});
        require(b.words==e.words && work.mainPending==(phase==2) && !work.passes && work.stage==4,
            "Later phase must retain before its actual handler after the original idle prefix");
    }
    auto invalid=image();invalid.view().put32(0x6dfc,UINT32_MAX);auto expectedInvalid=invalid;
    expectedInvalid.view().put32(0x8130,UINT32_MAX);
    expectedInvalid.view().put32(0x7dec,expectedInvalid.view().u32(0x7dec)&~0x4000U);
    BattleSchedulerStartWork guard;stepBattleSchedulerStart(guard,invalid,{});
    require(invalid.words==expectedInvalid.words && guard.passes==1 && !guard.stage,
        "Original unsigned phase>7 guard must return without a phase handler");
}
void actionReturnGates() {
    for(unsigned gate=0;gate<3;++gate) {
        auto b=image();auto v=b.view();v.put32(0x8134,1);v.put32(0x81c0,0);v.put32(0x81d4,0);
        v.put32(0x7df0,0x30001);v.put8(0x7db0,gate==0);v.put8(0x7db4,gate==1);
        BattleSchedulerStartWork work;BattleSchedulerStartServices s;unsigned actions=0,scripts=0;
        s.damageAction=[&]{++actions;v.put8(0x7db0,0);return true;};
        s.reflectionDamage=[&]{++actions;v.put8(0x7db4,0);return true;};
        s.executeAction=[&]{++actions;return true;};s.executeScript=[&]{++scripts;return false;};
        stepBattleSchedulerStart(work,b,s);
        require(actions==1 && !scripts && work.passes==1 && !work.stage && v.u32(0x7df0)==0x30001,
            "Original damage/apply/action early return must suspend scripts and flag cleanup");
    }
}
void originalBusyAndMainDispatch() {
    auto b=image();auto v=b.view();v.put32(0x8134,0);v.put32(0x81c0,0);
    v.put32(0x81d4,0);v.put32(0x8130,0);v.put32(0x7df0,0x10001);
    BattleSchedulerStartWork work;std::vector<std::string> order;BattleSchedulerStartServices services;
    services.record=[&](const char* phase) {order.emplace_back(phase);};
    unsupported([&] {stepBattleSchedulerStart(work,b,services);});
    require(work.stage==7 && !work.passes && b.view().u32(0x7df0)==0x10001,
        "Missing script executor must retain after real idle action guard without busy flag stores");
    const auto idleOrder=order;unsigned scripts=0;
    services.executeScript=[&] {++scripts;b.view().put32(0x81c0,UINT32_MAX);return false;};
    stepBattleSchedulerStart(work,b,services);
    require(scripts==1 && work.passes==1 && !work.stage && b.view().u32(0x7df0)==1
        && order.size()==idleOrder.size()+1 && order.back()=="BattleScadule.BattleScriptExec",
        "Resumed busy driver repeated action query, omitted script or changed unrelated flags");
    b=image();b.view().put32(0x8134,1);b.view().put32(0x81c0,0);b.view().put32(0x81d4,0);
    work={};scripts=0;
    unsupported([&] {stepBattleSchedulerStart(work,b,services);});
    require(!scripts && work.stage==6 && !work.passes,"Active action was acknowledged before script execution");
    b.view().put32(0x8134,0);b.view().put32(0x7df0,0x30005);
    unsupported([&] {stepBattleSchedulerStart(work,b,services);});
    require(work.stage==9 && scripts==1 && !work.passes && b.view().u32(0x7df0)==5,
        "Busy end check must retain after original bits16/17 clear, not acknowledge CheckBattleEnd");
    const auto stopped=b.words;unsupported([&] {stepBattleSchedulerStart(work,b,services);});
    require(b.words==stopped && scripts==1,"Retained CheckBattleEnd replayed its completed script");
    b=image();b.view().put32(0x8134,0);b.view().put32(0x81c0,0);b.view().put32(0x81d4,0);
    b.view().put32(0x7df0,0x30001);work={};services.executeScript=[] {return true;};
    stepBattleSchedulerStart(work,b,services);
    require(work.passes==1 && !work.stage && b.view().u32(0x7df0)==0x30001,
        "Yielded script must finish its driver call before any bit16/17 stores or end check");
    b=image();b.view().put32(0x6dfc,2);work={};unsigned mains=0;
    services.main=[&] {++mains;};stepBattleSchedulerStart(work,b,services);
    require(mains==1 && work.passes==1 && !work.mainPending && !work.stage
        && b.view().u32(0x6dfc)==2,"Main early return must finish one call without changing phase");
}
}
int main() {
    try {
        actionSequences();phaseZeroMessages();fallbackTimerAndAliases();phaseOneNativeOwnersAndResume();explicitExecutionBoundaries();originalBusyAndMainDispatch();actionReturnGates();
        std::cout<<"7 grouped source/action-sequence/start-message/wait-pose/busy/resume contracts, 0 failures; no new ARM vectors\n";return 0;
    }catch(const std::exception& e) {std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
