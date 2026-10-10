#include "battle_scheduler_main.h"
#include <iostream>
#include <random>

using namespace seraph;
namespace {
void require(bool ok,const char* why) {if(!ok) throw std::runtime_error(why);}
template<class F> void unsupported(F call) {
    try {call();}catch(const Unsupported&) {return;}
    throw std::runtime_error("Expected explicit scheduler Main implementation boundary");
}
BattleState image() {
    BattleState b;std::mt19937 random(74);for(auto& word:b.words) word=random();
    for(unsigned slot=0;slot<13;++slot) b.actor(slot).put8(0,0);
    auto v=b.view();v.put8(0x6e0d,0);v.put8(0x7c4c,0);v.put32(0x6e18,0);
    v.put32(0x7dec,0);v.put32(0x7de8,0);v.put32(0x7df0,0xa801);
    v.put8(0x8b8c,0);for(unsigned slot=0;slot<13;++slot) v.put8(0x8b8d+slot,0);
    v.put32(0x8bc0,0);return b;
}
void present(BattleState& b,unsigned slot,int id=-1) {
    auto a=b.actor(slot);a.put8(0,1);a.put32(4,slot);a.put32(0xb4,0);a.put32(0xb8,0);a.put32(0x18,std::uint32_t(id));
}
void holdContract() {
    for(bool waiting:{false,true}) for(int config:{0,1,-1}) for(bool busy:{false,true}) for(int depth:{-2,0,1,2}) {
        auto b=image();auto v=b.view();v.put8(0x6e0d,waiting);v.put8(0x7c4c,busy);v.put32(0x6e18,std::uint32_t(depth));
        const auto before=b.words;const bool expected=waiting && !config && (busy || depth>1);
        require(battleSchedulerAtbHeld(b,5,config)==expected && b.words==before,
            "Normal hold rule or pure-query preservation differs from original config/menu guards");
    }
    auto b=image();auto v=b.view();v.put32(0x7dec,1);present(b,0);
    for(int count:{0,-1,INT32_MIN}) require(battleSchedulerAtbHeld(b,count,1),
        "Escape control with a nonpositive signed party count must hold even in active mode");
    v.put32(0x7de8,16);require(battleSchedulerAtbHeld(b,5,1),"Start flag16 must hold the escape-controlled pass");
    v.put32(0x7de8,0);require(!battleSchedulerAtbHeld(b,5,0),"An able on-field party actor must take normal hold behavior");
    b.actor(0).put32(0xb8,0x400);require(battleSchedulerAtbHeld(b,5,1),"All able party members off-field must hold");
    present(b,4);require(!battleSchedulerAtbHeld(b,5,0),"The supplied fifth party slot must participate independently of presence count");
    b.actor(4).put32(0xb8,0x20000);require(battleSchedulerAtbHeld(b,5,0),"Both original off-field bits must participate");
    for(unsigned status:{0x40U,0x80U,0x200U,0x800U,0x1000U}) {
        b.actor(4).put32(0xb8,0);b.actor(4).put32(0xb4,status);
        require(battleSchedulerAtbHeld(b,5,1),"Disabled status actor must not break an all-off-field hold");
    }
    b.actor(4).put32(0xb4,0);b.actor(4).put32(0xb8,2);
    require(battleSchedulerAtbHeld(b,5,1),"Stopped actor must not break the all-off-field hold");
    for(unsigned slot=0;slot<5;++slot) b.actor(slot).put8(0,0);
    present(b,5);require(battleSchedulerAtbHeld(b,5,0),"An enemy must not substitute for the persistent party partition");
    const auto before=b.words;unsupported([&] {battleSchedulerAtbHeld(b,6,0);});
    require(b.words==before,"Invalid native party ownership partly changed a pure hold query");
    v.put32(0x7dec,0);require(!battleSchedulerAtbHeld(b,6,0),
        "Unused party count must not override the source normal-mode fast path");
}
void oneSuccessfulInitPerPass() {
    auto b=image();present(b,0,7);present(b,5,48);b.view().put32(0x8bc0,1000);
    BattlePersistentState game;BattleSchedulerMainWork work;BattleSchedulerMainServices services;services.activePartyCount=5;
    std::vector<unsigned> starts;std::vector<std::string> order;
    services.record=[&](const char* phase) {order.emplace_back(phase);};
    services.startScript=[&](unsigned bank,unsigned actor,int mode,int id) {
        require(bank==0 && mode==0 && id==(actor==0?7:48),"Actor init script operands do not use the real per-actor script ID");
        require(b.view().u8(0x8b8d+actor)==1,"Original init_done must be marked before starting the script");
        starts.push_back(actor);return true;
    };
    unsigned executions=0;services.executeScript=[&] {++executions;return true;};
    stepBattleSchedulerMain(work,b,game,services);
    require(starts==std::vector<unsigned>{0} && !executions && work.passes==1 && !work.stage && !work.nextActor
        && b.view().u32(0x7df0)==0xa801,"A successful init start must return immediately without executing its new frame");
    require(b.view().u8(0x8b8d)==1 && !b.view().u8(0x8b8e) && !b.view().u8(0x8b92),
        "Successful first actor must not prematurely mark later init flags");
    stepBattleSchedulerMain(work,b,game,services);
    require(starts==std::vector<unsigned>{0,5} && !executions && work.passes==2 && !work.stage,
        "Next pass must scan done flags and stop at the next successful actor hook");
    for(unsigned slot=0;slot<13;++slot) require(b.view().u8(0x8b8d+slot)==unsigned(slot<=5),
        "Absent slots must be marked in indexed order only before the successful hook");
    require(order.front()=="BattleScaduleMain.hold" && order.back()=="BattleScaduleMain.initReturn",
        "Hold must precede actor starts and a successful actor return must end the pass");
}
void allFlagsAndExplicitNextCallee() {
    auto b=image();present(b,0);present(b,5,48);b.view().put32(0x7df0,0xa805);
    b.view().put8(0x8b8e,7);auto expected=b;
    for(unsigned slot=0;slot<13;++slot) if(!expected.view().u8(0x8b8d+slot)) expected.view().put8(0x8b8d+slot,1);
    expected.view().put32(0x7df0,0xa801);
    BattlePersistentState game;BattleSchedulerMainWork work;BattleSchedulerMainServices services;services.activePartyCount=5;
    std::vector<unsigned> starts;std::vector<std::string> order;
    services.startScript=[&](unsigned bank,unsigned actor,int mode,int id) {
        require(bank==0 && mode==0 && id==(actor==0?-1:48),"Full init scan changed original start arguments");
        starts.push_back(actor);return false;
    };
    services.record=[&](const char* phase) {order.emplace_back(phase);};
    unsupported([&] {stepBattleSchedulerMain(work,b,game,services);});
    require(b.words==expected.words && starts==std::vector<unsigned>{0,5} && work.stage==7 && !work.passes,
        "Full scan must preserve nonzero done flags, start only present actors and retain before CalcBattleFieldParam");
    const auto records=order;unsupported([&] {stepBattleSchedulerMain(work,b,game,services);});
    require(b.words==expected.words && starts==std::vector<unsigned>{0,5} && order==records,
        "Retained next callee replayed the scan, cleared extra flags or acknowledged the scheduler remainder");
    auto disabled=image();disabled.view().put8(0x8b8c,2);disabled.view().put32(0x7df0,0xa805);present(disabled,0);
    auto disabledExpected=disabled;disabledExpected.view().put32(0x7df0,0xa801);BattleSchedulerMainWork skipped;
    unsigned calls=0;services.startScript=[&](unsigned,unsigned,int,int) {++calls;return false;};
    unsupported([&] {stepBattleSchedulerMain(skipped,disabled,game,services);});
    require(disabled.words==disabledExpected.words && !calls && skipped.stage==7,
        "hooks_off must skip the entire scan without marking flags or fabricating an early completed pass");
}
void pendingInitResume() {
    auto b=image();present(b,0);present(b,5,48);BattlePersistentState game;
    BattleSchedulerMainWork work;BattleSchedulerMainServices services;services.activePartyCount=5;
    bool block=true;std::vector<unsigned> attempts;std::vector<std::string> order;
    services.record=[&](const char* phase) {order.emplace_back(phase);};
    services.startScript=[&](unsigned,unsigned actor,int,int) {
        require(b.view().u8(0x8b8d+actor)==1,"Retained service lost its preceding source done store");
        attempts.push_back(actor);if(actor==5 && block) throw Unsupported("Original start service is retained");return actor==5;
    };
    unsupported([&] {stepBattleSchedulerMain(work,b,game,services);});
    require(work.stage==2 && work.nextActor==5 && !work.passes && attempts==std::vector<unsigned>{0,5},
        "Pending start must retain at the marked actor rather than skip or repeat earlier actors");
    for(unsigned slot=0;slot<13;++slot) require(b.view().u8(0x8b8d+slot)==unsigned(slot<=5),
        "A retained service must not mark later actor flags");
    const auto before=b.words;const auto records=order;
    unsupported([&] {stepBattleSchedulerMain(work,b,game,services);});
    require(b.words==before && order==records && attempts==std::vector<unsigned>{0,5,5},
        "Pending retry replayed completed holds, source stores or earlier actor starts");
    block=false;stepBattleSchedulerMain(work,b,game,services);
    require(attempts==std::vector<unsigned>{0,5,5,5} && work.passes==1 && !work.stage && !work.nextActor,
        "Repairing a marked actor service did not resume exactly its original call");
    auto missing=image();present(missing,0);BattleSchedulerMainWork need;
    unsupported([&] {stepBattleSchedulerMain(need,missing,game,{});});
    require(need.stage==2 && need.nextActor==0 && missing.view().u8(0x8b8d)==1 && !need.passes,
        "Missing start service must preserve the source done-before-call boundary");
    // The source tests hooks_off once per pass, not after each failed start.
    auto toggled=image();present(toggled,0);present(toggled,5);BattleSchedulerMainWork toggle;
    std::vector<unsigned> toggleStarts;
    services.startScript=[&](unsigned,unsigned actor,int,int) {toggleStarts.push_back(actor);toggled.view().put8(0x8b8c,1);return actor==5;};
    services.record={};stepBattleSchedulerMain(toggle,toggled,game,services);
    require(toggleStarts==std::vector<unsigned>{0,5},"Mid-pass owner change incorrectly re-evaluated the original hooks_off gate");
}
void monitorOrderHoldAndResume() {
    BattlePersistentState game;BattleSchedulerMainServices services;services.activePartyCount=5;
    auto b=image();b.view().put8(0x8b8c,1);b.view().put32(0x8bc0,1000);present(b,5,48);
    BattleSchedulerMainWork work;unsigned starts=0,execs=0;bool block=true;
    std::vector<std::string> order;services.record=[&](const char* phase) {order.emplace_back(phase);};
    services.startScript=[&](unsigned bank,unsigned actor,int mode,int id) {
        require(bank==0 && actor==5 && mode==100 && id==1000 && !(b.view().u32(0x7df0)&4),
            "Monitor must use the first present actor and start before setting its source flag");
        ++starts;b.view().put32(0x81c0,0);b.view().put32(0x81e0,108018);return true;
    };
    services.executeScript=[&] {
        require(starts==1 && b.view().u32(0x81c0)==0 && b.view().u32(0x81e0)==108018
            && (b.view().u32(0x7df0)&4),"Monitor execution must follow actual frame ownership and source flag4");
        ++execs;if(block) throw Unsupported("Real monitor opcode remains retained");return true;
    };
    unsupported([&] {stepBattleSchedulerMain(work,b,game,services);});
    require(work.stage==5 && !work.passes && starts==1 && execs==1,
        "Monitor must reach its actual execution service instead of stopping after push or claiming completion");
    const auto retained=b.words;const auto records=order;
    unsupported([&] {stepBattleSchedulerMain(work,b,game,services);});
    require(b.words==retained && order==records && starts==1 && execs==2,
        "Retained monitor replayed its frame start or source prefix");
    block=false;stepBattleSchedulerMain(work,b,game,services);
    require(starts==1 && execs==3 && work.passes==1 && !work.stage && (b.view().u32(0x7df0)&4),
        "An actual monitor yield must complete this pass without clearing its live flag");
    require(order==std::vector<std::string>{"BattleScaduleMain.hold","BattleScaduleMain.StartBattleScript.monitor",
        "BattleScaduleMain.BattleScriptExec.monitor","BattleScaduleMain.monitorReturn"},"Monitor call/flag/early-return order differs");
    for(bool started:{false,true}) {
        auto next=image();next.view().put8(0x8b8c,1);next.view().put32(0x8bc0,1000);present(next,0);
        next.view().put32(0x7df0,0xa805);auto expected=next;expected.view().put32(0x7df0,0xa801);
        BattleSchedulerMainWork finish;unsigned calls=0;
        services.startScript=[&](unsigned bank,unsigned actor,int mode,int id) {require(bank==0 && actor==0 && mode==100 && id==1000,"Monitor arguments changed");return started;};
        services.executeScript=[&] {++calls;return false;};services.record={};
        unsupported([&] {stepBattleSchedulerMain(finish,next,game,services);});
        require(next.words==expected.words && calls==unsigned(started) && finish.stage==7 && !finish.passes,
            "False monitor start/exec must clear only bit4 and retain at the true next callee");
    }
    auto held=image();present(held,0);present(held,5,48);held.view().put32(0x8bc0,1000);
    held.view().put8(0x6e0d,1);held.view().put8(0x7c4c,1);BattleSchedulerMainWork hold;
    std::vector<unsigned> actorStarts;unsigned monitors=0;
    services.startScript=[&](unsigned,unsigned actor,int mode,int) {if(mode==100) ++monitors;else actorStarts.push_back(actor);return false;};
    services.executeScript=[&] {throw std::runtime_error("Held monitor unexpectedly executed");return false;};
    unsupported([&] {stepBattleSchedulerMain(hold,held,game,services);});
    require(hold.held && hold.stage==7 && !hold.passes && actorStarts==std::vector<unsigned>{0,5} && !monitors,
        "Hold must gate only the monitor, not actor initialization or the later original callee");
    for(unsigned slot=0;slot<13;++slot) require(held.view().u8(0x8b8d+slot)==1,"Held init scan must still mark every actor flag");
    auto noOwner=image();noOwner.view().put32(0x8bc0,1000);BattleSchedulerMainWork empty;unsigned emptyStarts=0;
    services.startScript=[&](unsigned,unsigned,int,int) {++emptyStarts;return true;};
    unsupported([&] {stepBattleSchedulerMain(empty,noOwner,game,services);});
    require(!emptyStarts && empty.stage==7 && !empty.passes,"An empty scene must not fabricate a monitor owner or completed pass");
}
}
void counterServicePassReturn() {
    BattleState b;BattlePersistentState game;BattleSchedulerMainWork w;w.stage=11;
    BattleSchedulerMainServices s;unsigned calls=0;
    s.checkCounter=[&]{++calls;return true;};
    stepBattleSchedulerMain(w,b,game,s);
    require(calls==1 && w.stage==0 && w.passes==1,"Yielded counter must complete pass before battle-end/status/gauge work");
    w.stage=11;w.held=true;b.actor(0).put8(0,1);b.actor(5).put8(0,1);b.actor(5).put32(0x14,1);
    s.checkCounter=[&]{++calls;return false;};stepBattleSchedulerMain(w,b,game,s);
    require(calls==2 && w.stage==0 && w.passes==2,"Completed counter must continue through ongoing battle/hold return");
}
int main() {
    try {
        holdContract();oneSuccessfulInitPerPass();allFlagsAndExplicitNextCallee();pendingInitResume();monitorOrderHoldAndResume();counterServicePassReturn();
        std::cout<<"6 grouped source/hold/actor-init/monitor/order/resume/counter contracts, 0 failures; no new ARM vectors\n";return 0;
    }catch(const std::exception& e) {std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
