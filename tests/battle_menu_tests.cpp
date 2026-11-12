#include "battle_menu.h"
#include <iostream>
using namespace seraph;
namespace {
void require(bool b,const char* s) {if(!b) throw std::runtime_error(s);}
template<class F> void unsupported(F f) {try{f();}catch(const Unsupported&){return;}throw std::runtime_error("Expected explicit callee boundary");}
BattleState state() {
    BattleState b;auto v=b.view();v.put8(0x6e0c,1);v.put32(0x6dfc,2);v.put32(0x7fec,1);v.put64(0x7ff0,battleActorHandle(0));
    auto a=b.actor(0);a.put32(0x10,0);a.put32(0xbc,0x80000);a.put32(0x30,63);
    for(unsigned i=0x474;i<0x4d4;++i) a.put8(i,0xcd);
    a.put8(0x473,0xef);a.put8(0x4d4,0xab);a.put32(0x2b4,1);a.put32(0x2b8,UINT32_MAX);a.put8(0x3b5,1);
    return b;
}
BattlePersistentState game() {
    BattlePersistentState g;g.members.emplace(0,MemberStatusImage{});
    auto m=g.members.at(0).view();m.put16(0x412,4);
    for(unsigned i=0;i<4;++i) m.put16(0x414+2*i,i+1);
    for(int i=1;i<=4;++i) g.commands.emplace(i,BattleCommandImage{});return g;
}
void startOrderAndMasks() {
    auto b=state();auto g=game();auto a=b.actor(0);
    a.put32(0xb8,0xffffffff);a.put32(0xc0,0xffffffff);
    BattleMenuServices s;std::vector<int> calls;
    s.clearWaitEffect=[&](unsigned slot){require(slot==0 && !a.i32(0x638) && !a.i32(0x500) && !(a.u32(0xb8)&0x200000),"Song clear order");calls.push_back(1);};
    s.waitAnimation=[&](unsigned){throw std::runtime_error("Protected stance unexpectedly reset");};
    s.reserveSE=[&](int id){require(id==9,"Menu sound");calls.push_back(2);};s.initializeLists=[&]{calls.push_back(3);};
    startBattleMenu(b,0,s);
    require(calls==std::vector<int>{1,2,3} && a.u32(0xb8)==(0xffffffffU&~0x11a00000U) && a.u32(0xc0)==(0xffffffffU&~0x100100U),"Source stance mask/callback order");
    require(a.u8(0x473)==0xef && a.u8(0x4d4)==0xab && a.i32(0x30)==63,"Command clear crossed owner range");
    for(unsigned i=0x474;i<0x4d4;++i) require(!a.u8(i),"Command work not cleared");
    for(unsigned i=0x6fcc;i<0x79cc;++i) require(b.view().u8(i)==255,"Selection entries must be -1");
    for(unsigned i=0x79cc;i<0x7c4c;++i) require(!b.view().u8(i),"Selection enable bytes must be zero");
    require(b.view().u8(0x6e0d)==1 && b.view().i32(0x6e30)==4 && b.view().u64(0x6e20)==battleActorHandle(0),"Menu start actor/timer");
}
void queueAndDelay() {
    auto b=state();auto g=game();BattleMenuServices s;std::vector<std::string> phases;int waits=0,sounds=0,lists=0,soft=0,prepare=0;
    s.waitAnimation=[&](unsigned slot){require(slot==0,"Wait owner");++waits;};s.reserveSE=[&](int id){require(id==9,"Queue sound");++sounds;};
    s.initializeLists=[&]{++lists;};s.reserveSoft=[&](int a,int c){require(a==0 && c==0,"Menu soft keys");++soft;};
    s.record=[&](const char* p){phases.emplace_back(p);};s.prepareCommandList=[&]{++prepare;require(b.view().i32(0x6e80)==4 && b.view().i32(0x6e18)==1,"Prepared command data before widget");};
    stepBattleCommandMenu(b,g,{},s);
    require(waits==1 && sounds==1 && lists==1 && !soft && b.view().i32(0x7fe8)==1 && !b.view().u64(0x7ff0),"Queue must pop and start once without active-menu execution");
    for(int i=0;i<3;++i) stepBattleCommandMenu(b,g,{},s);
    require(!prepare && soft==3 && b.view().i32(0x6e30)==1,"Four-frame menu startup delayed incorrectly");
    stepBattleCommandMenu(b,g,{},s);
    require(prepare==1 && soft==4 && b.view().i32(0x6e30)==2 && b.view().i32(0x6e10)==4,"Menu state0 timing");
    require(phases==std::vector<std::string>{"BattleMain.GetMenuQueue","BattleMain.StartBattleMenu","BattleMenuExec.delay","BattleMenuExec.delay","BattleMenuExec.delay","BattleMenuExec.CheckBattleMenuCommand","BattleMenuExec.SetBtlPlayerAbility","BattleMenuExec.CheckBattleMenuCommand"},"Menu setup call order");
    stepBattleCommandMenu(b,g,{},s);unsupported([&]{stepBattleCommandMenu(b,g,{},s);});
    require(prepare==1 && waits==1 && lists==1,"Active menu repeated its preparation");
    // Pop only one entry per frame, even when that entry is null or disabled.
    b=state();b.view().put64(0x7ff0,0);b.view().put32(0x7fec,2);b.view().put64(0x7ff8,battleActorHandle(0));
    stepBattleCommandMenu(b,g,{},{});require(b.view().i32(0x7fe8)==1 && !b.view().u8(0x6e0d),"Null queue entry consumed its successor");
    b=state();b.actor(0).put32(0xb4,0x80);stepBattleCommandMenu(b,g,{},{});
    require(b.view().i32(0x7fe8)==1 && !b.view().u8(0x6e0d),"KO queue entry opened menu");
    b=state();b.view().put8(0x7d78,1);const auto before=b.words;stepBattleCommandMenu(b,g,{},{});require(b.words==before,"Bottom message must gate menu queue");
}
void abilityAndList() {
    auto b=state();auto g=game();auto a=b.actor(0);auto c=g.commands.at(1).view();
    c.put16(0x18,0x8000);a.put32(0xb4,0x80000000);require(!battleAbilityUsable(g,a,1),"Signed status-mask extension");
    a.put32(0xb4,0);c.put16(0x24,0x800);a.put32(0xb8,0x80000);a.put32(0x1fc,3);require(!battleAbilityUsable(g,a,1),"Focus cap");
    a.put32(0x1fc,2);require(battleAbilityUsable(g,a,1),"Focus below cap");
    c.put16(0x1a,4);a.put32(0x164,99);require(!battleAbilityUsable(g,a,1),"Missing weapon definition should contribute no type");
    g.items.emplace(2,BattleItemImage{});g.items.at(2).view().put8(0x10,34);a.put32(0x168,2);require(battleAbilityUsable(g,a,1),"Left-hand type shift must mask by31");
    a.put32(0x2b4,1);a.put32(0x2b8,1);a.put32(0x2bc,2);a.put32(0x2c0,UINT32_MAX);a.put8(0x3b5,0);a.put8(0x3b6,1);
    b.view().put32(0x6e94,0x12345678);checkBattleMenuCommands(b,g,0);
    require(b.view().i32(0x6e80)==3 && b.view().i32(0x6e88)==1 && !b.view().u8(0x6f85) && b.view().u8(0x6f86),"Duplicate/sealed menu entries");
    require(b.view().u8(0x6f87)==1 && b.view().u8(0x6f88)==1 && b.view().u32(0x6e94)==0x12345678,"Forced Defend/Change or unrelated tail");
    a.put32(0xb8,a.u32(0xb8)|0x20000U);checkBattleMenuCommands(b,g,0);require(b.view().u8(0x6f85)==1,"State-bit17 command override");
}
}
void actorSwitch() {
    // BattleMenuExec switch key (libjniproxy.so_new.c:66482): Sol's open menu goes to the
    // queue tail and the queued head (slot 1) opens; no flag / state 0 / empty queue leave state.
    const auto prepared=[]{auto b=state();auto v=b.view();v.put8(0x6e34,1);v.put8(0x6e0d,1);v.put32(0x6e18,1);v.put64(0x6e20,battleActorHandle(0));
        v.put32(0x7fe8,0);v.put32(0x7fec,1);v.put64(0x7ff0,battleActorHandle(1));auto n=b.actor(1);n.put32(4,1);n.put32(0xbc,0x80000);b.actor(0).put32(4,0);
        b.actor(0).put32(0xb8,0x2000000);return b;};
    auto b=prepared();BattleMenuServices s;std::vector<std::string> calls;
    s.reserveSE=[&](int id){calls.push_back("SE"+std::to_string(id));};
    s.endMenu=[&](bool ok){require(!ok,"Switch must cancel the menu");calls.push_back("End");b.view().put8(0x6e0d,0);b.view().put64(0x6e20,0);};
    s.waitAnimation=[&](unsigned slot){calls.push_back("Wait"+std::to_string(slot));};s.initializeLists=[&]{calls.push_back("Lists");};
    s.actorSwitch=[]{return true;};
    require(switchBattleMenuActor(b,s),"Enabled switch refused");
    require(calls==std::vector<std::string>{"SE1","End","Wait1","SE9","Lists","Wait0"},"Switch callback order");
    const auto v=b.view();
    require(v.u64(0x6e20)==battleActorHandle(1) && v.i32(0x7fe8)==1 && v.i32(0x7fec)==2 && !v.u64(0x7ff0) && v.u64(0x7ff8)==battleActorHandle(0),"Queue rotation differs");
    require(b.actor(0).i32(0x638)==1,"Switched-out stance pose");
    b=prepared();b.view().put8(0x6e34,0);auto before=b.words;require(!switchBattleMenuActor(b,s) && b.words==before,"Switch without flag");
    b=prepared();b.view().put32(0x6e18,0);before=b.words;require(!switchBattleMenuActor(b,s) && b.words==before,"State-0 menu switched");
    // A KO'd head is still popped (no menu opens) and Sol goes to the tail, as in the source.
    b=prepared();b.actor(1).put32(0xb4,0x80);calls.clear();require(switchBattleMenuActor(b,s),"KO head blocked the key path");
    require(calls==std::vector<std::string>{"SE1","End","Wait0"} && !b.view().u64(0x6e20) && b.view().u64(0x7ff8)==battleActorHandle(0),"KO head path differs");
    b=prepared();b.view().put32(0x7fec,0);before=b.words;require(!switchBattleMenuActor(b,s) && b.words==before,"Empty queue switched");
}
int main() {try{startOrderAndMasks();queueAndDelay();abilityAndList();actorSwitch();std::cout<<"4 grouped native menu startup/eligibility contracts, 0 failures\n";return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
