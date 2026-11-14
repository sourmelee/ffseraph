#include "battle_action_exec.h"
#include "battle_scheduler_start.h"
#include "battle_tables.h"
#include <iostream>
using namespace seraph;
namespace {
void check(bool ok,const char* text) {if(!ok) throw std::runtime_error(text);}
BattleState state() {
    BattleState b;for(unsigned i=0;i<13;++i) {b.actor(i).put32(4,i);b.view().put32(0x8138+4*i,UINT32_MAX);}
    b.view().put32(0x81c0,UINT32_MAX);b.view().put32(0x8130,1);b.actor(5).put8(0,1);b.actor(5).put32(0x14,1);return b;
}
void stackAndParent() {
    auto b=state();BattlePersistentState g;BattleActionServices s;unsigned hidden=0;s.hideStatus=[&](unsigned){++hidden;};
    setBattleStartAction(b,g,5,18,s);b.view().put32(0x81c4,1);
    check(hidden==1 && b.view().i32(0x8134)==1 && b.actor(5).i32(0x50c)==2,"Fresh action ownership");
    check(execBattleCharacterActions(b,g,5,s),"Enemy parent was not dispatched");
    check(b.actor(5).i32(0x608)==1 && b.actor(5).i32(0x510)==1 && b.actor(5).i32(0x528)==1 &&
        b.actor(5).i32(0x52c)==3 && b.actor(5).i32(0x530)==0 && hidden==1,
        "Nested push must increment OLD parent record and preserve child step0");
    resetBattleAction(b,5);check(b.actor(5).i32(0x608)==0 && b.actor(5).u8(0x504) && b.view().i32(0x8134)==1,"Nested pop lost parent");
    checkBattleActionWait(b);execBattleCharacterActions(b,g,5,s);
    check(b.actor(5).i32(0x508)==17 && b.actor(5).i32(0x50c)==0 && b.actor(5).i32(0x510)==0,
        "Enemy action-end replacement must clear parent sequence as original");
    b.actor(5).put8(0x506,1);b.view().put32(0x6ce8,1);b.view().put32(0x7df0,0x10001);
    resetBattleAction(b,5);check(!b.actor(5).u8(0x504) && !b.actor(5).u8(0x506) && !b.view().u32(0x6ce8) &&
        !b.view().u32(0x8134) && b.view().i32(0x8138)==-1 && b.view().u32(0x7df0)==1,"Final pop ownership/flags");
}
void enemyReturn() {
    auto b=state();BattlePersistentState g;BattleActionServices s;
    auto a=b.actor(5),v=b.view();a.put32(0xb4,0x80);
    s.hideStatus=[](unsigned){};
    unsigned fade=0,show=0;
    s.startEnemyReturn=[&](unsigned slot){check(slot==5,"Revival lost its actor");++fade;};
    s.setVisible=[&](unsigned slot,bool visible){check(slot==5&&visible,"Revival must show the original actor");++show;};
    setBattleStartAction(b,g,5,22,s);
    check(execBattleCharacterActions(b,g,5,s)&&fade==1&&show==0&&a.i32(0x510)==1,"Enemy return installs the palette before showing the actor");
    check(execBattleCharacterActions(b,g,5,s)&&show==1&&v.i32(0x7df8)==20&&(v.u32(0x7df4)&2U),
        "Showing a revived enemy starts the native 20-frame wait");
    v.put32(0x7df4,0);v.put32(0x7df8,0);
    check(execBattleCharacterActions(b,g,5,s)&&show==2&&!a.u8(0x504)&&!a.u32(0xb4),"Enemy return retires its action and clears KO");
}
void dependencyAndSequence() {
    auto b=state();BattlePersistentState g;BattleActionServices s;s.hideStatus=[](unsigned){};
    setBattleStartAction(b,g,5,18,s);b.view().put32(0x81c4,1);
    b.actor(5).put64(0x610,1);b.actor(0).put8(0x504,1);
    check(!execBattleCharacterActions(b,g,5,s) && b.actor(5).i32(0x608)==0 && !b.view().u64(0x6d70),
        "Original dependency must suspend and clear current actor at the normal epilogue");
    b.actor(0).put8(0x504,0);check(execBattleCharacterActions(b,g,5,s) && !b.actor(5).u64(0x610),"Finished dependency not cleared");
    b.view().put32(0x8130,99);check(!execBattleCharacterActions(b,g,5,s),"Lower sequence action ran early");
    b.view().put32(0x8130,3);b.actor(5).put32(0x528,2);
    bool retained=false;try {execBattleCharacterActions(b,g,5,s);}catch(const Unsupported&) {retained=true;}
    check(retained && b.view().u64(0x6d70)==6,"Explicit dispatch boundary must retain its current actor");
}
void realPhysicalSwing() {
    auto b=state();BattlePersistentState g;g.random.inject({2,9999,0,0});
    auto a=b.actor(5),t=b.actor(0);t.put8(0,1);t.put64(8,1);g.members.emplace(0,MemberStatusImage{});
    for(auto x:{a,t}) {x.put32(0x2c,100);x.put32(0x30,100);x.put32(0x54,100);x.put32(0xa8,100);x.put32(0x140,32);x.put32(0x144,32);x.put32(0x148,100);x.put32(0x150,100);}
    a.put32(0x4c,12);a.put32(0x50,2);a.put8(0x628,1);a.put32(0xc0,0x800);a.put32(0x434,2);a.put64(0x448,1);a.put32(0x418,1);a.put32(0x46c,UINT32_MAX);
    BattleActionServices s;s.hideStatus=[](unsigned){};std::vector<std::string> order;
    s.setAnimation=[&](unsigned slot,int id){check(slot==5 && id==0 && b.view().u64(0x6d70)==6,"Attack pose must observe its current actor during dispatch");order.push_back("pose");};
    s.attackMotion=[&](unsigned){order.push_back("motion");};s.attackEffect=[&](unsigned,bool){order.push_back("effect");};
    setBattleStartAction(b,g,5,1,s);execBattleCharacterActions(b,g,5,s);
    check(!b.view().u64(0x6d70),"Completed attack dispatch must clear its current actor");
    check(t.i32(0x30)==100 && t.i32(0xc8)<0 && t.i32(0xcc)==0,"Swing must only write pending HP, never apply it");
    check(g.random.used()==4 && t.u64(0x4f0)==6 && t.i32(0x4f8)==1 && t.i32(0x4fc)==-1,"Swing random order or hit provenance");
    check(order==std::vector<std::string>{"pose","motion","effect"} && a.i32(0x510)==2 && a.i32(0x514)==1 && (b.view().u32(0x7df4)&8),"Swing effect ordering / continuation");
    execBattleCharacterActions(b,g,5,s);
    check(!a.u8(0x504) && b.view().u16(0x7db0)==0x101 && t.i32(0x30)==100,"Attack completion must request deferred damage phase");
}
void coverReaction(bool animated) {
    auto b=state();BattlePersistentState g;BattleActionServices s;
    auto covering=b.actor(2),target=b.actor(0);
    covering.put8(0,1);target.put8(0,1);target.put32(0xa0,1);
    covering.put64(0x4e0,battleActorHandle(5));covering.put64(0x4e8,battleActorHandle(0));
    b.actor(5).put8(0x628,animated?1:0);
    s.hideStatus=[](unsigned){};
    std::vector<std::string> order;
    s.coverPosition=[&](unsigned slot,bool home){
        check(home?slot==2:slot==0,"Cover must read the covering actor's home and the protected actor's current position");
        return home?std::array{425.75f,-17.75f}:std::array{412.5f,96.25f};
    };
    s.placeCover=[&](unsigned slot,std::array<float,2> p,int priority){
        check(slot==2,"Cover must move the covering actor");
        if(order.empty()) {
            check(p==std::array{396.5f,96.25f} && priority==2 && covering.u32(0xa0)==1,"Cover step did not take the protected actor's position, draw order and row");
            order.push_back("step in");
        } else {
            check(p==std::array{425.0f,-17.0f} && priority==4,"Cover return did not restore its truncated home position and natural order");
            order.push_back("return");
        }
    };
    s.setAnimation=[&](unsigned slot,int sequence){check(slot==2 && sequence==1,"Cover guard pose");order.push_back("pose");};
    s.waitAnimation=[&](unsigned slot){
        check(slot==2 && !covering.u8(0x504) && !covering.u64(0x4e0) && !covering.u64(0x4e8) && !covering.u32(0xa0),"Cover must clear both owners and restore row before wait pose");
        order.push_back("wait pose");
    };
    setBattleStartAction(b,g,2,13,s);
    b.view().put32(0x7df8,animated?7:3);
    check(execBattleCharacterActions(b,g,5,s) && covering.u32(0x510)==(animated?2U:1U),"Cover chose the wrong continuation for its attacker");
    check(b.view().i32(0x7df8)==(animated?7:15) && (b.view().u32(0x7df4)&2),"Cover must preserve a longer wait and schedule its frame gate");
    if(animated) {
        execBattleCharacterActions(b,g,5,s);
        check(covering.u32(0x510)==2 && order.size()==2,"Cover returned before an animated attacker released it");
        covering.put8(0x506,1);b.view().put32(0x6ce8,1);
        execBattleCharacterActions(b,g,5,s);
        check(covering.u32(0x510)==1 && order.size()==2,"Cover release must defer the return by one action tick");
    }
    execBattleCharacterActions(b,g,5,s);
    check(order==std::vector<std::string>{"step in","pose","return","wait pose"} && !b.view().u32(0x8134) && !b.view().u32(0x6ce8),"Cover did not release its pending action and wait ownership");
}
void fusionStart() {
    const std::array<std::pair<unsigned,int>,6> targets{{{0x4e,8},{0x0e,5},{6,4},{2,1},{0x10,11},{0x11,0}}};
    for(const auto [flags,mode]:targets) {
        auto b=state();BattlePersistentState game;BattleActionServices services;
        auto v=b.view(),a=b.actor(0);v.put32(0x6dfc,2);a.put8(0,1);
        game.commands[1]={};game.commands[5]={};game.magic[156].view().put8(0x44,flags);
        a.put32(0x418,1);a.put32(0x420,1);a.put32(0x424,42);a.put32(0x468,0);a.put64(0x448,battleActorHandle(5));
        std::vector<int> calls;
        services.hideStatus=[](unsigned){};
        services.checkEnemyPosition=[&]{calls.push_back(0);};
        services.checkFusion=[&](unsigned slot,int type,int id){
            check(slot==0&&id==(type==1?1:42),"Fusion must check the active command and spell");
            calls.push_back(type);return type==2?156:-1;
        };
        services.learnFusion=[&](unsigned slot,int id) {
            check(slot==0&&id==156&&(a.u32(0xc0)&0x8000000U)&&a.i32(0x418)==1,"Fusion learns before rewriting the pass");
            calls.push_back(3);
        };
        services.statusMessage=[&](int id){check(id==0x153&&a.i32(0x418)==5,"Fusion learned message follows pass rewrite");calls.push_back(4);};
        services.playFusionEffect=[&](unsigned slot){
            check(slot==0&&a.i32(0x510)==501&&(v.u32(0x7df4)&0x10U),"Fusion flash and step precede effect");
            calls.push_back(5);
        };
        setBattleStartAction(b,game,0,10,services);
        check(execBattleCharacterActions(b,game,5,services)&&a.i32(0x510)==500&&
            a.i32(0x424)==156&&a.i32(0x47c)==156&&a.i32(0x434)==mode&&a.i32(0x490)==mode&&a.i32(0x468)==0&&
            a.u64(0x448)==battleActorHandle(5),"Fusion target, source mode and learned pass");
        v.put32(0x7df4,0);v.put32(0x50,0x42);
        check(execBattleCharacterActions(b,game,5,services)&&a.i32(0x510)==502&&v.u32(0x7df4)==0x18U&&
            v.u32(0x50)==0x43U&&v.i32(0x54)==255&&v.i32(0x58)==255&&v.i32(0x5c)==0&&
            v.i32(0x60)==0xb0&&v.i32(0x64)==1&&v.i32(0x68)==1,"Fusion flash or scheduler gates differ from original");
        v.put32(0x7df4,0);
        check(execBattleCharacterActions(b,game,5,services)&&a.i32(0x510)==1&&v.u32(0x50)==0x40U&&
            calls==std::vector<int>{0,1,2,3,4,5},"Fusion must clear flash and return to the ordinary cast");
    }
}
}
int main() {try {stackAndParent();enemyReturn();dependencyAndSequence();realPhysicalSwing();coverReaction(false);coverReaction(true);fusionStart();std::cout<<"7 grouped native action stack/dependency/physical/Cover/Fusion/revival contracts passed; isolated presentation hooks\n";return 0;}
catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
