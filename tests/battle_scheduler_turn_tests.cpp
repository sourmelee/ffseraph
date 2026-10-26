#include "battle_scheduler_main.h"
#include "battle_field_param.h"
#include "battle_script_runtime.h"
#include <algorithm>
#include <iostream>
#include <random>

using namespace seraph;
namespace {
void require(bool ok,const char* why) {if(!ok) throw std::runtime_error(why);}
template<class F> std::string unsupported(F call) {
    try {call();}catch(const Unsupported& e) {return e.what();}
    throw std::runtime_error("Expected an explicit scheduler turn boundary");
}
BattleState image() {
    BattleState b;std::mt19937 random(75);for(auto& word:b.words) word=random();
    for(unsigned slot=0;slot<13;++slot) {auto a=b.actor(slot);a.put8(0,0);a.put32(4,slot);}
    for(unsigned slot:{0U,5U}) {
        auto a=b.actor(slot);a.put8(0,1);a.put32(0x14,slot?1:0);a.put32(0x18,slot?48:UINT32_MAX);
        a.put32(0x9c,0);a.put32(0xb4,0);a.put32(0xb8,0);a.put32(0xbc,0);a.put32(0xc0,0);
        a.put32(0x138,16);for(unsigned field:{0x140U,0x144U,0x14cU}) a.put32(field,32);
        for(unsigned timer:{0x1b0U,0x1b4U,0x1b8U,0x1bcU,0x1c0U,0x1e0U,0x1e4U,0x1e8U}) a.put32(timer,0);
        a.put32(0x408,slot?1568:0);a.put32(0x40c,slot?1568:1440);a.put32(0x410,0);a.put32(0x414,0);
        a.put32(0x19c,0);
    }
    auto v=b.view();v.put8(0x6e0d,0);v.put8(0x7c4c,0);v.put32(0x6e18,0);v.put32(0x7dec,0);
    v.put32(0x7de8,26);v.put32(0x7df0,0x400201);v.put32(0x7dc0,68);v.put32(0x7de0,90);
    v.put32(0x15c,0);v.put32(0x7e80,1);v.put8(0x8b8c,1);v.put32(0x8bc0,0);
    for(unsigned at:{0x8058U,0x805cU,0x7fe8U,0x7fecU}) v.put32(at,0);
    for(unsigned k=0;k<13;++k) {v.put64(0x8060+8*k,0);v.put64(0x7ff0+8*k,0);}
    v.put32(0x81c0,UINT32_MAX);v.put32(0x8130,UINT32_MAX);return b;
}
BattleSchedulerMainServices services(BattleState& b,const BattlePersistentState& game) {
    BattleSchedulerMainServices s;s.activePartyCount=5;
    s.calcFieldParam=[&] {calcBattleFieldParam(b,game);};
    return s;
}
void le(Bytes& b,unsigned at,std::uint32_t n) {for(unsigned k=0;k<4;++k) b.data.at(at+k)=std::uint8_t(n>>(k*8));}
void be(Bytes& b,unsigned at,std::uint32_t n,unsigned width) {
    for(unsigned k=0;k<width;++k) b.data.at(at+k)=std::uint8_t(n>>((width-k-1)*8));
}
BattleScriptBuffer enemyBody() {
    BattleScriptBuffer buffer;buffer.references=1;buffer.bytes.data.resize(1024);
    le(buffer.bytes,0,2);le(buffer.bytes,4,16);le(buffer.bytes,8,512);le(buffer.bytes,12,1024);
    // The first relative record offset also declares the original table's
    // byte width. Fifty valid alias records preserve script48 at216/body224.
    for(unsigned id=0;id<50;++id) be(buffer.bytes,16+id*4,200,4);
    for(unsigned k=0;k<4;++k) be(buffer.bytes,216+2*k,0xffff,2);
    buffer.bytes.data[224]=0xff;return buffer;
}
void expectIdle(BattleState& b) {
    auto v=b.view();v.put32(0x7df0,v.u32(0x7df0)&~0x201U);
    for(unsigned k=0;k<13;++k) b.actor(k).put32(0x1a4,0);
    for(unsigned k=0;k<12;++k) {v.put32(0x11c+4*k,0);v.put32(0x160+4*k,0);}
    v.put32(0x14c,344);v.put32(0x150,344);
}
void readyEnemyTurn() {
    auto b=image();auto expected=b;BattlePersistentState game;BattleSchedulerMainWork work;work.stage=7;
    auto s=services(b,game);const auto buffer=enemyBody();unsigned starts=0,positions=0;
    std::vector<std::string> order;
    s.record=[&](const char* p) {order.emplace_back(p);};
    s.startScript=[&](unsigned bank,unsigned actor,int mode,int id) {
        require(bank==0 && actor==5 && mode==4 && id==48,"First normal enemy turn changed original script operands");
        require(b.view().u32(0x7dc0)==71 && b.view().u32(0x8058)==1 && !b.view().u64(0x8060)
            && b.view().i32(0x7e80)==1 && !(b.actor(5).u32(0xbc)&0x2000000U),
            "Turn script did not start after pop/tick and before debt/result stores");
        ++starts;return startNativeBattleScript(b,buffer,bank,actor,mode,id);
    };
    s.checkEnemyPosition=[&] {
        require(starts==1 && b.view().i32(0x7e80)==0 && (b.actor(5).u32(0xbc)&0x2000000U),
            "Enemy position did not follow the actual turn debt/result writes");++positions;
    };
    stepBattleSchedulerMain(work,b,game,s);
    expectIdle(expected);expected.view().put32(0x7dc0,69);expected.actor(0).put32(0x408,16);
    expected.actor(5).put32(0x408,1584);expected.actor(5).put32(0x414,11);expected.actor(5).put32(0xbc,0x100000);
    require(b.words==expected.words && work.passes==1 && !work.stage && !starts,
        "First pass must preserve the entire image except idle/tick/gauge and enemy charge-start stores");
    stepBattleSchedulerMain(work,b,game,s);
    expected.view().put32(0x7dc0,70);expected.actor(0).put32(0x408,32);expected.actor(5).put32(0x410,16);
    expected.actor(5).put32(0xbc,0x200000);expected.view().put64(0x8060,6);expected.view().put32(0x805c,1);
    require(b.words==expected.words && work.passes==2 && !starts,
        "Second pass must finish enemy charge and enqueue it without starting a same-pass turn");
    stepBattleSchedulerMain(work,b,game,s);
    auto v=expected.view();v.put32(0x7dc0,71);v.put64(0x8060,0);v.put32(0x8058,1);v.put32(0x7e80,0);
    auto a=expected.actor(5);a.put32(0x19c,1);a.put32(0x174,UINT32_MAX);a.put32(0xbc,0x2200000);
    v.put64(0x81b8,nativeBattleScriptBufferHandle);v.put32(0x81c0,0);v.put32(0x8130,0);v.put32(0x81c8,0);
    const unsigned frame=0x81cc;v.put32(frame,0);v.put32(frame+4,4);v.put32(frame+8,0);
    for(unsigned off:{0xcU,0x10U,0x1cU,0x20U}) v.put32(frame+off,5);
    v.put32(frame+0x14,224);v.put32(frame+0x18,255);v.put64(frame+0x24,UINT64_MAX);
    require(b.words==expected.words && work.passes==3 && !work.stage && starts==1 && positions==1
        && !game.random.used() && buffer.references==1,"Third pass failed the real deferred mode4 start or changed unrelated state/RNG/ownership");
    const auto counter=std::find(order.begin(),order.end(),"BattleScaduleMain.CheckCounter.idle");
    const auto end=std::find(order.begin(),order.end(),"BattleScaduleMain.CheckBattleEnd.ongoing");
    const auto status=std::find(order.begin(),order.end(),"BattleScaduleMain.CheckChrStatusInterval.idle");
    require(counter<end && end<status && order.back()=="BattleScaduleMain.turnReturn",
        "Main ordering differs from Counter -> End -> status -> turn/position return");
}
void queueIdentityAndRings() {
    for(unsigned tail:{0U,12U}) {
        auto b=image();b.view().put32(0x805c,tail);auto expected=b;
        expected.view().put64(0x8060+tail*8,6);expected.view().put32(0x805c,(tail+1)%13);
        battleAddCommandQueue(b,5);require(b.words==expected.words,"Command append/wrap changed another queue word");
        const auto before=b.words;b.view().put32(0x8058,(tail+1)%13);
        const auto poppedIndex=b.words;battleAddCommandQueue(b,5);
        require(b.words==poppedIndex,"Physical queue duplicate must survive even outside head/tail interval");
        b.words=before;b.actor(12).put32(4,5);b.view().put64(0x8060+tail*8,13);
        const auto alias=b.words;battleAddCommandQueue(b,5);require(b.words==alias,"Queue identity uses actor +4, not portable handle identity");
    }
    auto b=image();const auto enemy=b.words;battleAddMenuQueue(b,5);
    require(b.words==enemy,"Enemy menu-queue append must return without inspecting tail ownership");
    b.view().put32(0x7fec,12);auto expected=b;expected.view().put64(0x7ff0+12*8,1);expected.view().put32(0x7fec,0);
    battleAddMenuQueue(b,0);require(b.words==expected.words,"Player menu queue did not append/wrap independently");
    const auto duplicate=b.words;battleAddMenuQueue(b,0);require(b.words==duplicate,"Menu queue duplicate partly changed its ring");
    b=image();b.view().put32(0x805c,13);const auto invalid=b.words;
    unsupported([&] {battleAddCommandQueue(b,5);});require(b.words==invalid,"Invalid ring owner must retain before source append");
}
void holdsAndIdleStores() {
    auto b=image();auto v=b.view();v.put8(0x6e0d,1);v.put8(0x7c4c,1);
    b.actor(0).put32(0xbc,0x1000000);BattlePersistentState game;auto s=services(b,game);BattleSchedulerMainWork work;
    auto expected=b;for(unsigned k=0;k<12;++k) {expected.view().put32(0x11c+4*k,0);expected.view().put32(0x160+4*k,0);}
    expected.view().put32(0x14c,360);expected.view().put32(0x150,360);
    expected.view().put32(0x7df0,expected.view().u32(0x7df0)&~0x205U);
    for(unsigned k=0;k<13;++k) expected.actor(k).put32(0x1a4,0);
    expected.actor(0).put32(0xa8,100);expected.actor(0).put32(0xbc,0);
    stepBattleSchedulerMain(work,b,game,s);
    require(b.words==expected.words && work.held && work.passes==1,
        "Held passes still run Calc/Counter/End, clear all absent hit words, and do not tick status or ATB");
}
void retainedOwners() {
    for(unsigned kind=0;kind<7;++kind) {
        auto b=image();BattlePersistentState game;auto s=services(b,game);BattleSchedulerMainWork work;work.stage=7;
        if(kind==0) b.actor(5).put32(0xbc,0x800000);
        if(kind==1) b.actor(5).put8(0,0);
        if(kind==2) b.actor(0).put32(0x138,24);
        if(kind==3) b.actor(0).put32(0x1b8,1);
        if(kind==4) b.actor(0).put32(0x9c,1U<<13); // Float/factors/Regen/control statuses are owned; automatic Reflect remains unsupported.
        if(kind==5) b.view().put32(0x15c,16);
        if(kind==6) b.actor(0).put32(0xb4,0x100); // Poison is implemented; petrification still requires its owner.
        unsupported([&] {stepBattleSchedulerMain(work,b,game,s);});
        require(work.stage==(kind==0?11U:kind==1?12U:14U) && !work.passes,
            "Unsupported counter/end/status owner was acknowledged or retained at a later phase");
        const auto before=b.words;const auto stage=work.stage;unsupported([&] {stepBattleSchedulerMain(work,b,game,s);});
        require(b.words==before && work.stage==stage && !work.passes && !game.random.used(),
            "Retried unsupported owner repeated timer/counter/tick mutation or consumed RNG");
    }
    auto b=image();BattlePersistentState game;auto s=services(b,game);BattleSchedulerMainWork work;work.stage=7;
    b.view().put32(0x805c,1);b.view().put64(0x8060,6);b.actor(5).put32(0xbc,0x200000);
    unsigned starts=0;s.startScript=[&](unsigned,unsigned,int,int) {++starts;return false;};
    unsupported([&] {stepBattleSchedulerMain(work,b,game,s);});
    require(work.stage==21 && starts==1 && b.view().i32(0x7e80)==0 && b.view().i32(0x7dc0)==69,
        "Missing position owner must retain after a rejected turn start and its mandatory counter stores");
    const auto pending=b.words;unsupported([&] {stepBattleSchedulerMain(work,b,game,s);});
    require(b.words==pending && starts==1 && !work.passes,"Position retry replayed a script start or turn debit");
    s.checkEnemyPosition=[] {};stepBattleSchedulerMain(work,b,game,s);
    require(b.words==pending && work.passes==1 && !work.stage,"Resolved position owner failed to complete the retained pass exactly once");
}
void deathHookOrdering() {
    auto b=image();b.actor(0).put32(0xbc,0x10000000);b.actor(5).put32(0xbc,0x10000000);
    BattlePersistentState game;auto s=services(b,game);BattleSchedulerMainWork work;work.stage=7;
    std::vector<unsigned> starts;bool block=true;unsigned executions=0;
    s.startScript=[&](unsigned bank,unsigned actor,int mode,int id) {
        require(bank==0 && mode==3 && id==(actor?48:-1) && !(b.actor(actor).u32(0xbc)&0x10000000U),
            "Death hook arguments or preceding result-bit clear differ");
        starts.push_back(actor);if(actor==5 && block) throw Unsupported("Pending death script owner");return actor==5;
    };
    s.executeScript=[&] {require(b.actor(5).u32(0xc0)&0x200U,"Death act-bit must precede script execution");++executions;return true;};
    unsupported([&] {stepBattleSchedulerMain(work,b,game,s);});
    require(work.stage==9 && work.nextActor==5 && starts==std::vector<unsigned>{0,5} && !executions,
        "Death script start must retain without clearing/skipping the next actor");
    const auto retained=b.words;block=false;stepBattleSchedulerMain(work,b,game,s);
    auto expected=b;expected.words=retained;expected.actor(5).put32(0xc0,expected.actor(5).u32(0xc0)|0x200U);
    require(b.words==expected.words && work.passes==1 && starts==std::vector<unsigned>{0,5,5} && executions==1,
        "Yielded death hook must return before Counter/End/status/ATB and preserve the cleared hook flag");
}
void signedGaugeAndQueuePop() {
    for(int unit:{-9,-8,-1,0,7,8,90}) {
        auto b=image();BattlePersistentState game;auto s=services(b,game);BattleSchedulerMainWork work;work.stage=22;work.nextActor=5;
        // This isolated ATB entry bypasses CalcBattleFieldParam: supply its
        // neutral speed result explicitly instead of reading random bytes.
        b.view().put32(0x130,0);b.view().put32(0x148,0);
        b.view().put32(0x7de0,std::uint32_t(unit));stepBattleSchedulerMain(work,b,game,s);
        require(b.actor(5).i32(0x414)==unit/8 && b.actor(5).i32(0x408)==1584 && work.passes==1,
            "Enemy charge threshold must divide the signed time unit toward zero");
    }
    auto b=image();BattlePersistentState game;auto s=services(b,game);BattleSchedulerMainWork work;work.stage=22;
    b.view().put32(0x148,0);
    b.view().put32(0x130,std::uint32_t(-200));stepBattleSchedulerMain(work,b,game,s);
    require(b.actor(0).i32(0x408)==0 && b.actor(5).i32(0x408)==1584,"Negative side speed must clamp to zero only on that side");
    b=image();b.actor(0).put8(0,0);b.view().put32(0x805c,1);b.view().put64(0x8060,1);b.actor(0).put32(0xbc,0x200000);
    work={};work.stage=16;s=services(b,game);s.startAction=[&](unsigned actor,int action,bool quiet) {
        require(actor==0 && action==10 && !quiet,"Queued absent player changed original action dispatch");
    };s.checkEnemyPosition=[] {};stepBattleSchedulerMain(work,b,game,s);
    require(b.actor(0).i32(0x19c)==1 && (b.actor(0).u32(0xbc)&0x2000000U) && work.passes==1,
        "Queue pop must use eligibility without adding a synthetic actor-presence guard");
}
}
int main() {
    unsigned passed=0;
    try {
        for(const auto test:{readyEnemyTurn,queueIdentityAndRings,holdsAndIdleStores,retainedOwners,deathHookOrdering,signedGaugeAndQueuePop}) {
            test();++passed;
        }
        std::cout<<passed<<" grouped first-turn/ring/hold/retention/death/signed-ATB contracts, 0 failures; no new ARM vectors\n";
        return 0;
    } catch(const std::exception& e) {std::cerr<<"Scheduler turn contract failed after "<<passed<<" groups: "<<e.what()<<'\n';return 1;}
}
