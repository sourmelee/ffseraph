#include "battle_counter.h"
#include <iostream>
#include <vector>

using namespace seraph;
namespace {
void require(bool ok,const char* why) {if(!ok) throw std::runtime_error(why);}
template<class F> void boundary(F&& f) {
    try {f();}catch(const Unsupported&) {return;}
    throw std::runtime_error("Expected explicit counter callee boundary");
}
BattleState state() {
    BattleState b;
    for(unsigned slot=0;slot<13;++slot) {auto a=b.actor(slot);a.put32(4,slot);a.put32(0x1a4,0x100+slot);}
    auto sol=b.actor(0);sol.put8(0,1);sol.put64(8,1);sol.put32(0x18,0);sol.put32(0x30,63);
    sol.put32(0xbc,0x800000);sol.put32(0x1a4,0x301);sol.put64(0x4f0,battleActorHandle(5));
    auto enemy=b.actor(5);enemy.put8(0,1);enemy.put32(0x14,1);enemy.put32(0x30,43);
    return b;
}
BattlePersistentState persistent(int chance=0) {
    BattlePersistentState g;g.members.emplace(0,MemberStatusImage{});g.members.at(0).view().put32(0x13c,chance);
    g.random.inject({25,10,99});return g;
}
void firstHitNoCounter() {
    auto b=state();b.actor(0).put32(0x18,UINT32_MAX);auto expected=b;
    auto g=persistent(50);g.random.inject({75});unsigned hooks=0;BattleCounterServices services;
    services.startScript=[&](unsigned bank,unsigned slot,int mode,int id) {
        require(bank==0 && slot==0 && mode==1 && id==-1,"First hit hook owner/operands");
        require(!(b.actor(0).u32(0xbc)&0x800000U) && b.actor(0).u32(0x1a4)==0x301,"Hook must follow eligibility clear and precede hit cleanup");
        ++hooks;return false;
    };
    for(unsigned slot=0;slot<13;++slot) expected.actor(slot).put32(0x1a4,0);
    expected.actor(0).put32(0xbc,0);
    require(!checkBattleCounter(b,g,services) && hooks==1 && g.random.used()==1,"Failed50-percent passive roll must draw once and start no action");
    require(b.words==expected.words,"First-hit reaction scan changed unrelated state");
}
void resetAndEligibility() {
    auto b=state();auto g=persistent(100);b.view().put32(0x7df0,0x811);
    b.actor(0).put32(0xbc,0x1800000);b.actor(0).put32(0xa8,50);
    b.actor(2).put32(0xbc,0x1000000);b.actor(2).put32(0xa8,25); // absent old counter remains unchanged
    b.actor(5).put32(0xbc,0x1000000);b.actor(5).put32(0xa8,33);
    BattleCounterServices services;
    services.startScript=[&](unsigned,unsigned,int,int) {
        require(b.actor(0).i32(0xa8)==100 && b.actor(5).i32(0xa8)==100 && !(b.actor(5).u32(0xbc)&0x1000000U),"All present previous counters reset before first hook");
        require(b.actor(2).i32(0xa8)==25 && b.actor(2).u32(0xbc)==0x1000000U,"Absent previous counter must not reset");return false;
    };
    g.members.at(0).view().put32(0x13c,0);require(!checkBattleCounter(b,g,services),"Previous counter reset returned busy");
    require(b.view().u32(0x7df0)==0x810 && !b.actor(2).u32(0x1a4),"Original global flag mask/absent hit cleanup");
    for(unsigned status:{0x40U,0x80U,0x400U,0x800U,0x1000U,0x200U}) {
        b=state();g=persistent(100);b.actor(0).put32(0xb4,status);
        require(!checkBattleCounter(b,g,{}) && !g.random.used() && !b.actor(0).u32(0xbc),"Ineligible status ran a hook or passive roll");
    }
    b=state();b.actor(0).put32(0xb8,2);require(!checkBattleCounter(b,g,{}),"Stop without lock reacted");
    b=state();b.actor(0).put32(0xb8,0x10002);b.actor(0).put32(0xb4,0x200);g=persistent();unsigned calls=0;
    services.startScript=[&](unsigned,unsigned,int,int){++calls;return false;};
    require(!checkBattleCounter(b,g,services) && calls==1,"Status lock must permit Berserk/Stop reaction");
}
void hookYieldAndOrder() {
    auto b=state();auto g=persistent(100);b.actor(0).put32(0x1a4,0x302); // even a nonphysical hit runs the hook
    BattleCounterServices services;std::vector<std::string> calls;
    services.startScript=[&](unsigned,unsigned,int,int){calls.push_back("start");return true;};
    services.executeScript=[&]{
        require(b.actor(0).u32(0xbc)==0x1000000 && (b.view().u32(0x7df0)&0x201)==0x201,"Hook flags must precede synchronous VM execution");
        calls.push_back("exec");return true;
    };
    require(checkBattleCounter(b,g,services) && calls==std::vector<std::string>{"start","exec"} && !g.random.used(),"Hook must yield before passive Counter");
    require(b.actor(0).u32(0x1a4)==0x302 && b.actor(1).u32(0x1a4)==0x101,"Yield must retain current and later slot hits");

    b=state();g=persistent(100);calls.clear();b.actor(5).put32(0xbc,0x800000);b.actor(5).put64(0x4f0,1);
    services.executeScript=[&]{calls.push_back("exec");return false;};
    require(!checkBattleCounter(b,g,services) && calls==std::vector<std::string>{"start","exec"} && !g.random.used(),"Completed hook must suppress additional counters for this pass");
    require(b.actor(0).u32(0xbc)==0x1000000 && !b.actor(5).u32(0xbc) && !(b.view().u32(0x7df0)&0x201),"Completed pass retains result24 and clears eligibility/global reaction flags");
    for(unsigned slot=0;slot<13;++slot) require(!b.actor(slot).u32(0x1a4),"Completed hook pass left hit flags");
}
void passiveSuccess() {
    auto b=state();auto g=persistent(26);std::vector<std::string> calls;BattleCounterServices services;
    b.actor(0).put32(0x468,7);b.actor(0).put32(0x41c,1);b.actor(0).put32(0x420,7);
    b.view().put32(0x7d70,12);b.view().put32(0x7d74,13);
    services.startScript=[&](unsigned,unsigned,int,int){calls.push_back("hook");return false;};
    services.startAction=[&](unsigned slot,int action,bool keep) {
        const auto a=b.actor(0);require(slot==0 && action==10 && !keep,"Passive counter action operands");
        require(a.u64(0x448)==6 && a.i32(0x434)==4 && a.i32(0x418)==1 && !a.i32(0x41c) && a.i32(0x420)==1 &&
            !a.i32(0x468) && a.i32(0xa8)==50 && a.u32(0xbc)==0x1000000 && b.view().u32(0x7df0)==0x201,"Counter command stores must precede SetStartAction");
        calls.push_back("action");
    };
    services.counterMessage=[&](int id) {
        require(id==0x13a && b.view().i32(0x7d70)==12 && b.view().i32(0x7d74)==13,"Counter message must precede timer/icon reset");
        calls.push_back("message");b.view().put8(0x7c6c,1);
    };
    require(checkBattleCounter(b,g,services) && g.random.used()==1 && calls==std::vector<std::string>{"hook","action","message"},"Passive success call/RNG order");
    require(b.view().u64(0x7d70)==UINT64_MAX && b.view().u8(0x7c6c) && b.actor(0).u32(0x1a4)==0x301 && b.actor(12).u32(0x1a4)==0x10c,"Counter return must preserve unvisited hits and indefinite message");
}
void passiveFailureAndPostRollTarget() {
    auto b=state();auto g=persistent(25);BattleCounterServices services;services.startScript=[](unsigned,unsigned,int,int){return false;};
    require(!checkBattleCounter(b,g,services) && g.random.used()==1,"Passive threshold must use strict less-than");
    b=state();g=persistent(100);b.actor(5).put32(0xb4,0x80);
    require(!checkBattleCounter(b,g,services) && g.random.used()==1,"KO attacker must be rejected after the passive roll");
    b=state();g=persistent(100);b.actor(0).put32(0x1a4,0x300);
    require(!checkBattleCounter(b,g,services) && !g.random.used(),"Nonphysical hit must not roll passive Counter");
    b=state();g=persistent(100);
    services.startScript=[&](unsigned,unsigned,int,int){b.actor(0).put64(0x4f0,0);return false;};
    require(!checkBattleCounter(b,g,services) && g.random.used()==1,"Last attacker must be re-read after hook and RNG");
}
void missingOwnersAndAbsentAttacker() {
    auto b=state();auto g=persistent();boundary([&]{checkBattleCounter(b,g,{});});
    require(!b.actor(0).u32(0xbc) && b.actor(0).u32(0x1a4)==0x301,"Missing script service crossed the original hook boundary");
    b=state();g=persistent(100);b.actor(0).put64(8,0);BattleCounterServices services;services.startScript=[](unsigned,unsigned,int,int){return false;};
    boundary([&]{checkBattleCounter(b,g,services);});require(!g.random.used(),"Missing member fabricated a passive probability");
    b=state();g=persistent();b.actor(5).put8(0,0);unsigned hooks=0;
    services.startScript=[&](unsigned,unsigned,int,int){++hooks;return false;};
    require(!checkBattleCounter(b,g,services) && hooks==1,"Last-attacker presence is not an original reaction guard");
    b=state();b.actor(5).put32(0x14,0);hooks=0;
    require(!checkBattleCounter(b,g,services) && !hooks,"Same-side attacker must not run the counter hook");
}
}
int main() {
    try {
        firstHitNoCounter();resetAndEligibility();hookYieldAndOrder();passiveSuccess();passiveFailureAndPostRollTarget();missingOwnersAndAbsentAttacker();
        std::cout<<"6 grouped native CheckCounter contracts, 0 failures; original hook/passive RNG/cleanup order\n";return 0;
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
