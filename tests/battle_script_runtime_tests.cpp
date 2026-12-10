#include "battle_script_revival.h"
#include "battle_script_runtime.h"
#include "battle_script_visual.h"
#include "battle_action_exec.h"
#include "battle_equipment.h"
#include "battle_enemy_transform.h"
#include "battle_main.h"
#include "battle_message.h"
#include "battle_scheduler_start.h"
#include "battle_init.h"
#include "battle_script_visual.h"
#include "battle_spells.h"
#include "battle_script_physical.h"
#include "battle_tables.h"
#include "field_runtime.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <random>

using namespace seraph;
namespace {
void require(bool ok,const char* message) {if(!ok) throw std::runtime_error(message);}
template<class F> std::string unsupported(F call) {
    try {call();}catch(const Unsupported& e) {return e.what();}
    throw std::runtime_error("Expected an explicit native script boundary");
}
void le(Bytes& b,unsigned at,std::uint32_t n) {for(unsigned i=0;i<4;++i) b.data.at(at+i)=std::uint8_t(n>>(8*i));}
void be(Bytes& b,unsigned at,std::uint32_t n,unsigned count=4) {
    for(unsigned i=0;i<count;++i) b.data.at(at+i)=std::uint8_t(n>>(8*(count-i-1)));
}
BattleScriptBuffer script(const std::vector<std::uint8_t>& code,std::array<int,4> hooks={8,6,4,2}) {
    BattleScriptBuffer out;out.references=1;out.bytes.data.resize(4096);
    le(out.bytes,0,2);le(out.bytes,4,16);le(out.bytes,8,2048);le(out.bytes,12,4096);
    for(unsigned base:{16U,2048U}) {
        be(out.bytes,base,4);
        for(unsigned i=0;i<4;++i) be(out.bytes,base+4+2*i,std::uint32_t(hooks[i]),2);
        std::copy(code.begin(),code.end(),out.bytes.data.begin()+base+12);
    }
    return out;
}
BattleState image() {
    BattleState b;std::mt19937 random(74);for(auto& word:b.words) word=random();
    for(unsigned i=0;i<13;++i) {auto a=b.actor(i);a.put8(0,0);a.put32(4,i);}
    for(unsigned i:{0U,5U}) {
        auto a=b.actor(i);a.put8(0,1);a.put32(0x10,i?48:0);a.put32(0x14,i?1:0);
        a.put32(0x28,1);a.put32(0x2c,43);a.put32(0x30,43);a.put32(0x34,5);a.put32(0x38,5);
        a.put32(0xb4,0);a.put32(0xb8,0);a.put8(0x62f,0);
        a.put32(0x19c,0);
    }
    auto v=b.view();v.put32(0x81c0,UINT32_MAX);v.put32(0x8130,UINT32_MAX);
    v.put32(0x7df4,0);v.put32(0x7df8,0);v.put32(0x7e9c,0);v.put32(0x7df0,0);
    return b;
}
void expectStart(BattleState& expected,unsigned bank,unsigned actor,int mode,unsigned pc) {
    auto v=expected.view();auto a=expected.actor(actor);const int top=v.i32(0x81c0)+1;
    const unsigned at=0x81cc+0x2c*unsigned(top);
    v.put64(0x81b8,nativeBattleScriptBufferHandle);v.put32(0x81c0,std::uint32_t(top));
    v.put32(at,bank);v.put32(at+4,std::uint32_t(mode));
    v.put32(0x8130,v.u32(0x8130)+1U);v.put32(at+8,v.u32(0x8130));
    for(unsigned off:{0xcU,0x10U,0x1cU,0x20U}) v.put32(at+off,a.u32(4));
    v.put32(at+0x14,pc);v.put32(at+0x18,255);v.put64(at+0x24,UINT64_MAX);
    v.put32(0x81c8,0);a.put32(0x174,UINT32_MAX);
}
void entryFrames() {
    auto bytes=script({0xff});
    for(unsigned bank:{0U,1U}) for(int mode:{0,1,2,3,4,100}) for(bool confused:{false,true}) {
        auto b=image();b.view().put32(0x8130,UINT32_MAX);b.actor(5).put32(0x19c,UINT32_MAX);
        if(confused) b.actor(5).put32(0xb4,0x400);
        auto expected=b;expectStart(expected,bank,5,mode,bank?2060:28);
        if(bank==0 && mode==4 && !confused) expected.actor(5).put32(0x19c,0);
        unsigned gets=0;
        require(startNativeBattleScript(b,bytes,bank,5,mode,0,[&](const char* name) {
            require(std::string(name)=="BufferControl::Get","Start records a different buffer callee");++gets;
        }),"Supported native hook/main entry did not start");
        require(b.words==expected.words && gets==1 && bytes.references==1,"Start frame/sequence/wrap/owner or buffer ownership differs");
    }
    for(int top:{-1,0,30}) {
        auto b=image();b.view().put32(0x81c0,std::uint32_t(top));auto expected=b;
        expectStart(expected,0,5,100,28);
        require(startNativeBattleScript(b,bytes,0,5,100,0) && b.words==expected.words,"Last original stack frame or nested push differs");
    }
    auto b=image();b.view().put32(0x81c0,31);const auto full=b.words;unsigned gets=0;
    BattleScriptBuffer absent;
    require(!startNativeBattleScript(b,absent,0,99,100,-1,[&](const char*) {++gets;}) && b.words==full && !gets,
        "Full stack must reject before BufferGet/actor/id access");
    b=image();auto expected=b;expected.view().put64(0x81b8,nativeBattleScriptBufferHandle);
    require(!startNativeBattleScript(b,bytes,0,99,100,-1) && b.words==expected.words,"Absent record must still cache actual BufferGet handle");
    const auto negative=script({0xff},{-1,-1,-1,-1});b=image();expected=b;
    expected.view().put64(0x81b8,nativeBattleScriptBufferHandle);
    require(!startNativeBattleScript(b,negative,0,5,0,0) && b.words==expected.words,"Negative hook must reject without a frame push");
}
const std::vector<std::uint8_t> initCode={7,1,0x80,0,0,0xb,1,0,0,0,7,1,0x80,0,0,0xb,0,0,0,0,0xff};
void runNoDeath(BattleState b,const BattleScriptBuffer& bytes,int id,unsigned pc) {
    // Present KO actors are still found; an absent duplicate is not a match.
    b.actor(0).put32(0xb4,0xc0);b.actor(1).put32(0x10,0);b.actor(1).put8(0,0);
    require(startNativeBattleScript(b,bytes,0,5,0,id),"Actual init hook did not start");
    const auto refs=bytes.references;auto expected=b;
    expected.actor(0).put8(0x62f,1);expected.actor(5).put8(0x62f,1);
    expected.view().put32(0x81c0,UINT32_MAX);expected.view().put32(0x81e4,255);
    BattlePersistentState persistent;BattleScriptRuntimeWork work;std::vector<std::string> calls;
    require(!execNativeBattleScript(work,b,bytes,persistent,5,[&](const char* s) {calls.emplace_back(s);}),"Mode0 FF must return0");
    require(b.words==expected.words && work.completedFrames==1 && work.instructions==5 && work.trace.size()==5 && !work.active && !work.retainedBoundary,
        "No-death hook changed unrelated bytes, skipped an instruction or failed the real mode0 pop");
    require(b.view().u32(0x81e0)==pc && work.cursor==pc+21 && bytes.references==refs && !persistent.random.used(),
        "Completed frame PC must retain entry while local cursor advances; no buffer/RNG ownership changes");
    const int before[]={5,5,0,0,5},after[]={5,0,0,5,5};
    for(unsigned i=0;i<5;++i) require(work.trace[i].pc==pc+5*i && work.trace[i].owner==5 && work.trace[i].selected==before[i] &&
        work.trace[i].selectedAfter==after[i] && work.trace[i].completed,"Opcode order/owner or actual selected slot differs");
    const auto words=b.words;const auto trace=work.trace.size();
    require(!execNativeBattleScript(work,b,bytes,persistent,5) && b.words==words && work.trace.size()==trace,"Empty frame replayed a completed hook");
}
void noDeathOwnerAndRetainedFrame(const char* root) {
    const auto bytes=script(initCode);runNoDeath(image(),bytes,0,28);
    if(root) {
        BattleScriptBuffer retail;retail.references=1;retail.bytes=Bytes::load(std::filesystem::path(root)/"bsc.dat");
        const auto entry=mainEntry(retail.bytes,0,48);require(entry.record==6787 && retail.bytes.sbe16(entry.record)==67,"Actual enemy48 record/hook differs");
        require(std::equal(initCode.begin(),initCode.end(),retail.bytes.data.begin()+6854),"Actual retail init bytes differ");
        runNoDeath(image(),retail,48,6854);
        std::cout<<"RETAIL_BSC_INIT record6787 hook67 PC6854 ops07,0b,07,0b,ff; no-death actors5,0; owner5; selected5; real mode0 pop; savedPC6854;0 RNG\n";
        auto b=image();const auto before=b.words;BattleScriptRuntimeWork work;BattlePersistentState persistent;
        require(startNativeBattleScript(b,retail,0,0,100,1000),"Actual formation monitor failed to start");
        require(!work.instructions && b.actor(0).u8(0x62f)==0 && b.actor(5).u8(0x62f)==0 && before!=b.words,
            "Start must push the actual frame without executing an instruction");
        auto expected=b;expected.view().put32(0x81c0,UINT32_MAX);expected.view().put32(0x81e4,255);
        require(!execNativeBattleScript(work,b,retail,persistent,5) && b.words==expected.words && work.instructions==10 && work.completedFrames==1,
            "Actual formation monitor did not execute existing native IF/SELECT to its real pop");
        const unsigned pcs[]={108018,108026,108031,108052,108060,108065,108086,108094,108099,108120};
        for(unsigned i=0;i<10;++i) require(work.trace[i].pc==pcs[i] && work.trace[i].owner==0 && work.trace[i].completed,
            "Formation monitor entered a synthetic path or changed its owner");
        require(b.view().u32(0x81e0)==108018 && !persistent.random.used(),"Monitor pop saved a fabricated final PC or used RNG");
        std::cout<<"RETAIL_BSC_MONITOR mode100 PC108018 ten IF/SELECT/FF instructions; real native actors0,5; savedPC108018;0 RNG\n";
    }
}
void sharedBanksAndSuspension() {
    auto bytes=script({7,2,0,3,0,8,3,0,0,0,4,1,0,0,0,0,9,7,5,0x10,3,2,9,2,0,0,0,0,1,0,1,0,2,0xff});
    auto b=image();b.actor(5).put32(0xb4,1);b.view().put8(0x874f,0);b.view().put32(0x87dc,42);b.view().put32(0x7dec,0x80000000U);
    require(startNativeBattleScript(b,bytes,0,5,0,0),"Shared bank script did not start");
    auto expected=b;auto x=expected.view();x.put8(0x874f,1);x.put32(0x87dc,51);x.put32(0x7dec,0x80000008U);
    expected.actor(5).put32(0xb4,0);x.put32(0x81c0,UINT32_MAX);x.put32(0x81e4,255);
    BattlePersistentState persistent;BattleScriptRuntimeWork work;
    require(!execNativeBattleScript(work,b,bytes,persistent,5) && b.words==expected.words,"Supported VM banks/status did not synchronize precise native stores");
    // Read key0 from the current selected actor, preserving its signed raw
    // word. Life-key5 still uses the existing proven snapshot fallback.
    bytes=script({8,3,0,0,0,0,0,2,0,0,0,0,0xb,1,0,0,0,
        8,3,0,0,0,1,0,2,0,0,0,0,8,3,0,0,0,2,0,2,0,0,0,5,0xff});
    b=image();b.actor(5).put32(0x19c,0x80000000U);b.actor(0).put32(0x19c,0xfffffff4U);
    b.actor(0).put32(0x30,71);require(startNativeBattleScript(b,bytes,0,5,0,0),"Native turn-count script did not start");
    work={};expected=b;auto turns=expected.view();turns.put32(0x87cc,0x80000000U);
    turns.put32(0x87d0,0xfffffff4U);turns.put32(0x87d4,71);turns.put32(0x81dc,0);
    turns.put32(0x81c0,UINT32_MAX);turns.put32(0x81e4,255);
    require(!execNativeBattleScript(work,b,bytes,persistent,5) && b.words==expected.words && work.instructions==5 &&
        b.actor(5).i32(0x19c)==INT32_MIN && b.actor(0).i32(0x19c)==-12,
        "Native key0 must read selected actor signed turn count, preserve owner and keep life-key fallback unchanged");
    bytes=script({2,3,7,2,0,127,0,0xff});b=image();require(startNativeBattleScript(b,bytes,0,5,0,0),"Wait script did not start");
    work={};expected=b;expected.view().put32(0x7df4,2);expected.view().put32(0x7df8,3);
    expected.view().put32(0x81e0,30);expected.view().put32(0x81e4,2);
    require(execNativeBattleScript(work,b,bytes,persistent,5) && b.words==expected.words && !work.active && work.instructions==1,
        "Timer wait must yield/save PC without an invented frame countdown");
    b.view().put32(0x7df4,0);b.view().put32(0x7df8,0);expected=b;
    expected.view().put8(0x87cb,1);expected.view().put32(0x81e4,255);expected.view().put32(0x81c0,UINT32_MAX);
    require(!execNativeBattleScript(work,b,bytes,persistent,5) && b.words==expected.words && work.instructions==3 && work.completedFrames==1,
        "Resumed script must use external wait release and retain last saved PC on FF");
    bytes=script({0xf0,0xff});b=image();require(startNativeBattleScript(b,bytes,0,5,0,0),"Transition script did not start");work={};expected=b;
    for(unsigned i=0;i<4;++i) expected.view().put32(0x6dfc+4*i,i?0:6);
    expected.view().put32(0x81e0,29);expected.view().put32(0x81e4,0xf0);
    require(!execNativeBattleScript(work,b,bytes,persistent,5) && b.words==expected.words && b.view().i32(0x81c0)==0,
        "F0 must save continuation/return with frame alive, never declare victory or pop");
    require(!execNativeBattleScript(work,b,bytes,persistent,5) && b.view().i32(0x81c0)==-1 && work.completedFrames==1,
        "A returned frame must finish later before phase dispatch");
}
void unsupportedEndAndInstructionRetention() {
    BattlePersistentState persistent;
    for(auto code:std::vector<std::vector<std::uint8_t>>{{0x6e,0xff},{0x64,0,0,1,0xff},{7,1,0x80,1,0,0xff}}) {
        const auto bytes=script(code);auto b=image();require(startNativeBattleScript(b,bytes,0,5,0,0),"Boundary script did not start");
        BattleScriptRuntimeWork work;const auto error=unsupported([&] {execNativeBattleScript(work,b,bytes,persistent,5);});
        const auto words=b.words;const auto traces=work.trace.size();
        require(work.active && work.cursor==28 && work.instructions==0 && work.retainedBoundary && !work.trace.back().completed &&
            b.view().u32(0x81e0)==28 && b.view().u32(0x81e4)==code[0],"Unknown callee lost precise native PC/opcode or acknowledged completion");
        require(unsupported([&] {execNativeBattleScript(work,b,bytes,persistent,5);})==error && b.words==words && work.trace.size()==traces,
            "Retained unknown callee replayed a store, trace or isolated action callback");
    }
    for(int mode:{2,3,4,100}) {
        const auto bytes=script({mode==100?std::uint8_t(0xfe):std::uint8_t(0xff)});auto b=image();
        require(startNativeBattleScript(b,bytes,0,5,mode,0),"End boundary script did not start");
        b.actor(5).put32(0x19c,27);BattleScriptRuntimeWork work;
        const auto error=unsupported([&] {execNativeBattleScript(work,b,bytes,persistent,5);});
        require(b.view().i32(0x81c0)==0 && b.actor(5).i32(0x19c)==27 && !work.completedFrames &&
            error.find(mode==100?"END_TURN":"InitATBWait")!=std::string::npos,"Unported end lifecycle was faked or used selected actor instead of owner");
    }
    // Off-field suppresses ATB; a mode3 death call remains a distinct boundary.
    auto bytes=script({0xff});auto b=image();b.actor(5).put32(0xb8,0x400);
    require(startNativeBattleScript(b,bytes,0,5,3,0),"Death boundary did not start");BattleScriptRuntimeWork work;
    require(unsupported([&] {execNativeBattleScript(work,b,bytes,persistent,5);}).find("DeadBtlCharacter")!=std::string::npos,
        "Suppressed ATB incorrectly suppressed mode3 death lifecycle");
    b=image();b.actor(5).put32(0xc0,0x220);work={};
    require(startNativeBattleScript(b,bytes,0,5,3,0),"Death hook frame did not start");
    b.view().put32(0x81dc,0); // A different selected actor must not receive the death.
    std::vector<unsigned> calls;
    BattleScriptVisualServices services;
    services.finishScriptedDeath=[&](unsigned slot){
        require(slot==5&&(b.actor(slot).u32(0xc0)&0x200U)&&b.view().i32(0x81c0)==0,
            "END_ACTION finishes the original owner before clearing the hook or popping");
        calls.push_back(2);
    };
    require(!execNativeBattleScript(work,b,bytes,persistent,5,{}, {},[&](unsigned slot){
        require(slot==5,"END_ACTION resets the original owner's ATB");
        calls.push_back(1);
    },services)&&calls==std::vector<unsigned>{1,2}&&b.actor(5).u32(0xc0)==0x20&&
        b.view().i32(0x81c0)==-1&&work.completedFrames==1,"Death completion retires the hook exactly once");
    bytes=script({0xfe});b=image();require(startNativeBattleScript(b,bytes,0,5,0,0),"Mode0 END_TURN did not start");
    auto expected=b;expected.actor(5).put32(0x19c,0);expected.view().put32(0x81c0,UINT32_MAX);expected.view().put32(0x81e4,0xfe);work={};
    require(!execNativeBattleScript(work,b,bytes,persistent,5) && b.words==expected.words,"Mode0 END_TURN must clear owner turn count before real pop");
}
void effectActorRoles() {
    const auto bytes=script({
        0x1e,0,3,1,0,1,  // Base = resolved target at index var[1].
        0x1e,2,2,0,0,49, // A nonzero selector assigns the effect target.
        0x1e,0,1,0,0,99, // The party lookup misses and preserves the base.
        2,3,             // Force native frame persistence before using the roles.
        0x1b,1,0,3,0,25,0,255,
        0xff
    });
    auto b=image();auto v=b.view();
    auto enemy=b.actor(6);enemy.put8(0,1);enemy.put32(0x10,49);enemy.put32(0x14,1);
    v.put32(0x87d0,0);v.put32(0x7e9c,1);v.put64(0x7ea0,battleActorHandle(0));
    require(startNativeBattleScript(b,bytes,0,5,0,0),"Effect role script did not start");
    const std::string boundary="Native BattleScriptExec retained pc=28 opcode=30 owner=5 selected=5: Opcode 30 has not been reconstructed";
    auto legacy=b;BattlePersistentState legacyPersistent;BattleScriptRuntimeWork legacyWork;BattleScriptVisualServices legacyVisuals;
    legacyVisuals.retainEffectRoleBoundary=battleScriptEffectRoleLegacyBoundary("BattleScene retained "+boundary+": formation 160 from Map 2512");
    require(legacyVisuals.retainEffectRoleBoundary&&
        !battleScriptEffectRoleLegacyBoundary("BattleScene retained "+boundary+": before formation 160")&&
        unsupported([&]{execNativeBattleScript(legacyWork,legacy,bytes,legacyPersistent,5,{},{},{},legacyVisuals);})==boundary&&
        legacy.view().i32(0x81e8)==5&&legacy.view().i32(0x81ec)==5,
        "Archived SET_ROLE stop must retain the failed instruction and both role words");
    auto expected=b;
    expected.view().put32(0x81e8,0);expected.view().put32(0x81ec,6);
    expected.view().put32(0x7df4,2);expected.view().put32(0x7df8,3);
    expected.view().put32(0x81e0,48);expected.view().put32(0x81e4,2);
    BattlePersistentState persistent;BattleScriptRuntimeWork work;
    BattleScriptVisualServices visuals;unsigned effects=0;
    visuals.effect=[&](int base,int target,unsigned mode,bool hitOnly,unsigned kind,int id,unsigned variant,unsigned priority){
        require(base==0&&target==6&&mode==1&&!hitOnly&&kind==3&&id==25&&!variant&&priority==7,
            "The effect owner did not receive the assigned native roles");
        ++effects;
    };
    require(execNativeBattleScript(work,b,bytes,persistent,5,{},{},{},visuals)&&b.words==expected.words&&
        !effects&&work.instructions==4,"SET_ROLE changed state outside the effect roles before WAIT");
    v.put32(0x7df4,0);v.put32(0x7df8,0);expected=b;
    expected.view().put32(0x81c0,UINT32_MAX);expected.view().put32(0x81e4,255);
    require(!execNativeBattleScript(work,b,bytes,persistent,5,{},{},{},visuals)&&b.words==expected.words&&
        effects==1&&work.completedFrames==1&&!persistent.random.used(),"Effect roles did not survive the yield");
}
void battleEndingFlags() {
    const auto bytes=script({7,5,0,8,0,7,5,0x80,1,1,0});
    auto b=image();auto v=b.view();
    v.put32(0x7de8,0x80000002U);v.put32(0x7dec,0x11U);v.put8(0x6e7b,1);
    require(startNativeBattleScript(b,bytes,0,5,0,0),"Battle ending flags did not start");
    BattlePersistentState persistent;
    BattleScriptRuntimeWork work;
    const auto boundary=unsupported([&]{execNativeBattleScript(work,b,bytes,persistent,5);});
    require(boundary.find("BSC flag bank 5 key 8")!=std::string::npos&&!work.instructions,
        "Battle ending must retain the archived start-flag boundary");
    auto expected=b;
    expected.view().put32(0x7de8,0x80000102U);
    expected.view().put8(0x6e7b,0);
    expected.view().put32(0x81c0,UINT32_MAX);
    expected.view().put32(0x81e4,0);
    work={};
    BattleScriptVisualServices services;services.startFlags=true;
    require(!execNativeBattleScript(work,b,bytes,persistent,5,{},{},{},services)&&work.instructions==3&&
        work.completedFrames==1&&b.words==expected.words&&!persistent.random.used(),
        "Battle ending must set the start flag and clear the latch without changing other battle words");
}
void battleClearCommand() {
    const auto bytes=script({0x69,0});
    for(int selected:{2,13,-1}) {
        auto b=image();auto v=b.view();auto a=b.actor(2);
        BattlePersistentState persistent;
        a.put8(0,1);a.put32(4,2);a.put32(0x30,1);a.put32(0xb8,0);
        a.put32(0x98,1U<<16); // Script clearing is independent of ATB reset status immunity.
        a.put32(0xc0,0x1c);a.put32(0x408,500);a.put32(0x418,5);
        for(unsigned offset:{0x204U,0x20cU,0x214U})a.put64(offset,0x1234);
        for(unsigned head:{0x7fe8U,0x8058U}) {
            v.put32(head,0);v.put32(head+4,1);v.put64(head+8,battleActorHandle(2));
        }
        require(startNativeBattleScript(b,bytes,0,5,0,0),"Clear Command script did not start");
        v.put32(0x81dc,selected);
        BattleScriptRuntimeWork work;
        const auto boundary=unsupported([&]{execNativeBattleScript(work,b,bytes,persistent,5);});
        require(boundary.find("Opcode 105 has not been reconstructed")!=std::string::npos&&!work.instructions,
            "Unbound Clear Command must preserve its archived boundary");
        work={};
        BattleScriptVisualServices services;
        std::vector<unsigned> calls;
        services.clearWaitEffect=[&](unsigned slot) {
            require(slot==2&&!a.u64(0x204)&&!(a.u32(0xc0)&4U)&&!a.u64(0x418),
                "Clear Command must free the selected actor's boost effect after clearing its request");
            calls.push_back(1);
        };
        const auto init=[&](unsigned slot) {
            require(slot==2&&a.u32(0x30)==1&&!(a.u32(0xc0)&0x1cU)&&!a.u64(0x20c)&&!a.u64(0x214),
                "Clear Command must initialize ATB after clearing all boost timers");
            require(v.u32(0x7fe8)==1&&v.u32(0x8058)==1&&!v.u64(0x7ff0)&&!v.u64(0x8060),
                "Clear Command must remove the selected actor from both queues");
            calls.push_back(2);
            a.put32(0x408,0);
        };
        require(!execNativeBattleScript(work,b,bytes,persistent,5,{},{},init,services)&&
            work.instructions==2&&work.completedFrames==1&&!persistent.random.used(),
            "Clear Command must continue to the next opcode without another RNG draw or yield");
        require(selected==2?calls==std::vector<unsigned>{1,2}&&a.u32(0x408)==0:calls.empty()&&a.u32(0x408)==500,
            "Clear Command mutated the wrong selection");
    }
}
void battleMusicReservations() {
    BattlePersistentState persistent;
    const auto bytes=script({3,255,4,0xff});
    auto b=image();
    require(startNativeBattleScript(b,bytes,0,5,0,0),"Music script did not start");
    auto expected=b;
    expected.view().put32(0x81c0,UINT32_MAX);
    expected.view().put32(0x81e4,255);
    BattleScriptRuntimeWork work;
    BattleScriptVisualServices services;
    std::vector<unsigned> reservations;
    services.reserveBgm=[&](unsigned id){reservations.push_back(id);};
    require(!execNativeBattleScript(work,b,bytes,persistent,5,{},{},{},services)&&b.words==expected.words&&
        reservations==std::vector<unsigned>{255,0}&&work.instructions==3&&work.completedFrames==1&&!persistent.random.used(),
        "Battle music commands must reserve unsigned IDs, advance their own widths, and never yield");
}
void topMessagesAndSecondarySound() {
    BattlePersistentState persistent;
    for(const auto mode:{std::uint8_t(0),std::uint8_t(0x80)}) {
        const auto bytes=script({5,255,6,0x0c,0xff,0xfe,mode,2,0,0x0e,0x0d,0xff});
        auto b=image();auto v=b.view();v.put32(0x7de4,5);
        require(startNativeBattleScript(b,bytes,0,5,0,0),"Message script did not start");
        BattleScriptRuntimeWork work;BattleScriptVisualServices services;
        std::vector<unsigned> sounds;std::vector<int> textIds;
        services.secondarySound=[&](unsigned id){sounds.push_back(id);};
        services.topMessageText=[&](int id){textIds.push_back(id);return "text";};
        auto expected=b;auto first=expected.view();
        first.put8(0x7c6c,1);
        for(unsigned i=0;i<5;++i)first.put8(0x7c6d+i,"text"[i]);
        first.put32(0x7d70,mode?UINT32_MAX:12);first.put32(0x7d74,UINT32_MAX);
        first.put32(0x7df4,2);first.put32(0x81e0,37);first.put32(0x81e4,2);
        require(execNativeBattleScript(work,b,bytes,persistent,5,{},{},{},services) && b.words==expected.words &&
            sounds==std::vector<unsigned>{255,0} && textIds==std::vector<int>{-2} && work.instructions==4,
            "MSG/SE operand decoding, exact message bytes, timer, or secondary reservation differs");
        require(!pollBattleMainWait(b,{},{}) && !v.u32(0x7df4),"Zero timer wait did not release");
        expected=b;auto second=expected.view();second.put32(0x7d70,12);
        second.put32(0x7df4,0x100);second.put32(0x81e0,38);second.put32(0x81e4,0x0e);
        require(execNativeBattleScript(work,b,bytes,persistent,5,{},{},{},services) && b.words==expected.words &&
            work.trace.back().outcome==Outcome::yielded,"MSG_WAIT must convert a held timer and save its continuation");
        for(int i=12;i>0;--i){
            require(pollBattleMainWait(b,{},{}) && v.i32(0x7d70)==i,"Timed message must hold until its presentation timer expires");
            execBattleTopMessageTimer(b);
        }
        require(!pollBattleMainWait(b,{},{}) && !v.u32(0x7df4) && !v.u8(0x7c6c),"Expired message must release the scheduler wait");
        v.put8(0x7c6c,1);v.put32(0x7d70,72);v.put32(0x7d74,19);
        expected=b;auto closed=expected.view();closed.put8(0x7c6c,0);
        closed.put32(0x81c0,UINT32_MAX);closed.put32(0x81e4,255);
        require(!execNativeBattleScript(work,b,bytes,persistent,5,{},{},{},services) && b.words==expected.words &&
            work.completedFrames==1 && !persistent.random.used(),
            "MSG_CLOSE must clear only the active byte before script completion");
    }
    auto b=image();auto v=b.view();v.put8(0x7c6c,1);v.put32(0x7d70,UINT32_MAX);
    const auto wait=script({0x0e,0xff});
    require(startNativeBattleScript(b,wait,0,5,0,0),"Legacy message wait did not start");
    BattleScriptRuntimeWork work;
    require(execNativeBattleScript(work,b,wait,persistent,5) && v.i32(0x7d70)==-1 &&
        !pollBattleMainWait(b,{},{}) && v.u8(0x7c6c),"Unbound legacy MSG_WAIT must retain its archived behavior");

    for(const auto& code:std::vector<std::vector<std::uint8_t>>{
        {3,1,0xff},{4,0xff},{5,1,0xff},{6,0xff},{0x0c,0,1,0,0xff},{0x0d,0xff}}) {
        const auto bytes=script(code);b=image();work={};
        require(startNativeBattleScript(b,bytes,0,5,0,0),"Legacy presentation boundary did not start");
        const auto error=unsupported([&]{execNativeBattleScript(work,b,bytes,persistent,5);});
        require(error.find("Opcode "+std::to_string(code.front())+" has not been reconstructed")!=std::string::npos &&
            work.cursor==28 && !work.instructions && !work.trace.back().completed,
            "Unbound presentation services must retain the exact archived opcode boundary");
    }
    const auto message=script({0x0c,0,1,0,0xff});b=image();work={};
    require(startNativeBattleScript(b,message,0,5,0,0),"Oversized message script did not start");
    auto expected=b;expected.view().put32(0x81e4,0x0c);
    BattleScriptVisualServices services;services.topMessageText=[](int){return std::string(256,'x');};
    require(unsupported([&]{execNativeBattleScript(work,b,message,persistent,5,{},{},{},services);}).find("256-byte")!=std::string::npos &&
        b.words==expected.words && work.cursor==28 && !work.instructions,"Invalid message text must retain the exact instruction without committing message bytes");
}
void truncatedPresentationInstructions() {
    for(const auto& code:std::vector<std::vector<std::uint8_t>>{{3,255},{4},{5,255},{6},{0x0c,0,1,0},{0x0d},{0x0e}}) {
        Bytes bytes;bytes.data=code;ScriptMachine machine(bytes,0,0,bytes.data.size());State state;
        unsigned calls=0;
        state.reserveBgm=state.secondarySound=[&](unsigned){++calls;};
        state.topMessage=[&](int,int){++calls;};
        state.closeTopMessage=state.waitTopMessage=[&]{++calls;};
        bool failed=false;
        try{machine.step(state);}catch(const std::runtime_error&){failed=true;}
        require(failed && !calls && !state.pending && machine.pc()==0,"Truncated presentation instruction must fail before its service or wait mutation");
    }
}
void stealActorParameters() {
    std::vector<std::uint8_t> code{0x0b,2,0,0,48}; // Select monster 48.
    const auto copyParameter=[&](unsigned dst,unsigned key){
        code.insert(code.end(),{8,3,0,0,0,std::uint8_t(dst),0,2,0,0,std::uint8_t(key>>8),std::uint8_t(key)});
    };
    copyParameter(0,110);copyParameter(1,111);copyParameter(2,112);copyParameter(3,275);
    code.insert(code.end(),{0x0b,0,0,0,0}); // Restore selected owner.
    copyParameter(4,110);copyParameter(5,111);copyParameter(6,112);copyParameter(7,275);copyParameter(8,2);
    code.push_back(0xff);
    const auto bytes=script(code);
    auto b=image();b.actor(0).put64(8,1);
    BattlePersistentState game;auto monster=game.monsters[48].view();
    monster.put16(0x44,0xfffd);monster.put8(0x3f,251);monster.put32(0x14,123456);
    game.members[0].view().put32(0x19c,200);
    require(startNativeBattleScript(b,bytes,1,0,4,0),"Start native actor-parameter script");
    const auto input=b;
    BattleScriptRuntimeWork work;
    require(unsupported([&]{execNativeBattleScript(work,b,bytes,game,5);}).find("Actor parameter 110")!=std::string::npos,
        "Old actor-parameter boundary remains available without the steal owner");
    b=input;work={};BattleScriptVisualServices services;services.steal=true;
    require(!execNativeBattleScript(work,b,bytes,game,5,{},{},{},services)&&work.completedFrames==1,
        "Native actor-parameter script reached the original end");
    const std::array<int,9> expected{-3,251,123456,0,0,0,0,200,1};
    for(unsigned i=0;i<expected.size();++i)
        require(battleScriptVariable(b,int(i))==expected[i],"Steal parameter signedness, owner, or fallback differs");
    require(!game.random.used(),"Steal parameter reads do not use RNG");
}
void stealAttackAwards() {
    const auto attack=[](int what){return script({0x6e,5,0,0,0,0,100,0,std::uint8_t(what),0xff});};
    auto seed=image();
    auto monster=seed.actor(6);monster.put8(0,1);monster.put32(0x10,49);monster.put32(0x14,1);
    auto v=seed.view();
    v.put32(0x7e10,90);v.put32(0x7e14,91);v.put32(0x7e9c,3);
    v.put64(0x7ea0,battleActorHandle(5));v.put64(0x7ea8,battleActorHandle(6));v.put64(0x7eb0,battleActorHandle(6));
    v.put32(0x7f08,1);v.put64(0x7f10,battleActorHandle(0)); // Deliberately different chosen list.
    BattlePersistentState game;
    game.monsters[48].view().put32(0x14,3);game.monsters.at(48).view().put16(0x44,12);
    game.monsters[49].view().put32(0x14,133);game.monsters.at(49).view().put16(0x44,44);
    game.items[12];game.items[44];
    FieldItemInventory bag;FieldMoney money{{17,100},1};
    std::vector<std::pair<int,int>> additions;
    BattleScriptVisualServices services;services.steal=true;services.money=&money;
    services.addItem=[&](int id,int count){additions.emplace_back(id,count);addEquipmentInventoryItem(bag,game,id,count);};
    auto b=seed;
    const auto run=[&](int what,int selected=0){
        const auto bytes=attack(what);BattleScriptRuntimeWork work;
        require(startNativeBattleScript(b,bytes,1,0,4,0),"Start native loot script");
        b.view().put32(0x81dc,selected);
        require(!execNativeBattleScript(work,b,bytes,game,5,{},{},{},services)&&work.completedFrames==1
            && work.trace.at(0).next==work.trace.at(0).pc+9,"ATK_STEAL packet length and original END");
    };
    bag.counts[0][44]=98;bag.slots[0][7]=44;
    run(2);
    require(additions==std::vector<std::pair<int,int>>{{12,1},{44,1},{44,1}},
        "Steal must award each resolved target in order, including a repeated handle");
    require(b.view().i32(0x7e14)==44&&b.view().i32(0x7e10)==90&&money.wallets[1]==100
        && bag.counts[0][12]==1&&bag.counts[0][44]==99&&bag.slots[0][0]==12,
        "Steal writes the last item and uses the persistent bag cap");
    require(b.actor(5).u32(0xc0)==seed.actor(5).u32(0xc0)&&b.actor(6).u32(0xc0)==seed.actor(6).u32(0xc0),
        "The script owns the already-stolen flags");
    b=seed;run(1);
    require(b.view().i32(0x7e10)==33&&b.view().i32(0x7e14)==91&&money.wallets==std::array<std::int32_t,3>{17,167}
        && additions.size()==3,"Pickpocket uses per-target C division, minimum one gil, and the active wallet");
    b=seed;run(2,255);
    require(b.view().i32(0x7e14)==91&&additions.size()==3,"Null selected actor must consume the packet without an award");
    b=seed;run(3);
    require(b.view().i32(0x7e10)==90&&b.view().i32(0x7e14)==91&&money.wallets[1]==167,
        "An unrecognized award kind does not change either result word");
    b=seed;b.view().put64(0x7ea8,0);
    const auto bytes=attack(2);BattleScriptRuntimeWork work;
    require(startNativeBattleScript(b,bytes,1,0,4,0),"Start invalid resolved loot script");
    require(unsupported([&]{execNativeBattleScript(work,b,bytes,game,5,{},{},{},services);}).find("BSC steal requires a resolved actor")!=std::string::npos
        && work.instructions==0 && b.view().i32(0x7e14)==91 && additions.size()==3,
        "A missing resolved target must retain the packet before awarding an earlier target");
    require(!game.random.used(),"The scripted attack leaf never rolls the steal chance");
}
void actorScalarBank() {
    struct Probe {unsigned key,offset;bool writable=true;};
    // Cross-check ffd.battle.bsc_exec._PLAIN and _SET_PLAIN independently of
    // the installed field table. Patterned signed words expose aliasing.
    const Probe probes[]{
        {0,0x19c},{1,0x1a0},{2,0x28},{3,0x2c},{4,0x34},{5,0x30,false},{6,0x38},
        {11,0x4c},{12,0x54},{13,0x58},{14,0x5c},{15,0x60},{16,0x64},{17,0x3c},
        {18,0x40},{19,0x48},{20,0x44},{21,0x68},{22,0x148},{23,0x150},{24,0x138},
        {25,0x140},{26,0x144},{27,0x14c},{50,0xa0,false},{51,0x14,false},
        {53,0x174},{54,0xa4},{55,0x4,false},{100,0xc8},{101,0xd0},{102,0xcc},{103,0xd4}
    };
    for(const auto& probe:probes) for(int slot:{0,5}) {
        auto b=image();
        auto actor=b.actor(unsigned(slot));
        actor.put32(probe.offset,0x88765432U+probe.key);
        require(battleScriptActorParameter(b,slot,probe.key)==actor.i32(probe.offset),"Original actor scalar signed read");
        if(probe.writable) {
            for(std::int32_t value:{-77,29}) {
                auto expected=b;
                expected.actor(unsigned(slot)).put32(probe.offset,std::uint32_t(probe.key<100?std::max(0,value):value));
                setBattleScriptActorParameter(b,slot,probe.key,value);
                require(b.words==expected.words,"Scalar write must update only the original word and clamp by key");
            }
        } else if(probe.key==50) {
            // 0.1.216: BSC_SetParamValue case 0x32 (c:102938), row = value & 1, then SetPlayerBasePos.
            const auto base=actor.u32(0x63c);setBattleScriptActorParameter(b,slot,50,57);
            require(actor.u32(0xa0)==1&&(actor.i32(0x14)==1?actor.u32(0x63c)==base:actor.u32(0x63c)==412U+12U*actor.u32(4)),
                    "Row write: bit 0 of the value, then SetPlayerBasePos");
        } else {
            const auto before=b.words;
            unsupported([&]{setBattleScriptActorParameter(b,slot,probe.key,57);});
            require(b.words==before,"Read-only or special callback leaves must keep the original guard");
        }
    }
    auto b=image();
    require(battleScriptActorParameter(b,-1,19)==0&&battleScriptActorParameter(b,13,22)==0,
            "Invalid selection read must return zero");
    require(!battleScriptActorParameter(b,4,19)&&!battleScriptActorParameter(b,0,52),
            "Absent slot and persistent-member leaves retain their separate boundaries");
    const auto before=b.words;
    setBattleScriptActorParameter(b,-1,19,21);setBattleScriptActorParameter(b,13,22,21);
    require(b.words==before,"Invalid selection writes must be ignored");
    require(unsupported([&]{setBattleScriptActorParameter(b,4,19,21);}).find("write 19")!=std::string::npos
            &&b.words==before,"Absent actor must retain the new scalar scope");
    const auto code=script({
        8,2,0,0,0,19,0,0,255,255,255,251,
        8,3,0,0,0,9,0,2,0,0,0,19,
        8,2,0,0,0,100,0,0,255,255,255,249,
        8,3,0,0,0,10,0,2,0,0,0,100,0xff
    });
    BattlePersistentState persistent;BattleScriptVisualServices visuals;visuals.actorFields=true;
    require(startNativeBattleScript(b,code,1,0,100,0),"Start actor scalar script");
    BattleScriptRuntimeWork work;
    require(!execNativeBattleScript(work,b,code,persistent,2,{}, {},{},visuals),"Actor scalar CALC must finish");
    require(battleScriptVariable(b,9)==0&&battleScriptVariable(b,10)==-7
            &&b.actor(0).i32(0x48)==0&&b.actor(0).i32(0xc8)==-7,
            "Consecutive CALCs must read live clamped/signed actor words");
}
void formulaAttackOwner() {
    // Restore 25% of each resolved target's max MP, with the rate in var5.
    const auto code=script({0x6e,4,1,1,1,0,5,1,0,0,2,0,0,0,4,0xff});
    auto b=image();auto v=b.view();BattlePersistentState persistent;BattleScriptRuntimeWork work;
    v.put32(0x7e9c,2);v.put64(0x7ea0,battleActorHandle(0));v.put64(0x7ea8,battleActorHandle(5));
    b.actor(0).put32(0x34,40);b.actor(5).put32(0x34,80);
    b.actor(0).put32(0xd0,0);b.actor(5).put32(0xd0,0);v.put32(0x87cc+5*4,25);
    require(startNativeBattleScript(b,code,0,5,0,0),"Formula script did not start");
    v.put32(0x81dc,UINT32_MAX);
    auto expected=b;auto final=expected.view();
    expected.actor(0).put32(0xd0,10);expected.actor(5).put32(0xd0,20);
    for(unsigned slot:{0U,5U}){auto a=expected.actor(slot);a.put32(0xbc,a.u32(0xbc)|0x29U);}
    final.put32(0x81c0,UINT32_MAX);final.put32(0x81e4,255);
    BattleScriptVisualServices services;services.formulaAttack=true;
    require(!execNativeBattleScript(work,b,code,persistent,5,{},{},{},services)&&b.words==expected.words&&
        work.trace.front().next==43&&work.trace.front().selectedAfter==-1&&!persistent.random.used(),
        "Formula decodes indirect rate, reads each resolved actor, and retains selection");
    const auto zero=script({0x6e,4,0,0,0,0,0,0,0,0,0,0,0,0,0,0xff});b=image();work={};persistent={};
    b.view().put32(0x7e9c,1);b.view().put64(0x7ea0,battleActorHandle(0));b.actor(0).put32(0xc8,1234);b.actor(0).put32(0xbc,0);
    require(startNativeBattleScript(b,zero,0,5,0,0),"Zero formula script did not start");
    b.view().put32(0x81dc,UINT32_MAX);
    require(!execNativeBattleScript(work,b,zero,persistent,5,{},{},{},services)&&
        b.actor(0).i32(0xc8)==1234&&(b.actor(0).u32(0xbc)&0x19U)==0x19U&&!persistent.random.used(),
        "Zero formula preserves pending HP while signaling the native result without advancing RNG");
    const auto unrelated=script({0x6e,1,0,0,0,0,0,0xff});b=image();work={};
    require(startNativeBattleScript(b,unrelated,0,5,0,0),"Unowned attack sub-op did not start");
    require(unsupported([&]{execNativeBattleScript(work,b,unrelated,persistent,5,{},{},{},services);}).find(
        "Opcode 110 has not been reconstructed")!=std::string::npos,"Formula leaves unrelated ATTACK boundaries intact");
    const auto finish=script({0xff});b=image();work={};
    require(startNativeBattleScript(b,finish,1,0,4,0),"Start finishing the scripted recovery");
    b.view().put32(0x7df4,8);services.formulaRecovery=true;
    require(!execNativeBattleScript(work,b,finish,persistent,5,{},{},{},services)&&
        b.view().i32(0x81c0)==-1&&b.view().u32(0x7df4)==8,
        "The native scheduler can retire the frame on the pass that queues a new effect wait");
}
void scriptedEscapeHandoff() {
    const auto code=script({7,5,0,6,0,0x18,1,0,0,255,8,0,0x1a,1,0xf2,0xff});
    auto b=image();auto v=b.view();BattlePersistentState game;BattleScriptRuntimeWork work;
    v.put32(0x7de8,0x10);v.put32(0xa8,0x50);
    require(startNativeBattleScript(b,code,1,0,4,0),"Start the escape handoff frame");
    BattleScriptVisualServices visuals;visuals.scriptEscape=true;
    require(execNativeBattleScript(work,b,code,game,5,{},{},{},visuals)&&v.u32(0x81e0)==2074&&
        v.u32(0x7de8)==0x50&&v.u32(0x7df4)==0x20&&v.u32(0xa8)==0x53&&v.u32(0xac)==0xffffffff&&
        v.u32(0xb0)==0xffffffff&&v.u32(0xb4)==0&&v.u32(0xb8)==255&&v.u32(0xbc)==8&&v.u32(0xc0)==8,
        "Authored escape flags, screen fade, and native wait owner");
    v.put32(0x7df4,0);
    require(!execNativeBattleScript(work,b,code,game,5,{},{},{},visuals)&&v.u32(0x81e0)==2075&&
        v.i32(0x6dfc)==5&&!v.i32(0x6e00)&&!v.i32(0x6e04)&&!v.i32(0x6e08)&&v.i32(0x81c0)==0,
        "F2 transfers to phase 5 with the authored following PC");
}
void scriptedFadeClear() {
    const auto code=script({0x19,0,0x19,1,0xff});
    auto b=image();
    auto v=b.view();
    v.put32(0x50,0x177);
    v.put32(0xa8,0x2bf);
    require(startNativeBattleScript(b,code,1,0,4,0),"Start screen fade cleanup script");
    auto expected=b;
    expected.view().put32(0x50,0x140);
    expected.view().put32(0xa8,0x280);
    expected.view().put32(0x81c0,UINT32_MAX);
    expected.view().put32(0x81e4,0xff);
    BattlePersistentState game;
    BattleScriptRuntimeWork work;
    BattleScriptVisualServices visuals;
    require(!execNativeBattleScript(work,b,code,game,5,{},{},{},visuals)&&
        b.words==expected.words&&work.instructions==3&&!game.random.used(),
        "FADE_CLEAR clears the low six screen effect bits and keeps the other owners");
}
void asmodaiFadeOrdinaryScript() {
    // Actual bank0/script132 bytes containing the PC17445 FADE_SCREEN instruction:
    // 18 00 01 00 ff 0a 00, followed by 1a 00.
    const auto code=script({0x18,0,1,0,255,10,0,0x1a,0,0xff});
    auto b=image();
    BattlePersistentState game;
    BattleScriptRuntimeWork work;
    require(startNativeBattleScript(b,code,0,5,4,0),"Ordinary Asmodai fade script frame did not start");
    BattleScriptVisualServices visuals;
    require(execNativeBattleScript(work,b,code,game,5,{},{},{},visuals),
        "Ordinary FADE_WAIT did not yield without the shared/escape visual gate");
    auto v=b.view();
    require((v.u32(0x50)&7U)==3&&
        v.u32(0x5c)==0&&v.u32(0x60)==255&&v.u32(0x64)==10&&v.u32(0x68)==10,
        "Ordinary FADE_SCREEN did not write the native 0x50 layer operands");
    require(v.u32(0x7df4)&0x10U,"FADE_WAIT 0 did not set the native 0x10 wait bit");
}
void otherValueBank() {
    Bytes program;
    const auto calc=[&](unsigned bank,unsigned key,unsigned operation,unsigned sourceBank,unsigned value){
        const auto at=unsigned(program.data.size());program.data.resize(at+12);
        program.data[at]=8;program.data[at+1]=std::uint8_t(bank);be(program,at+2,key);
        program.data[at+6]=std::uint8_t(operation);program.data[at+7]=std::uint8_t(sourceBank);be(program,at+8,value);
    };
    calc(6,4,0,0,0); // The captured stolen-item reset.
    calc(6,5,1,0,25);
    calc(6,2,0,6,5);
    calc(6,0,2,0,125);
    calc(6,100,0,0,0xffffffffU);
    calc(6,0x32,0,0,3); // Read-only time unit.
    calc(3,2,0,6,0x34);
    calc(3,3,0,6,0x66);
    calc(3,4,0,6,0x67);
    calc(3,5,0,6,99); // Unassigned keys read zero.
    program.data.push_back(0xff);
    const auto code=script(program.data);auto b=image();auto v=b.view();
    b.actor(0).put32(0x28,14);b.actor(5).put32(0x28,8);
    v.put32(0x7e14,51);v.put32(0x7e10,15);v.put32(0x7de0,6);v.put32(0x7dc0,24);
    require(startNativeBattleScript(b,code,0,5,0,0),"Other value script did not start");
    FieldMoney money{{99,100},1};BattleScriptVisualServices services;services.money=&money;
    BattleScriptRuntimeWork work;BattlePersistentState persistent;
    require(!execNativeBattleScript(work,b,code,persistent,5,{},{},{},services) && work.instructions==11 &&
        v.i32(0x7e14)==0 && v.i32(0x7e10)==40 && v.i32(0x7e08)==40 && v.i32(0x8bc4)==-1 &&
        v.i32(0x7de0)==6 && money.wallets==std::array<std::int32_t,3>{99,0} && !persistent.random.used(),
        "Other bank wrote the wrong results, wallet or clock");
    require(battleScriptVariable(b,2)==4 && battleScriptVariable(b,3)==11 &&
        battleScriptVariable(b,4)==8 && battleScriptVariable(b,5)==0,
        "Other bank derived values do not match the native VM");
}
void itemValueBank() {
    // Frozen ARM bank-4 observations. The active count is read directly and
    // assignment is reconciled with the current bag list by AddItem(id, 0).
    for(const auto [stock,destination,expected]:std::array<std::array<int,3>,4>{
            {{2,1,1},{1,0,0},{7,-4,0},{2,120,99}}}){
        const auto code=script({
            8,3,0,0,0,0,0,4,0x10,0,0,0,
            8,3,0,0,0,1,0,4,0x10,0,0,1,
            8,3,0,0,0,2,0,4,0,22,0,1,
            8,4,0x10,0,0,0,0,0,0,0,0,0,0xff});
        auto program=code;
        const auto body=mainEntry(program.bytes,0,0).record+8;
        be(program.bytes,unsigned(body+44),std::uint32_t(destination));
        auto b=image();b.actor(0).put32(0x470,22);
        BattlePersistentState game;game.items[22].view().put16(0x38,std::uint16_t(-15));
        FieldItemInventory bag;bag.activeBag=1;bag.counts[0][22]=12;
        bag.counts[1][22]=stock;bag.slots[1][2]=22;
        BattleScriptVisualServices services;services.inventory=&bag;
        BattleScriptRuntimeWork work;
        require(startNativeBattleScript(b,program,0,0,0,0),"Item value script did not start");
        execNativeBattleScript(work,b,program,game,5,{},{},{},services);
        require(work.completedFrames==1&&battleScriptVariable(b,0)==stock&&
            battleScriptVariable(b,1)==-15&&battleScriptVariable(b,2)==-15&&
            bag.counts[1][22]==expected&&bag.slots[1][2]==(expected?22:0)&&
            bag.counts[0][22]==12&&!game.random.used(),
            "BSC item reads, signed power, stock assignment and slot cleanup match ARM");
    }
}
void learnedCondition() {
    for(unsigned side:{0U,1U})for(unsigned kind:{0U,1U,2U})for(bool answer:{false,true}){
        const auto code=script({9,5,std::uint8_t(kind),0,62,0,3,0x52,0xff});
        auto b=image();auto a=b.actor(0);a.put64(8,8);a.put32(0x14,side);
        BattlePersistentState game;game.members[7].view().put8(0x30,4);
        BattleScriptVisualServices services;BattleScriptRuntimeWork work;
        const bool queriesMember=side==0&&kind<=1;
        unsigned calls=0;
        services.learned=[&](int member,unsigned type,int id){
            require(member==7&&type==kind&&id==62,"Learned check uses the persistent member and the decoded operands");
            ++calls;
            return answer;
        };
        require(startNativeBattleScript(b,code,0,0,0,0),"Learned-condition script did not start");
        execNativeBattleScript(work,b,code,game,5,{},{},{},services);
        require(calls==unsigned(queriesMember)&&bool(b.view().u32(0x7df4)&4U)==(queriesMember&&answer)&&
            !game.random.used(),"BSC learned condition follows the original branch without drawing RNG");
    }
}
void nativeGuardsAndUnboundedRun() {
    BattlePersistentState persistent;BattleScriptRuntimeWork work;BattleScriptBuffer absent;auto b=image();const auto empty=b.words;
    require(!execNativeBattleScript(work,b,absent,persistent,5) && b.words==empty,"Empty stack must return before touching the unloaded buffer");
    const auto bytes=script({0xff});require(startNativeBattleScript(b,bytes,0,5,0,0),"Guard frame did not start");
    b.view().put32(0x8130,1);const auto blocked=b.words;
    require(!execNativeBattleScript(work,b,absent,persistent,5) && b.words==blocked && work.trace.empty(),"Lower-priority top frame executed or touched its buffer");
    b.view().put32(0x8130,0);b.view().put32(0x81e0,0);const auto zero=b.words;
    require(!execNativeBattleScript(work,b,bytes,persistent,5) && b.words==zero && work.trace.empty(),"Zero saved PC must return without dispatch");
    std::vector<std::uint8_t> code;
    for(unsigned i=0;i<260;++i) code.insert(code.end(),{7,2,0,0,2});code.push_back(0xff);
    const auto many=script(code);b=image();require(startNativeBattleScript(b,many,0,5,0,0),"Long native frame did not start");work={};
    const auto flag=b.view().u8(0x874c);
    require(!execNativeBattleScript(work,b,many,persistent,5) && work.instructions==261 && work.completedFrames==1 &&
        b.view().u8(0x874c)==unsigned(flag!=0),"Native frame invented a commands-per-frame yield or altered original toggle semantics");
}
constexpr std::array<unsigned,4> byteFlagOffsets={0x6e0c,0x6e7b,0x6e7c,0x6e7d};
void globalByteFlags() {
    unsigned cases=0;
    // Get uses high nibble 8; Set uses bit15. Aliases therefore read false
    // before applying the action, even when the corresponding raw byte is set.
    for(unsigned high=8;high<=15;++high) for(unsigned index=0;index<4;++index)
    for(unsigned raw:{0U,1U,0x80U}) for(unsigned mode:{0U,1U,2U,3U,255U}) for(int selected:{-1,5}) {
        const auto bytes=script({7,5,std::uint8_t(high<<4),std::uint8_t(index),std::uint8_t(mode),0xff});
        auto b=image();b.view().put8(byteFlagOffsets[index],raw);
        require(startNativeBattleScript(b,bytes,0,5,0,0),"Global byte FLAG frame did not start");
        b.view().put32(0x81dc,std::uint32_t(selected));auto expected=b;
        const bool old=high==8 && raw!=0;
        const bool next=mode==0?true:mode==1?false:mode==2?!old:old;
        expected.view().put8(byteFlagOffsets[index],next);
        expected.view().put32(0x81c0,UINT32_MAX);expected.view().put32(0x81e4,255);
        BattlePersistentState persistent;BattleScriptRuntimeWork work;
        require(!execNativeBattleScript(work,b,bytes,persistent,5) && b.words==expected.words,
            "Global byte FLAG changed an adjacent byte, actor/control word or failed raw-byte canonicalization");
        require(work.instructions==2 && work.completedFrames==1 && work.trace[0].selected==selected &&
            work.trace[0].selectedAfter==selected && work.trace[0].owner==5 && !persistent.random.used(),
            "Global byte FLAG depended on selected actor, changed owner or consumed RNG");
        ++cases;
    }
    require(cases==960,"Global byte FLAG matrix count differs");
    std::cout<<"BYTE_FLAG 960 full-image cases; four physical bytes; 0/1/80; set/clear/toggle/rewrite; canonical and bit15 aliases; selected5/-1;0 RNG\n";
}
void byteFlagBranchesAndRefresh() {
    unsigned cases=0;
    for(unsigned high=8;high<=15;++high) for(unsigned index=0;index<4;++index)
    for(unsigned raw:{0U,1U,0x80U}) for(unsigned invert:{0U,1U}) for(unsigned clear:{0U,1U}) {
        // The false branch skips a marker store. The condition must use the
        // old byte, including when the same instruction clears that byte.
        const auto bytes=script({9,0,5,std::uint8_t(high<<4),std::uint8_t(index),
            std::uint8_t(invert),std::uint8_t(clear),0,7,7,2,0,127,0,0xff});
        auto b=image();b.view().put8(byteFlagOffsets[index],raw);b.view().put8(0x87cb,0);
        require(startNativeBattleScript(b,bytes,0,5,0,0),"Global IF_FLAG frame did not start");
        b.view().put32(0x81dc,UINT32_MAX);auto expected=b;
        const bool passed=(high==8 && raw!=0)!=(invert!=0);
        if(clear) expected.view().put8(byteFlagOffsets[index],0);
        expected.view().put8(0x87cb,passed);
        expected.view().put32(0x81c0,UINT32_MAX);expected.view().put32(0x81e4,255);
        BattlePersistentState persistent;BattleScriptRuntimeWork work;
        require(!execNativeBattleScript(work,b,bytes,persistent,5) && b.words==expected.words &&
            work.instructions==unsigned(passed?3:2) && work.trace[0].next==unsigned(passed?37:42) &&
            work.trace[0].selected==-1 && !persistent.random.used(),
            "IF_FLAG used the cleared byte, inverted the wrong value, changed unrelated state or failed its real branch");
        ++cases;
    }
    require(cases==384,"Global IF_FLAG matrix count differs");
    for(unsigned index=0;index<4;++index) {
        const auto bytes=script({2,3,9,0,5,0x80,std::uint8_t(index),0,1,0,7,7,2,0,127,0,0xff});
        auto b=image();b.view().put8(byteFlagOffsets[index],0);b.view().put8(0x87cb,0);
        require(startNativeBattleScript(b,bytes,0,5,0,0),"Byte refresh WAIT frame did not start");
        b.view().put32(0x81dc,UINT32_MAX);auto expected=b;
        expected.view().put32(0x7df4,2);expected.view().put32(0x7df8,3);
        expected.view().put32(0x81e0,30);expected.view().put32(0x81e4,2);
        BattlePersistentState persistent;BattleScriptRuntimeWork work;
        require(execNativeBattleScript(work,b,bytes,persistent,5) && b.words==expected.words &&
            !work.active && work.instructions==1 && work.state.battleByteFlags->at(index)==0,
            "WAIT did not save the exact frame and initial byte snapshot");
        // The scheduler and another live subsystem change the native owner
        // while the script is suspended. Resume must build a fresh snapshot.
        b.view().put32(0x7df4,0);b.view().put32(0x7df8,0);b.view().put8(byteFlagOffsets[index],0x80);
        expected=b;expected.view().put8(byteFlagOffsets[index],0);expected.view().put8(0x87cb,1);
        expected.view().put32(0x81c0,UINT32_MAX);expected.view().put32(0x81e4,255);
        require(!execNativeBattleScript(work,b,bytes,persistent,5) && b.words==expected.words &&
            work.instructions==4 && work.completedFrames==1 && work.trace[1].pc==30 && work.trace[1].next==39 &&
            b.view().u32(0x81e0)==30 && !persistent.random.used(),
            "WAIT resume read a stale global byte or cleared it before evaluating the condition");
    }
    std::cout<<"BYTE_IF 384 full-image old-value/invert/optional-clear branches plus four WAIT/external-change/resume snapshots;0 RNG\n";
}
void byteFlagBoundaryRetention() {
    unsigned cases=0;
    for(bool owner:{false,true}) for(unsigned key:{0x8000U,0x9000U,0xf003U,0x8004U,0x9004U,0xffffU})
    for(bool condition:{false,true}) {
        if(owner && (key&0xfff)<4) continue;
        Bytes bytes;bytes.data=condition?
            std::vector<std::uint8_t>{9,0,5,std::uint8_t(key>>8),std::uint8_t(key),0,1,0,2,0xff}:
            std::vector<std::uint8_t>{7,5,std::uint8_t(key>>8),std::uint8_t(key),0,0xff};
        State s;s.flags.fill(0x80);s.variables.fill(-37);s.selectedSlot=-1;s.ownerSlot=5;s.controlFlags=0xdeadbeefU;
        if(owner) s.battleByteFlags=std::array<std::uint8_t,4>{0x80,1,0,0xff};
        const auto before=s;ScriptMachine machine(bytes,0,0,bytes.data.size());
        const auto error=unsupported([&] {machine.step(s);});
        require(machine.pc()==0 && s.battleByteFlags==before.battleByteFlags && s.flags==before.flags &&
            s.variables==before.variables && s.controlFlags==before.controlFlags && !s.pending && !s.schedulerTransition &&
            s.selectedSlot==-1 && s.ownerSlot==5,"Unsupported byte owner/key mutated isolated state or advanced PC");
        require(unsupported([&] {machine.step(s);})==error && machine.pc()==0 &&
            s.battleByteFlags==before.battleByteFlags,"Unsupported isolated byte instruction changed on retry");
        ++cases;
    }
    require(cases==18,"Isolated byte-owner/key boundary matrix differs");
    for(unsigned key:{0x8004U,0x9004U,0xffffU}) for(bool condition:{false,true}) {
        const auto bytes=script(condition?
            std::vector<std::uint8_t>{9,0,5,std::uint8_t(key>>8),std::uint8_t(key),0,1,0,2,0xff}:
            std::vector<std::uint8_t>{7,5,std::uint8_t(key>>8),std::uint8_t(key),0,0xff});
        auto b=image();require(startNativeBattleScript(b,bytes,0,5,0,0),"Unknown byte-key frame did not start");
        auto expected=b;expected.view().put32(0x81e4,condition?9:7);
        BattlePersistentState persistent;BattleScriptRuntimeWork work;
        const auto error=unsupported([&] {execNativeBattleScript(work,b,bytes,persistent,5);});
        require(b.words==expected.words && work.cursor==28 && work.active && work.retainedBoundary &&
            work.instructions==0 && work.trace.size()==1 && !work.trace[0].completed && !persistent.random.used(),
            "Unknown native byte key was skipped, partially stored or lost its exact boundary");
        require(unsupported([&] {execNativeBattleScript(work,b,bytes,persistent,5);})==error && b.words==expected.words &&
            work.trace.size()==1,"Unknown native byte key replayed on retry");
    }
    std::cout<<"BYTE_BOUNDARY 18 isolated missing-owner/unknown-key cases and six full-image native retained-key cases\n";
}
void standalonePartyAction() {
    for(unsigned type:{0U,1U,2U}) {
        const unsigned id=type==0?1:type==1?5:9;
        const auto bytes=script({0x64,std::uint8_t(type),0,std::uint8_t(id),0xff});
        BattleState b;BattlePersistentState game;auto v=b.view();auto a=b.actor(2);
        v.put32(0x81c0,UINT32_MAX);v.put32(0x8130,UINT32_MAX);
        for(unsigned k=0;k<13;++k)v.put32(0x8138+4*k,UINT32_MAX);
        a.put8(0,1);a.put32(4,2);a.put32(0x14,0);a.put32(0x608,UINT32_MAX);a.put32(0x41c,0);
        game.commands[1].view().put8(0x26,1);game.magic[5];game.items[9];
        require(startNativeBattleScript(b,bytes,0,2,0,0),"Standalone party action frame");
        v.put32(0x81f0,4);v.put32(0x81f4,5);
        BattleScriptRuntimeWork work;BattleScriptVisualServices services;services.partyAttack=true;
        std::vector<unsigned> calls;
        services.partyActionHideStatus=[&](unsigned slot){require(slot==2,"Hide the acting party member");calls.push_back(1);};
        const auto position=[&]{calls.push_back(2);};
        require(execNativeBattleScript(work,b,bytes,game,5,{},position,{},services)&&calls==std::vector<unsigned>{1,2},
            "Standalone party action starts before checking enemy positions");
        require(v.i32(0x8134)==1&&v.i32(0x8138)==2&&a.i32(0x608)==0&&a.u8(0x504)&&
            a.i32(0x508)==(type==0?1:2)&&a.i32(0x434)==4&&a.u64(0x448)==battleActorHandle(5)&&
            a.u64(0x618)==battleActorHandle(5)&&a.i32(0x468)==int(type)&&
            (type==0?a.i32(0x418)==1:a.i32(0x46c)==int(id)&&a.i32(0x424)==int(id)),
            "Standalone party action owns the original pending stack and target");
        require(checkBattleActionWait(b)&&!execNativeBattleScript(work,b,bytes,game,5,{},position,{},services),
            "Script waits for the standalone action");
        resetBattleAction(b,2);require(checkBattleActionWait(b),"Script remains scheduled after the action");
        BattleMainGateServices gate;gate.effectsPlaying=[] {return false;};
        require(!pollBattleMainWait(b,{},gate),"The effect wait clears when no effects are playing");
        require(!execNativeBattleScript(work,b,bytes,game,5,{},position,{},services)&&v.i32(0x81c0)==-1&&
            v.i32(0x8134)==0&&calls==std::vector<unsigned>{1,2}&&!game.random.used(),
            "Script resumes once and retires after standalone action");
    }
    {
        BattleState b;BattlePersistentState game;auto v=b.view();auto a=b.actor(2);
        v.put32(0x81c0,0);v.put32(0x81dc,2);v.put32(0x81f0,4);v.put32(0x81f4,5);
        for(unsigned k=0;k<13;++k)v.put32(0x8138+4*k,UINT32_MAX);
        a.put8(0,1);a.put32(4,2);a.put32(0x608,UINT32_MAX);game.commands[1].view().put8(0x26,1);
        const auto before=b;
        require(unsupported([&]{requestBattleScriptPartyAttack(b,game,[]{});})==
            "Party BSC attack requires its existing parent action"&&b.words==before.words,
            "A fresh action without the status owner retains its boundary without mutation");
        for(unsigned k=0;k<13;++k)v.put32(0x8138+4*k,0);
        v.put32(0x8134,13);unsigned hidden=0,positioned=0;
        require(requestBattleScriptPartyAttack(b,game,[&]{++positioned;},[&](unsigned){++hidden;})&&
            positioned==1&&!hidden&&v.u32(0x8134)==13&&a.i32(0x608)==-1&&!a.u8(0x504)&&
            (v.u32(0x7df4)&8U),
            "A full pending table leaves the fresh action unstarted after setting the effect wait");
    }
}
void nestedPartyAttack() {
    const auto bytes=script({0x64,0,0,1,0xff});
    for(bool retain:{false,true}) {
        auto b=image();auto v=b.view();auto a=b.actor(0);
        a.put8(0x504,1);a.put32(0x608,0);a.put32(0x508,10);a.put32(0x50c,0);
        a.put32(0x41c,1);a.put32(0x418,31);a.put32(0x468,1);
        a.put32(0xb8,0x18200);a.put32(0xc0,0xf8e0);
        v.put32(0x8134,1);v.put32(0x8138,0);
        for(unsigned k=1;k<13;++k)v.put32(0x8138+4*k,UINT32_MAX);
        require(startNativeBattleScript(b,bytes,1,0,4,0),"Party action script entry");
        v.put32(0x81f0,4);v.put32(0x81f4,5);v.put32(0x81c8,0x801);
        BattlePersistentState g;g.commands[1].view().put8(0x26,1);
        BattleScriptRuntimeWork work;BattleScriptVisualServices visuals;
        visuals.partyAttack=true;visuals.retainEnemyMagicRequestBoundary=retain;
        unsigned positions=0;const auto position=[&]{++positions;};
        const auto execute=[&]{return execNativeBattleScript(work,b,bytes,g,5,{},position,{},visuals);};
        if(retain) {
            const auto error=unsupported(execute);
            require(error.find("Native BSC_SetAction requires an implemented enemy command branch")!=std::string::npos&&
                a.i32(0x608)==0&&a.i32(0x418)==31&&v.u32(0x81e0)==2060&&!positions,"Archived party request retains its old stop");
            continue;
        }
        require(execute()&&positions==1&&v.i32(0x81c0)==0&&v.u32(0x81e0)==2064,"Party Attack yields the VM at the following instruction");
        require(a.i32(0x608)==1&&a.i32(0x508)==10&&a.i32(0x528)==1&&v.i32(0x8134)==1&&
            a.i32(0x418)==1&&a.i32(0x468)==0,"Attack nests under the existing party action");
        require(a.i32(0x438)==4&&a.u64(0x450)==battleActorHandle(5)&&a.u64(0x618)==battleActorHandle(5)&&
            a.u32(0xb8)==((0x18200U&0xffff1fffU)|0x2000U)&&a.u32(0xc0)==((0xf8e0U&0xfffb071fU)|0x40000U),
            "Attack uses the current pass and original status masks");
        require(checkBattleActionWait(b)&&!execute()&&work.instructions==1&&v.i32(0x81c0)==0,
            "The VM waits while the higher-sequence Attack child is active");
        resetBattleAction(b,0);
        require(checkBattleActionWait(b),"The script and parent action remain scheduled");
        require(!execute()&&v.i32(0x81c0)==-1&&a.i32(0x608)==0&&a.i32(0x508)==10&&positions==1&&!g.random.used(),
            "The VM resumes after the Attack child without queuing it again");
    }
}
void statusConditions() {
    for(int selected:{-1,5,13}) for(unsigned field:{0U,10U})
        for(unsigned mask:{0U,1U,3U}) for(unsigned mode=0;mode<4;++mode)
            for(bool clear:{false,true}) {
                const auto bytes=script({9,2,std::uint8_t(field),0,0,0,std::uint8_t(mask),
                    std::uint8_t(mode),std::uint8_t(clear),0,3,0xf0,0xf0});
                auto b=image();
                require(startNativeBattleScript(b,bytes,0,5,0,0),"Start status condition");
                b.view().put32(0x81dc,std::uint32_t(selected));
                b.actor(5).put32(0xb4,1);
                BattlePersistentState persistent;BattleScriptRuntimeWork work;
                const bool bound=selected==5&&field==0;
                const unsigned status=bound?1:0;
                const bool passed=mode==0?(mask&~status)==0:mode==1?(status&mask)!=0:mode==2&&(status&mask)==0;
                require(!execNativeBattleScript(work,b,bytes,persistent,5) &&
                    work.trace.size()==2 && work.trace[0].next==(passed?39:40) &&
                    b.actor(5).u32(0xb4)==(bound&&clear?1U&~mask:1U) && !persistent.random.used(),
                    "Status condition branch and clear differ from the original");
            }
    const auto bytes=script({9,2,0,0,0,0,1,1,1,0,3,0xf0,0xf0});
    auto b=image();
    require(startNativeBattleScript(b,bytes,0,5,0,0),"Start archived status condition");
    b.view().put32(0x81dc,UINT32_MAX);
    BattlePersistentState persistent;BattleScriptRuntimeWork work;
    BattleScriptVisualServices legacy;legacy.retainStatusConditionBoundary=true;
    require(unsupported([&]{execNativeBattleScript(work,b,bytes,persistent,5,{}, {}, {},legacy);})==
        "Native BattleScriptExec retained pc=28 opcode=9 owner=5 selected=-1: BSC status condition requires initialized selected-actor status" &&
        work.instructions==0,"Archived status condition stop retained");
}
void hitConditions(const char* fixture) {
    std::ifstream in(fixture);
    std::string provenance,columns;
    require(bool(std::getline(in,provenance))&&
        provenance=="# Original Android ARM 4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e"&&
        bool(std::getline(in,columns))&&columns=="# selected active kind id command effect rel next_relative",
        "Expected hash-pinned hit condition vectors");
    int slot,active,kind,id,command,effect,rel,next;
    unsigned cases=0;
    while(in>>slot) {
        require(bool(in>>active>>kind>>id>>command>>effect>>rel>>next)&&
            (rel==5||rel==12)&&(next==7||next==5+rel),"Incomplete hit condition vector");
        std::vector<std::uint8_t> code(std::size_t(6+rel));
        code[0]=9;code[1]=3;code[2]=std::uint8_t(kind);
        code[3]=std::uint8_t(std::uint16_t(id)>>8);code[4]=std::uint8_t(id);code[6]=std::uint8_t(rel);
        const auto bytes=script(code);
        auto b=image();
        require(startNativeBattleScript(b,bytes,0,5,100,0),"Start hit condition");
        b.view().put32(0x81dc,std::uint32_t(slot));
        auto a=b.actor(slot>=0&&slot<13?unsigned(slot):5);
        a.put8(0,std::uint8_t(active));a.put32(0x14,1);
        a.put32(0x30,0);
        a.put32(0x4f8,std::uint32_t(command));a.put32(0x4fc,std::uint32_t(effect));
        BattlePersistentState persistent;BattleScriptRuntimeWork work;
        require(!execNativeBattleScript(work,b,bytes,persistent,5)&&work.trace.size()==2&&
            work.trace[0].next==std::size_t(28+next)&&a.u8(0)==active&&a.i32(0x30)==0&&
            a.i32(0x4f8)==command&&a.i32(0x4fc)==effect&&!persistent.random.used(),
            "Hit condition branch and actor record must match the original");
        ++cases;
    }
    require(in.eof()&&cases==22,"Missing hit condition vectors");
    auto b=image();const auto bytes=script({9,3,0,0,1,0,3,0,0});
    require(startNativeBattleScript(b,bytes,0,5,100,0),"Start archived hit condition");
    BattlePersistentState persistent;BattleScriptRuntimeWork work;
    BattleScriptVisualServices legacy;legacy.retainHitConditionBoundary=true;
    require(unsupported([&]{execNativeBattleScript(work,b,bytes,persistent,5,{}, {}, {},legacy);})==
        "Native BattleScriptExec retained pc=28 opcode=9 owner=5 selected=5: Battle condition subtype 3" &&
        work.instructions==0,"Archived hit condition stop is retained");
}
void actorIdentityReads() {
    const auto bytes=script({8,3,0,0,0,0,0,2,0,0,0,56,0});
    struct Case {int slot,side,actorId;bool hasMember;int memberId,expected;};
    // Original BSC_GetParamValue reads the signed member identity for party
    // actors and the full 32-bit content ID for enemies.
    constexpr Case cases[]{
        {0,0,4,true,94,94},
        {0,0,4,true,-1,-1},
        {0,0,4,false,0,0},
        {5,1,400,true,-1,400},
        {5,2,-50,false,0,-50},
        {-1,0,4,false,0,0},
        {13,0,4,false,0,0},
    };
    for(const auto& t:cases) {
        auto b=image();
        BattlePersistentState game;BattleScriptRuntimeWork work;
        if(std::uint32_t(t.slot)<13) {
            auto actor=b.actor(unsigned(t.slot));
            actor.put32(0x14,std::uint32_t(t.side));actor.put32(0x10,std::uint32_t(t.actorId));
            actor.put64(8,t.hasMember?8:0);
            if(t.hasMember)game.members[7].view().put8(0x30,std::uint8_t(t.memberId));
        }
        require(startNativeBattleScript(b,bytes,0,5,100,0),"Start actor identity read");
        b.view().put32(0x81dc,std::uint32_t(t.slot));
        BattleScriptVisualServices services;services.actorFields=true;
        require(!execNativeBattleScript(work,b,bytes,game,5,{}, {}, {},services)&&
            battleScriptVariable(b,0)==t.expected&&!game.random.used(),"Actor identity differs from original ARM");
    }
    auto b=image();BattlePersistentState game;BattleScriptRuntimeWork work;
    require(startNativeBattleScript(b,bytes,0,5,100,0),"Start archived actor identity read");
    BattleScriptVisualServices legacy;legacy.actorFields=true;legacy.retainScalarBoundary=true;
    require(unsupported([&]{execNativeBattleScript(work,b,bytes,game,5,{}, {}, {},legacy);}).find("Actor parameter 56")!=std::string::npos&&
        work.instructions==0,"Archived actor identity boundary is retained");
}
void scriptImpactOverride() {
    auto b=image();auto v=b.view();
    auto bytes=script({0x66,3,0xff,0xf9,2,0x6f,0,0,120,0x67,0x70,0xff});
    BattlePersistentState persistent;BattleScriptRuntimeWork work;
    require(startNativeBattleScript(b,bytes,0,5,100,0),"Impact script frame");
    const auto previous=v.u32(0x81ac);
    require(unsupported([&]{execNativeBattleScript(work,b,bytes,persistent,5);}).find("Opcode 102 has not been reconstructed")!=std::string::npos&&
        v.u32(0x81ac)==previous,"Archived impact stop leaves the override untouched");
    BattleScriptVisualServices live;live.impact=true;
    BattleScriptRuntimeWork fresh;
    execNativeBattleScript(fresh,b,bytes,persistent,5,{}, {}, {},live);
    require(!v.u8(0x81a8)&&v.i32(0x81ac)==4&&v.i32(0x81b0)==-7&&v.i32(0x81b4)==2&&
        b.actor(5).i32(0xa8)==100&&fresh.instructions==5&&!persistent.random.used(),
        "EVENT_PARAM_CLEAR clears only the active byte and POWER_RESET restores 100");
}
void retailVictoryByteSequence(const char* root) {
    if(!root) return;
    BattleScriptBuffer retail;retail.references=1;retail.bytes=Bytes::load(std::filesystem::path(root)/"bsc.dat");
    const std::vector<std::uint8_t> tail={7,5,0x10,8,0,7,5,0x80,1,1,0xf0,0xff};
    require(std::equal(tail.begin(),tail.end(),retail.bytes.data.begin()+6890),"Retail enemy48 victory tail bytes differ");
    State s;s.controlFlags=0x80000008U;s.battleByteFlags=std::array<std::uint8_t,4>{0x80,0x80,0xfe,0xff};
    s.ownerSlot=5;s.selectedSlot=-1;
    ScriptMachine machine(retail.bytes,6890,mainEntry(retail.bytes,0,48).section,mainEntry(retail.bytes,0,48).sectionEnd);
    require(machine.step(s).next==6895 && *s.controlFlags==0x80000108U && s.battleByteFlags->at(1)==0x80,
        "Retail6890 did not set the victory control bit before touching the byte gate");
    require(machine.step(s).next==6900 && *s.controlFlags==0x80000108U &&
        *s.battleByteFlags==std::array<std::uint8_t,4>{0x80,0,0xfe,0xff},
        "Retail6895 did not clear only byte gate6e7b");
    const auto transition=machine.step(s);
    require(transition.next==6901 && transition.outcome==Outcome::transition &&
        s.schedulerTransition==std::array<std::int32_t,4>{6,0,0,0},"Retail6900 did not request the original phase6 transition");
    // This is an isolated, actual-byte tail entry. The live story regression
    // separately proves that normal execution reaches this PC after Counter.
    auto b=image();b.view().put32(0x7dec,0x80000008U);b.view().put8(0x6e7b,0x80);
    require(startNativeBattleScript(b,retail,0,5,0,48),"Retail victory tail frame did not start");
    b.view().put32(0x81e0,6890);b.view().put32(0x81dc,UINT32_MAX);auto expected=b;
    expected.view().put32(0x7dec,0x80000108U);expected.view().put8(0x6e7b,0);
    for(unsigned i=0;i<4;++i) expected.view().put32(0x6dfc+4*i,i?0:6);
    expected.view().put32(0x81e0,6901);expected.view().put32(0x81e4,0xf0);
    BattlePersistentState persistent;BattleScriptRuntimeWork work;
    require(!execNativeBattleScript(work,b,retail,persistent,5) && b.words==expected.words && work.instructions==3 &&
        work.completedFrames==0 && !work.active && b.view().i32(0x81c0)==0 && !persistent.random.used(),
        "Native retail tail changed unrelated image state, popped early or skipped the phase6 handover");
    const unsigned pcs[]={6890,6895,6900};
    for(unsigned i=0;i<3;++i) require(work.trace[i].pc==pcs[i] && work.trace[i].completed &&
        work.trace[i].owner==5 && work.trace[i].selected==-1,"Retail tail trace lost source order or native ownership");
    std::cout<<"RETAIL_BSC_TAIL isolated actual PCs6890/6895/6900: victory bit100 set, byte6e7b clear, F0 phase6 request; frame retained;0 RNG\n";
}
void retailBodySlam(const char* root) {
    if(!root)return;
    BattleScriptBuffer retail;
    retail.references=1;
    retail.bytes=Bytes::load(std::filesystem::path(root)/"bsc.dat");
    auto battle=image();
    require(startNativeBattleScript(battle,retail,1,5,4,363)&&battleSharedActionScriptFrame(battle,retail),
        "Body Slam must use the shared retail action-script owner");
    const auto entry=mainEntry(retail.bytes,1,363);
    for(const auto [hit,roll]:std::array<std::pair<bool,unsigned>,3>{{{false,0},{true,30},{true,31}}}) {
        State state;
        state.ownerSlot=state.selectedSlot=5;
        state.rosterKnown=true;
        unsigned draws=0;
        std::vector<int> calls;
        state.randomWord=[&]{++draws;return roll;};
        state.selectTargets=[&](unsigned){
            state.targetSlots=std::vector<int>{0};
            calls.push_back(1);
        };
        state.actorFlagRead=[&](int slot,int key){
            require(slot==0&&key==0x2000,"Body Slam checks the first target's hit result");
            return hit;
        };
        state.actorEffect=[&](unsigned spread,bool hitOnly,unsigned kind,int id,unsigned variant,unsigned priority){
            require(spread==1&&!hitOnly&&kind==3&&id==1&&variant==0&&priority==7,"Body Slam effect request differs");
            calls.push_back(2);
        };
        state.scriptMagicAttack=[&](int slot,int id,int power){
            require(slot==5&&((id==363&&power==85)||(id==11&&power==100)),"Body Slam payload or caster differs");
            calls.push_back(id);
        };
        state.attackModifiers=[&](int slot,unsigned element,unsigned race,int status){
            require(slot==5&&!element&&!race&&status==1,"Body Slam Confuse modifier differs");
            calls.push_back(3);
        };
        state.clearAttackModifiers=[&](int slot){
            require(slot==5,"Body Slam must clear the caster's modifiers");
            calls.push_back(4);
        };
        state.scriptDamagePhase=[&]{calls.push_back(5);};
        state.scriptApplyPhase=[&]{calls.push_back(6);};
        ScriptMachine vm(retail.bytes,entry.pc,entry.section,entry.sectionEnd);
        std::vector<unsigned> yields;
        bool finished=false;
        for(unsigned i=0;i<20&&!finished;++i) {
            const auto step=vm.step(state);
            if(step.outcome==Outcome::yielded) {
                yields.push_back(step.opcode);
                require(state.pending==(step.opcode==0x1c?8U:0U),"Body Slam effect wait flag differs");
                state.pending=0; // The isolated VM advances after the scheduler clears the wait.
            }
            finished=step.outcome==Outcome::finished;
        }
        const auto expected=hit&&roll<=30?std::vector<int>{1,2,363,3,11,4,5,6}:std::vector<int>{1,2,363,5,6};
        require(finished&&calls==expected&&draws==unsigned(hit)&&yields==std::vector<unsigned>{0x1c,0xf5,0x1c,0xf6},
            "Body Slam must gate Confuse and drain both effect waits before ending");
    }
}
void retailPhysicalBodySlam(const char* root) {
    if(!root)return;
    BattleScriptBuffer retail;
    retail.references=1;
    retail.bytes=Bytes::load(std::filesystem::path(root)/"bsc.dat");
    auto battle=image();
    require(startNativeBattleScript(battle,retail,1,5,4,452)&&battleSharedActionScriptFrame(battle,retail),
        "Physical Body Slam must use the shared retail action-script owner");
    const auto entry=mainEntry(retail.bytes,1,452);
    struct Scenario { bool hit; unsigned roll; bool statusAccepted; };
    for(const auto scenario:std::array<Scenario,4>{{{false,0,false},{true,61,false},{true,60,false},{true,60,true}}}) {
        State state;
        state.ownerSlot=state.selectedSlot=5;
        state.rosterKnown=true;
        Actor target;
        target.slot=0;
        target.scriptStatus.emplace();
        target.scriptStatus->at(7)=unsigned(scenario.hit);
        state.actors.push_back(target);
        unsigned draws=0;
        std::vector<std::string> calls;
        state.randomWord=[&]{++draws;return scenario.roll;};
        state.selectTargets=[&](unsigned preset){
            require(preset==0xfb,"Physical Body Slam must use its preset target");
            state.targetSlots={0};
        };
        state.actorFlagRead=[&](int slot,int key){
            require(slot==0&&key==0x2007,"Physical Body Slam must check status acceptance on its target");
            return scenario.statusAccepted;
        };
        state.actorEffect=[&](unsigned spread,bool hitOnly,unsigned kind,int id,unsigned variant,unsigned priority){
            require(spread==1&&variant==0&&priority==7&&((kind==0&&id==89&&!hitOnly)||(kind==3&&id==21&&hitOnly)),
                "Physical Body Slam effect request differs");
            calls.push_back(kind==0?"impact":"status effect");
        };
        state.scriptPhysicalAttack=[&](int slot,int power,unsigned element,unsigned race,int status,bool heal){
            require(slot==5&&power==85&&!element&&!race&&!status&&!heal,"Physical Body Slam's physical packet differs");
            calls.push_back("physical");
        };
        state.attackModifiers=[&](int slot,unsigned element,unsigned race,int status){
            require(slot==5&&!element&&!race&&status==1,"Physical Body Slam's status modifier differs");
            calls.push_back("modifier");
        };
        state.scriptMagicAttack=[&](int slot,int id,int power){
            require(slot==5&&id==11&&power==100,"Physical Body Slam's status payload differs");
            calls.push_back("cast");
        };
        state.scriptDamagePhase=[&]{calls.push_back("damage");};
        state.scriptApplyPhase=[&]{calls.push_back("apply");};
        ScriptMachine vm(retail.bytes,entry.pc,entry.section,entry.sectionEnd);
        std::vector<unsigned> yields;
        bool finished=false;
        for(unsigned i=0;i<20&&!finished;++i) {
            const auto step=vm.step(state);
            if(step.outcome==Outcome::yielded) {
                yields.push_back(step.opcode);
                const unsigned expectedPending=step.opcode==2?2U:step.opcode==0x1c?8U:0U;
                require(state.pending==expectedPending&&state.waitAmount==(step.opcode==2?8:0),
                    "Physical Body Slam scheduler wait differs");
                state.pending=0;
                state.waitAmount=0;
            }
            finished=step.outcome==Outcome::finished;
        }
        std::vector<std::string> expected{"impact","physical"};
        if(scenario.hit&&scenario.roll<=60) {
            expected.insert(expected.end(),{"modifier","cast"});
            if(scenario.statusAccepted)expected.push_back("status effect");
        }
        expected.insert(expected.end(),{"damage","apply"});
        require(finished&&calls==expected&&draws==unsigned(scenario.hit)&&yields==std::vector<unsigned>{2,0xf5,0x1c,0xf6},
            "Physical Body Slam must resolve hit history and its status branch before applying damage");
    }
}
void retailBlaster(const char* root) {
    if(!root)return;
    BattleScriptBuffer retail;
    retail.references=1;
    retail.bytes=Bytes::load(std::filesystem::path(root)/"bsc.dat");
    auto b=image();
    require(startNativeBattleScript(b,retail,1,5,4,421)&&battleSharedActionScriptFrame(b,retail),
        "Blaster must use the shared retail action-script owner");
    const auto entry=mainEntry(retail.bytes,1,421);
    for(unsigned roll:{70,71})for(bool accepted:{false,true}) {
        const int payload=roll<=70?229:44,impact=roll<=70?66:22;
        State state;
        state.ownerSlot=state.selectedSlot=5;
        state.rosterKnown=true;
        unsigned draws=0,casts=0,checks=0;
        std::vector<unsigned> targets,yields;
        std::vector<int> effects;
        state.randomWord=[&]{++draws;return roll;};
        state.selectTargets=[&](unsigned mode){
            require((mode==0xfb&&state.selectedSlot==5)||(mode==0xff&&state.selectedSlot==0),
                "Blaster must pivot from the preset group to the first target's own slot");
            targets.push_back(mode);
            state.targetSlots={0};
        };
        state.actorEffect=[&](unsigned spread,bool hitOnly,unsigned kind,int id,unsigned variant,unsigned priority){
            require(spread==1&&!hitOnly&&kind==3&&variant==0&&priority==7,"Blaster effect request differs");
            effects.push_back(id);
        };
        state.scriptMagicAttack=[&](int slot,int id,int power){
            require(slot==0&&state.ownerSlot==5&&id==payload&&power==100,"Blaster status payload or target differs");
            ++casts;
        };
        state.actorFlagRead=[&](int slot,int key){
            require(slot==0&&key==0x2007,"Blaster must check status acceptance on its target");
            ++checks;
            return accepted;
        };
        state.scriptDamagePhase=[]{};
        state.scriptApplyPhase=[]{};
        ScriptMachine vm(retail.bytes,entry.pc,entry.section,entry.sectionEnd);
        bool finished=false;
        for(unsigned i=0;i<24&&!finished;++i) {
            const auto step=vm.step(state);
            if(step.outcome==Outcome::yielded) {
                yields.push_back(step.opcode);
                require(state.pending==(step.opcode==0x1c?8U:0U),"Blaster scheduler wait differs");
                state.pending=0;
            }
            finished=step.outcome==Outcome::finished;
        }
        const auto expectedEffects=accepted?std::vector<int>{180,impact}:std::vector<int>{180};
        require(finished&&draws==1&&state.variables[0]==int(roll)&&casts==1&&checks==1&&effects==expectedEffects&&
            targets==std::vector<unsigned>{0xfb,0xff}&&yields==std::vector<unsigned>{0x1c,0x1c,0xf5,0xf6},
            "Blaster must resolve one rolled payload and wait for its conditional effect before applying");
    }
}
void retailSirenSong(const char* root) {
    if(!root)return;
    BattleScriptBuffer retail;
    retail.references=1;
    retail.bytes=Bytes::load(std::filesystem::path(root)/"bsc.dat");
    auto b=image();
    require(startNativeBattleScript(b,retail,1,5,4,469)&&battleSharedActionScriptFrame(b,retail),
        "Siren Song must use the shared retail action runner");
    const auto entry=mainEntry(retail.bytes,1,469);
    for(bool acceptsMini:{false,true}) {
        const std::array<unsigned,5> rolls{10,11,30,31,20};
        const std::vector<int> preset{0,1,2,3,4};
        State state;
        state.ownerSlot=state.selectedSlot=5;
        state.rosterKnown=true;
        unsigned draws=0,loads=0;
        int modified=-1;
        std::vector<int> saved,misses;
        std::vector<unsigned> waits;
        std::vector<std::pair<int,int>> casts,effects;
        state.randomWord=[&]{return rolls.at(draws++);};
        state.externalValueRead=[&](unsigned kind,unsigned key)->std::optional<std::int32_t>{
            if(kind==6&&key==0x65)return std::int32_t(state.targetSlots->size());
            return {};
        };
        state.selectTargets=[&](unsigned mode){
            require(mode==0xfb||mode==0xff,"Siren Song must pivot to each target from the preset list");
            state.targetSlots=mode==0xfb?preset:std::vector<int>{state.selectedSlot};
        };
        state.targetSave=[&](unsigned slot){require(slot==0,"Unexpected target-save slot");saved=*state.targetSlots;};
        state.targetLoad=[&](unsigned slot){require(slot==0,"Unexpected target-load slot");++loads;state.targetSlots=saved;};
        state.attackModifiers=[&](int slot,unsigned element,unsigned race,int status){
            require(modified==-1&&!element&&!race&&status==1,"Expected one status modifier for each cast");modified=slot;
        };
        state.clearAttackModifiers=[&](int slot){require(modified==slot,"Status modifier leaked to another target");modified=-1;};
        state.scriptMagicAttack=[&](int slot,int id,int power){
            require(modified==slot&&power==100&&*state.targetSlots==std::vector<int>{slot},"Status cast must target the selected actor only");
            casts.emplace_back(slot,id);
        };
        state.actorFlagRead=[&](int slot,int key){
            if(key==0x2001)return false; // The miss instruction reads the old result bit before writing it.
            require(key==0x2007,"Unexpected acceptance bit");return slot!=1||acceptsMini;
        };
        state.actorFlagWrite=[&](int slot,int key,bool on){require(key==0x2001&&on,"Expected explicit miss");misses.push_back(slot);};
        state.actorEffect=[&](unsigned spread,bool hitOnly,unsigned kind,int id,unsigned variant,unsigned priority){
            require(kind==3&&!hitOnly&&priority==7&&spread==unsigned(id==46),"Unexpected Siren Song effect request");
            effects.emplace_back(id,variant);
        };
        state.scriptDamagePhase=[]{};
        state.scriptApplyPhase=[]{};
        ScriptMachine vm(retail.bytes,entry.pc,entry.section,entry.sectionEnd);
        bool finished=false;
        for(unsigned i=0;i<120&&!finished;++i){
            const auto step=vm.step(state);
            if(step.outcome==Outcome::yielded){waits.push_back(step.opcode);state.pending=0;}
            finished=step.outcome==Outcome::finished;
        }
        std::vector<std::pair<int,int>> expectedEffects{{204,0},{46,3}};
        if(acceptsMini)expectedEffects.emplace_back(46,1);
        expectedEffects.insert(expectedEffects.end(),{{46,0},{46,1}});
        require(finished&&draws==5&&loads==6&&modified==-1&&saved==preset&&misses==std::vector<int>{3}&&
            casts==std::vector<std::pair<int,int>>{{0,30},{1,6},{2,5},{4,6}}&&effects==expectedEffects&&
            waits==std::vector<unsigned>{0x1c,0x1c,0xf5,0xf6},
            "Siren Song must visit each saved target once and retire after applying results");
    }
}
void retailVoltageCross(const char* root) {
    if(!root)return;
    BattleScriptBuffer retail;
    retail.references=1;
    retail.bytes=Bytes::load(std::filesystem::path(root)/"bsc.dat");
    auto b=image();
    require(startNativeBattleScript(b,retail,1,5,4,470)&&battleSharedActionScriptFrame(b,retail),
        "Voltage Cross must use the shared retail action runner");

    State state;
    state.ownerSlot=state.selectedSlot=5;
    state.rosterKnown=true;
    bool modified=false;
    std::vector<std::string> phases;
    std::vector<unsigned> waits;
    state.selectTargets=[&](unsigned mode){
        require(mode==0xfb,"Voltage Cross must restore the preset target list");
        state.targetSlots=std::vector<int>{2};
    };
    state.attackModifiers=[&](int actor,unsigned element,unsigned race,int status){
        require(actor==5&&!modified&&!element&&!race&&status==1,"Expected a fresh status modifier for each payload");
        modified=true;
        phases.push_back("modify");
    };
    state.scriptMagicAttack=[&](int actor,int id,int power){
        require(actor==5&&modified&&power==100&&state.targetSlots==std::vector<int>{2},
            "Both payloads must keep the original caster and preset target");
        phases.push_back(std::to_string(id));
    };
    state.clearAttackModifiers=[&](int actor){
        require(actor==5&&modified,"The caster must clear each payload's modifier");
        modified=false;
        phases.push_back("clear");
    };
    state.actorEffect=[&](unsigned spread,bool hitOnly,unsigned kind,int id,unsigned variant,unsigned priority){
        require(!modified&&spread==1&&!hitOnly&&kind==3&&id==297&&!variant&&priority==7,
            "The two payloads share one effect with original operands");
        phases.push_back("effect");
    };
    state.scriptDamagePhase=[&]{phases.push_back("damage");};
    state.scriptApplyPhase=[&]{phases.push_back("apply");};
    const auto entry=mainEntry(retail.bytes,1,470);
    ScriptMachine vm(retail.bytes,entry.pc,entry.section,entry.sectionEnd);
    bool finished=false;
    for(unsigned i=0;i<12&&!finished;++i){
        const auto step=vm.step(state);
        if(step.outcome==Outcome::yielded){waits.push_back(step.opcode);state.pending=0;}
        finished=step.outcome==Outcome::finished;
    }
    require(finished&&waits==std::vector<unsigned>{0x1c,0xf5,0xf6}&&
        phases==std::vector<std::string>{"modify","470","clear","modify","42","clear","effect","damage","apply"},
        "Voltage Cross must resolve both ordered payloads before its effect, damage and apply phases");
}
void retailStatusActionScripts(const char* root) {
    if(!root)return;
    const auto assets=std::filesystem::path(root);
    BattleScriptBuffer retail;retail.references=1;retail.bytes=Bytes::load(assets/"bsc.dat");
    for(const int scriptId:{417,418,419}) {
        const int threshold=scriptId==417?20:30;
        for(const auto scenario:std::array<std::pair<int,int>,6>{{{113,0},{115,0},{0,0},{0,100},{0,threshold},{0,threshold+1}}}) {
            const unsigned status=scriptId==417?0x1000U:scriptId==418?4U:8U;
            const int payload=scriptId==417?229:scriptId==418?72:5;
            const bool casts=scenario.first!=115&&(scenario.first==113||scenario.second<=threshold);
            BattlePersistentState game;loadBattleTables(game,Bytes::load(assets/"boot_data.dat"));
            BattleState b;auto v=b.view();v.put32(0x81c0,UINT32_MAX);v.put32(0x8130,UINT32_MAX);
            v.put32(0x8bc4,scenario.first);
            for(unsigned k:{0U,1U,2U,3U,5U}) {
                auto a=b.actor(k);a.put8(0,1);a.put32(4,k);a.put32(0x10,k==5?132:k);
                a.put32(0x14,k==5?1:0);a.put32(0x28,30);a.put32(0x2c,1000);a.put32(0x30,700);
                a.put32(0x38,100);a.put32(0xa8,100);a.put32(0x140,32);a.put32(0x144,32);
                a.put32(0x148,100);a.put32(0x14c,32);a.put32(0x150,100);a.put32(0x174,UINT32_MAX);
                a.put32(0x58,18);a.put32(0x5c,22);
            }
            b.actor(5).put32(0x468,1);b.actor(5).put32(0x46c,scriptId);
            b.actor(5).put32(0x434,1);b.actor(1).put32(0x94,status);
            const auto gate=std::uint32_t(scenario.second);
            game.random.inject(casts?std::vector<std::uint32_t>{gate,0,gate,0,gate,0,gate,0}:
                std::vector<std::uint32_t>{gate,gate,gate,gate});
            for(unsigned i=0;i<13;++i)v.put32(0x8138+4*i,UINT32_MAX);
            BattleActionServices action;
            action.flashPalette=[](unsigned){};
            action.restoreStatusPalette=[](unsigned){};
            action.setAnimation=[](unsigned,int){};
            action.waitAnimation=[](unsigned){};
            action.startScript=[&](unsigned bank,unsigned actor,int mode,int id) {
                require(startNativeBattleScript(b,retail,bank,actor,mode,id),"Retail status action frame");
            };
            BattleSpellServices spell;
            spell.message=[](const std::string&,int,int){};
            setBattleStartAction(b,game,5,2,action,true);
            for(unsigned i=0;i<3;++i)execBattleSpellAction(b,game,5,5,action,spell);
            require(b.actor(5).i32(0x510)==100&&v.i32(0x8134)==1,"Parent action starts its retail script");
            require(battleSharedActionScriptFrame(b,retail),"Retail status action must have an audited script owner");
            BattleScriptVisualServices services;services.sharedAction=true;services.castPayloads=true;
            services.genericTargets=true;services.actorFields=true;
            unsigned effects=0,hitEffects=0;std::vector<int> palettes,resets;
            services.effect=[&](int owner,int target,unsigned spread,bool hitOnly,unsigned kind,int id,unsigned variant,unsigned priority){
                require(owner==5&&target==5&&spread==1&&!variant&&priority==7,"Retail effect roles");
                if(!hitOnly&&kind==0&&id==(scriptId==417?75:scriptId==418?74:78))++effects;
                else if(scriptId==419&&hitOnly&&kind==3&&id==46)++hitEffects;
                else throw std::runtime_error("Unexpected scripted status effect");
            };
            services.paletteEffect=[&](int slot,unsigned who,unsigned kind,unsigned color){
                require(slot>=0&&slot<4&&who==1&&kind==1&&color==unsigned(scriptId==417?5:scriptId==418?6:9),"Status action target palette");
                palettes.push_back(slot);
            };
            services.paletteNormal=[&](int slot,unsigned who){require(slot>=0&&slot<4&&who==3,"Status action palette reset");resets.push_back(slot);};
            BattleScriptRuntimeWork work;
            unsigned yields=0;
            for(unsigned i=0;i<32&&v.i32(0x81c0)>=0;++i) {
                if(execNativeBattleScript(work,b,retail,game,5,{}, {}, {},services))++yields;
                v.put32(0x7df4,0);v.put32(0x7df8,0);
            }
            require(v.i32(0x81c0)==-1&&work.completedFrames==1,"Status action script retires");
            if(!(effects==4&&palettes==std::vector<int>{0,1,2,3}&&resets==palettes&&yields==9))
                throw std::runtime_error("Status action visits: effects="+std::to_string(effects)+" palettes="+
                    std::to_string(palettes.size())+" resets="+std::to_string(resets.size())+" yields="+std::to_string(yields));
            std::vector<unsigned> yieldedOpcodes;
            for(const auto& trace:work.trace)if(trace.outcome==Outcome::yielded)yieldedOpcodes.push_back(trace.opcode);
            require(yieldedOpcodes==std::vector<unsigned>{0x1a,0x02,0x02,0x02,0x02,0x1c,0xf5,0xf6,0x1a},
                "Status action yields through the retail fade, target, effect and phase waits");
            require(bool(b.actor(0).u32(0xe0)&status)==casts&&!(b.actor(1).u32(0xe0)&status)&&
                bool(b.actor(2).u32(0xe0)&status)==casts&&bool(b.actor(3).u32(0xe0)&status)==casts,
                "Scripted status queues only when the nonimmune target is cast on");
            require(hitEffects==unsigned(scriptId==419&&scenario.first==0&&casts?3:0),
                "Silence action dispatches its hit effects only for successful targets in the default branch");
            if(scenario.first==115)
                for(unsigned k:{0U,1U,2U,3U})require(b.actor(k).u32(0xbc)&2U,"Formation 115 sets the selected target flags");
            require(game.random.used()==(scenario.first==0?(casts?8U:4U):0U),
                "Formation-dependent gate and sure-hit modifier consume native RNG draws");
            require(b.actor(5).i32(0x46c)==(casts?payload:scriptId)&&b.actor(5).i32(0xa8)==100&&b.actor(5).i32(0x38)==100,
                "Script payload retains its original owner without extra MP payment");
            require(v.u8(0x7db0)==1&&v.u16(0x7db4)==1,"Status action requests damage and apply phases");
            execBattleSpellAction(b,game,5,5,action,spell);
            execBattleSpellAction(b,game,5,5,action,spell);
            require(v.i32(0x8134)==0&&b.actor(5).i32(0x608)==-1,"Parent action retires after the script");
        }
    }
}
void retailUpheaval(const char* root) {
    if(!root)return;
    const auto assets=std::filesystem::path(root);
    BattleScriptBuffer retail;retail.references=1;retail.bytes=Bytes::load(assets/"bsc.dat");
    for(int formation:{113,0,155}) {
        const int magic=formation==155?459:412;
        BattlePersistentState game;loadBattleTables(game,Bytes::load(assets/"boot_data.dat"));
        BattleState b;auto v=b.view();v.put32(0x81c0,UINT32_MAX);v.put32(0x8130,UINT32_MAX);v.put32(0x8bc4,formation);
        for(unsigned k:{0U,1U,2U,3U,4U,5U}) {
            if(k==4&&formation!=155)continue;
            auto a=b.actor(k);a.put8(0,1);a.put32(4,k);a.put32(0x10,k==5?132:k);a.put32(0x14,k==5?1:0);
            a.put32(0x28,30);a.put32(0x2c,1000);a.put32(0x30,700);a.put32(0x38,100);
            a.put32(0xa8,100);a.put32(0x140,32);a.put32(0x144,32);a.put32(0x148,100);a.put32(0x14c,32);
            a.put32(0x150,100);a.put32(0x174,UINT32_MAX);a.put32(0x58,18);a.put32(0x5c,22);
        }
        b.actor(5).put32(0x468,1);b.actor(5).put32(0x46c,magic);b.actor(5).put32(0x434,1);
        game.random.inject({0,0,0,0,0,0,0,0,0,0,0,0});
        for(unsigned i=0;i<13;++i)v.put32(0x8138+4*i,UINT32_MAX);
        BattleActionServices action;
        action.flashPalette=[](unsigned){};action.restoreStatusPalette=[](unsigned){};
        action.setAnimation=[](unsigned,int){};action.waitAnimation=[](unsigned){};
        action.startScript=[&](unsigned bank,unsigned actor,int mode,int id) {
            require(startNativeBattleScript(b,retail,bank,actor,mode,id),"Upheaval action frame");
        };
        BattleSpellServices spell;spell.message=[](const std::string&,int,int){};
        setBattleStartAction(b,game,5,2,action,true);
        for(unsigned i=0;i<3;++i)execBattleSpellAction(b,game,5,5,action,spell);
        require(battleSharedActionScriptFrame(b,retail),"Upheaval must have an audited script owner");
        BattleScriptVisualServices services;services.sharedAction=true;services.castPayloads=true;
        services.genericTargets=true;services.actorFields=true;services.formulaAttack=true;services.shake=true;
        unsigned effects=0;
        services.effect=[&](int owner,int target,unsigned spread,bool hitOnly,unsigned kind,int id,unsigned variant,unsigned priority) {
            require(owner==5&&target==5&&!spread&&!hitOnly&&kind==0&&id==77&&!variant&&priority==7,"Upheaval effect operands");
            ++effects;
        };
        BattleScriptRuntimeWork work;
        std::vector<std::array<int,3>> shakeStages;
        for(unsigned i=0;i<20&&v.i32(0x81c0)>=0;++i) {
            execNativeBattleScript(work,b,retail,game,5,{}, {}, {},services);
            if(formation==155&&!work.trace.empty()&&work.trace.back().outcome==Outcome::yielded)
                shakeStages.push_back({v.i32(0xe4),v.i32(0xf0),v.i32(0xf4)});
            v.put32(0x7df4,0);v.put32(0x7df8,0);
        }
        require(v.i32(0x81c0)==-1&&work.completedFrames==1&&effects==1,"Upheaval executes and retires");
        std::vector<unsigned> yields;
        for(const auto& trace:work.trace)if(trace.outcome==Outcome::yielded)yields.push_back(trace.opcode);
        require(yields==(formation==113?std::vector<unsigned>{0x02,0xf6,0x1c,0xf5,0xf6}:
            std::vector<unsigned>{0x02,0x1c,0xf5,0xf6}),"Upheaval preserves its formation-specific phase order");
        if(formation==113) {
            require((b.actor(0).u32(0xbc)&0x819U)==0x819U,"Formation 113 marks and signals the first target");
            for(unsigned k:{0U,1U,2U,3U})require(!b.actor(k).i32(0xc8),"Formation 113 formula queues zero HP change");
            require(!game.random.used(),"The zero-spread formula consumes no RNG");
        } else {
            for(unsigned k:{0U,1U,2U,3U})require(b.actor(k).i32(0xc8)<0,"Upheaval's default branch queues real damage");
            require(game.random.used()>0,"Upheaval's direct payload consumes RNG");
        }
        if(formation==155) {
            require(b.actor(4).i32(0xc8)<0,"Asmodai's Upheaval includes the fifth party slot");
            require(shakeStages==std::vector<std::array<int,3>>{{1,1,1},{1,2,2},{0,0,0},{0,0,0}},
                "Upheaval must strengthen the shake and clear it before the damage phase");
            require(b.actor(5).i32(0x38)==100,"Asmodai's Upheaval must preserve MP");
        }
        execBattleSpellAction(b,game,5,5,action,spell);execBattleSpellAction(b,game,5,5,action,spell);
        require(v.i32(0x8134)==0&&b.actor(5).i32(0x608)==-1,"Upheaval parent action retires");
    }
}
void retailDoubleshot(const char* root) {
    if(!root)return;
    const auto assets=std::filesystem::path(root);
    BattleScriptBuffer retail;retail.references=1;retail.bytes=Bytes::load(assets/"bsc.dat");
    BattlePersistentState game;loadBattleTables(game,Bytes::load(assets/"boot_data.dat"));
    BattleState b;auto v=b.view();v.put32(0x81c0,UINT32_MAX);v.put32(0x8130,UINT32_MAX);
    for(unsigned k:{2U,5U}) {
        auto a=b.actor(k);a.put8(0,1);a.put32(4,k);a.put32(0x14,k==5?1:0);
        a.put32(0x28,30);a.put32(0x2c,1000);a.put32(0x30,700);a.put32(0x38,100);
        a.put32(0xa8,100);a.put32(0x140,32);a.put32(0x144,32);a.put32(0x148,100);
        a.put32(0x14c,32);a.put32(0x150,100);a.put32(0x174,UINT32_MAX);
        a.put32(0x58,18);a.put32(0x5c,22);
    }
    b.actor(2).put64(8,11);game.members[10];
    b.actor(2).put32(0x434,4);b.actor(2).put64(0x448,battleActorHandle(5));
    game.random.inject(std::vector<std::uint32_t>(64,0));
    require(startNativeBattleScript(b,retail,1,2,4,416)&&battleSharedActionScriptFrame(b,retail),
        "Doubleshot must use the shared retail action-script owner");
    BattleScriptVisualServices services;services.sharedAction=true;services.genericTargets=true;services.actorFields=true;
    unsigned effects=0;
    services.effect=[&](int owner,int target,unsigned spread,bool hitOnly,unsigned kind,int id,unsigned variant,unsigned priority) {
        require(owner==2&&target==2&&spread==1&&!hitOnly&&kind==0&&id==73&&!variant&&priority==7,
            "Doubleshot effect operands");
        ++effects;
    };
    BattleScriptRuntimeWork work;
    for(unsigned i=0;i<32&&v.i32(0x81c0)>=0;++i) {
        execNativeBattleScript(work,b,retail,game,5,{}, {}, {},services);
        v.put32(0x7df4,0);v.put32(0x7df8,0);
    }
    require(v.i32(0x81c0)==-1&&work.completedFrames==1&&effects==1,"Doubleshot script retires");
    unsigned attacks=0,phases=0,waits=0;
    for(const auto& trace:work.trace) {
        if(trace.opcode==0x6e)++attacks;
        if(trace.opcode==0xf5)++phases;
        if(trace.opcode==0x02)++waits;
    }
    require(attacks==6&&phases==6&&waits==7&&v.u32(0x7e9c)==1&&v.u64(0x7ea0)==battleActorHandle(5)&&
        !(b.actor(2).u32(0xb8)&0xe000U)&&!v.u32(0x81c8),
        "Doubleshot executes six physical packets and clears its attack modifiers");
}
void retailDecisiveShot(const char* root) {
    if(!root)return;
    const auto assets=std::filesystem::path(root);
    BattleScriptBuffer retail;retail.references=1;retail.bytes=Bytes::load(assets/"bsc.dat");
    BattlePersistentState game;loadBattleTables(game,Bytes::load(assets/"boot_data.dat"));
    BattleState b;auto v=b.view();v.put32(0x81c0,UINT32_MAX);v.put32(0x8130,UINT32_MAX);
    for(unsigned k:{2U,5U}) {
        auto a=b.actor(k);a.put8(0,1);a.put32(4,k);a.put32(0x14,k==5?1:0);
        a.put32(0x2c,20000);a.put32(0x30,20000);a.put32(0xa8,100);
    }
    b.actor(2).put32(0x434,4);b.actor(2).put64(0x448,battleActorHandle(5));
    require(startNativeBattleScript(b,retail,1,2,4,415)&&battleSharedActionScriptFrame(b,retail),
        "Decisive Shot must use the shared retail action-script owner");
    BattleScriptVisualServices services;services.sharedAction=true;services.genericTargets=true;
    services.actorFields=true;services.formulaAttack=true;
    unsigned effects=0;
    services.effect=[&](int owner,int target,unsigned spread,bool hitOnly,unsigned kind,int id,unsigned variant,unsigned priority) {
        require(owner==2&&target==2&&spread==1&&!hitOnly&&kind==0&&id==72&&!variant&&priority==7,
            "Decisive Shot effect operands");
        ++effects;
    };
    BattleScriptRuntimeWork work;
    for(unsigned i=0;i<20&&v.i32(0x81c0)>=0;++i) {
        execNativeBattleScript(work,b,retail,game,5,{}, {}, {},services);
        v.put32(0x7df4,0);v.put32(0x7df8,0);
    }
    require(v.i32(0x81c0)==-1&&work.completedFrames==1&&effects==1,"Decisive Shot script retires");
    unsigned attacks=0,phases=0;
    for(const auto& trace:work.trace) {
        if(trace.opcode==0x6e)++attacks;
        if(trace.opcode==0xf5)++phases;
    }
    require(attacks==2&&phases==2&&b.actor(5).i32(0xc8)==-9999&&b.actor(2).i32(0xc8)==-9999&&
        (b.actor(5).u32(0xbc)&0x19U)==0x19U&&(b.actor(2).u32(0xbc)&0x19U)==0x19U&&
        !(b.actor(2).u32(0xb8)&0xe000U)&&!v.u32(0x81c8)&&!game.random.used(),
        "Decisive Shot queues its original damage for target and caster without consuming RNG");
}
void retailMissing(const char* root) {
    if(!root)return;
    const auto assets=std::filesystem::path(root);
    BattleScriptBuffer retail;retail.references=1;retail.bytes=Bytes::load(assets/"bsc.dat");
    for(unsigned roll:{15U,16U}) {
        BattlePersistentState game;loadBattleTables(game,Bytes::load(assets/"boot_data.dat"));
        BattleState b;auto v=b.view();v.put32(0x81c0,UINT32_MAX);v.put32(0x8130,UINT32_MAX);
        for(unsigned k:{0U,1U,2U,3U,5U}) {
            auto a=b.actor(k);a.put8(0,1);a.put32(4,k);a.put32(0x14,k==5?1:0);
            a.put32(0x28,30);a.put32(0x2c,1000);a.put32(0x30,700);a.put32(0x34,100+25*k);
            a.put32(0x38,100);a.put32(0xa8,100);a.put32(0x140,32);a.put32(0x144,32);
            a.put32(0x148,100);a.put32(0x14c,32);a.put32(0x150,100);a.put32(0x174,UINT32_MAX);
            a.put32(0x58,18);a.put32(0x5c,22);
            if(k!=5)a.put32(0xbc,2);
        }
        b.actor(5).put32(0x434,1);game.random.inject(std::vector<std::uint32_t>(64,roll));
        require(startNativeBattleScript(b,retail,1,5,4,414)&&battleSharedActionScriptFrame(b,retail),
            "Missing must use the shared retail action-script owner");
        BattleScriptVisualServices services;services.sharedAction=true;services.castPayloads=true;
        services.genericTargets=true;services.actorFields=true;services.formulaAttack=true;
        unsigned effects=0,hitEffects=0,palettes=0,resets=0;
        services.effect=[&](int owner,int target,unsigned spread,bool hitOnly,unsigned kind,int id,unsigned variant,unsigned priority) {
            require(owner==5&&!hitOnly&&!variant&&priority==7,"Missing effect roles");
            if(!spread&&kind==0&&id==76&&target==5)++effects;
            else if(spread&&kind==3&&id==21)++hitEffects;
            else throw std::runtime_error("Unexpected Missing effect");
        };
        services.paletteEffect=[&](int slot,unsigned who,unsigned kind,unsigned color) {
            require(slot==5&&who==1&&kind==1&&!color,"Missing target palette");++palettes;
        };
        services.paletteNormal=[&](int slot,unsigned who) {
            require(slot==5&&who==3,"Missing palette reset");++resets;
        };
        BattleScriptRuntimeWork work;
        for(unsigned i=0;i<32&&v.i32(0x81c0)>=0;++i) {
            execNativeBattleScript(work,b,retail,game,5,{}, {}, {},services);
            v.put32(0x7df4,0);v.put32(0x7df8,0);
        }
        require(v.i32(0x81c0)==-1&&work.completedFrames==1&&effects==1&&palettes==1&&resets==1,
            "Missing visits its retail targets and retires");
        unsigned formula=0,casts=0,phases=0;
        for(const auto& trace:work.trace) {
            if(trace.pc==132981)++formula;
            if(trace.pc==133053)++casts;
            if(trace.opcode==0xf5)++phases;
        }
        require(formula==1&&casts==(roll==15?4U:0U)&&phases==1&&
            hitEffects==(roll==15?4U:0U)&&game.random.used()==4,
            "Missing uses the inclusive 15 percent Confuse gate");
        for(unsigned k=0;k<4;++k)
            require(b.actor(k).i32(0xd0)==-int((100+25*k)*12/100)&&
                bool(b.actor(k).u32(0xe0)&0x400U)==(roll==15)&&bool(b.actor(k).u32(0xbc)&2U)==(roll==16),
                "Missing queues per-target maximum MP damage and preserves its conditional result handling");
    }
}
void retailToadsong(const char* root) {
    if(!root)return;
    const auto assets=std::filesystem::path(root);
    BattleScriptBuffer retail;retail.references=1;retail.bytes=Bytes::load(assets/"bsc.dat");
    struct Case {unsigned roll,hitRoll,status,immunity;int payload,effect;};
    const Case cases[]{
        {0,0,0x20,0,30,46},{40,0,0x20,0,30,46},{41,0,0x800,0,29,47},
        {80,0,0x800,0,29,47},{81,0,0,0,408,0},{100,0,0,0,408,0},
        {40,9998,0,0,30,0},{80,9998,0,0,29,0},{40,0,0,0x20,30,0},{80,0,0,0x800,29,0}};
    for(const auto& c:cases) {
        BattlePersistentState game;loadBattleTables(game,Bytes::load(assets/"boot_data.dat"));
        BattleState b;auto v=b.view();v.put32(0x81c0,UINT32_MAX);v.put32(0x8130,UINT32_MAX);
        for(unsigned k:{0U,1U,5U}) {
            auto a=b.actor(k);a.put8(0,1);a.put32(4,k);a.put32(0x14,k==5?1:0);
            a.put32(0x2c,1000);a.put32(0x30,700);a.put32(0x38,100);a.put32(0xa8,100);
            a.put32(0x174,UINT32_MAX);
        }
        b.actor(0).put32(0x94,c.immunity);
        b.actor(5).put64(0x448,battleActorHandle(0));b.actor(5).put32(0x46c,408);
        game.random.inject({c.roll,c.hitRoll});
        require(startNativeBattleScript(b,retail,1,5,4,408)&&battleSharedActionScriptFrame(b,retail),
            "Toadsong must use the shared retail action-script owner");
        BattleScriptVisualServices services;services.sharedAction=true;services.castPayloads=true;
        services.genericTargets=true;services.actorFields=true;
        std::vector<std::pair<int,unsigned>> effects;
        services.effect=[&](int owner,int target,unsigned spread,bool hitOnly,unsigned kind,int id,unsigned variant,unsigned priority) {
            require(owner==5&&target==5&&spread==1&&!hitOnly&&kind==3&&priority==7,"Toadsong effect roles");
            effects.emplace_back(id,variant);
        };
        BattleScriptRuntimeWork work;
        unsigned effectWaits=0;
        std::uint32_t queuedStatus=0, payloadOutcome=0;
        for(unsigned i=0;i<32&&v.i32(0x81c0)>=0;++i) {
            execNativeBattleScript(work,b,retail,game,5,{}, {}, {},services);
            if((v.u32(0x7df4)&8U)&&++effectWaits==2) {
                queuedStatus=b.actor(0).u32(0xe0);
                payloadOutcome=b.actor(0).u32(0xbc);
                require(!b.actor(1).u32(0xe0)&&!b.actor(5).u32(0xe0),"Toadsong queues status only on the preset target");
            }
            v.put32(0x7df4,0);v.put32(0x7df8,0);
        }
        require(v.i32(0x81c0)==-1&&work.completedFrames==1&&effectWaits==2,
            "Toadsong crosses both effect waits and retires");
        require(!effects.empty()&&effects[0]==std::pair<int,unsigned>{186,0}&&
            effects.size()==(c.effect?2U:1U)&&(!c.effect||effects[1]==std::pair<int,unsigned>{c.effect,c.effect==46?3U:0U}),
            "Toadsong status visuals follow only successful application");
        require(queuedStatus==c.status&&
            !b.actor(0).i32(0xc8)&&!b.actor(0).i32(0xd0)&&b.actor(5).i32(0x38)==100,
            "Toadsong queues one status on the preset target without HP or MP changes");
        require(b.actor(5).i32(0x46c)==c.payload&&(c.status?bool(payloadOutcome&0x80U):bool(payloadOutcome&2U))&&
            game.random.used()==(c.payload==408?1U:2U),"Toadsong branch, miss and RNG ownership");
    }
}
void retailEyeGouge(const char* root) {
    if(!root)return;
    const auto assets=std::filesystem::path(root);
    BattleScriptBuffer retail;retail.references=1;retail.bytes=Bytes::load(assets/"bsc.dat");
    struct Case {unsigned roll,evade,lock,immunity;bool hit,blind;};
    for(const Case c:std::array<Case,6>{{{0,0,0,0,true,true},{70,0,0,0,true,true},{71,0,0,0,true,false},
                      {0,255,0,0,false,false},{0,0,0x10000,0,true,false},{0,0,0,4,true,false}}}) {
        BattlePersistentState game;loadBattleTables(game,Bytes::load(assets/"boot_data.dat"));
        BattleState b;auto v=b.view();v.put32(0x81c0,UINT32_MAX);v.put32(0x8130,UINT32_MAX);
        for(unsigned k:{0U,5U}) {
            auto a=b.actor(k);a.put8(0,1);a.put32(4,k);a.put32(0x14,k==5?1:0);
            a.put32(0x28,30);a.put32(0x2c,1000);a.put32(0x30,700);
            a.put32(0x4c,40);a.put32(0x50,20);a.put32(0xa8,100);a.put32(0x140,32);a.put32(0x144,32);
            a.put32(0x148,100);a.put32(0x14c,32);a.put32(0x150,100);
            a.put32(0x174,UINT32_MAX);a.put32(0x58,18);a.put32(0x5c,22);
        }
        b.actor(0).put32(0x64,c.evade);b.actor(0).put32(0xb8,c.lock);b.actor(0).put32(0x94,c.immunity);
        b.actor(5).put32(0x434,1);game.random.inject(std::vector<std::uint32_t>(64,c.roll));
        require(startNativeBattleScript(b,retail,1,5,4,409)&&battleSharedActionScriptFrame(b,retail),
            "Eye Gouge must use the shared retail action-script owner");
        BattleScriptVisualServices services;services.sharedAction=true;services.castPayloads=true;
        services.genericTargets=true;services.actorFields=true;
        services.effect=[](int,int,unsigned,bool,unsigned,int,unsigned,unsigned){};
        services.paletteEffect=[](int,unsigned,unsigned,unsigned){};
        services.paletteNormal=[](int,unsigned){};
        BattleScriptRuntimeWork work;
        for(unsigned i=0;i<64&&v.i32(0x81c0)>=0;++i) {
            execNativeBattleScript(work,b,retail,game,5,{}, {}, {},services);
            v.put32(0x7df4,0);v.put32(0x7df8,0);
        }
        require(v.i32(0x81c0)==-1&&work.completedFrames==1,"Eye Gouge script retires");
        require((b.actor(0).i32(0xc8)<0)==c.hit,"Eye Gouge queues physical-formula HP damage only on a hit");
        require(bool(b.actor(0).u32(0xe0)&4U)==c.blind,"Eye Gouge gates Flash by hit, threshold and immunity");
    }
}
void retailCausticSpittle(const char* root) {
    if(!root)return;
    const auto assets=std::filesystem::path(root);
    BattleScriptBuffer retail;retail.references=1;retail.bytes=Bytes::load(assets/"bsc.dat");
    for(unsigned roll:{0U,50U,51U,100U}) {
        BattlePersistentState game;loadBattleTables(game,Bytes::load(assets/"boot_data.dat"));
        BattleState b;auto v=b.view();v.put32(0x81c0,UINT32_MAX);v.put32(0x8130,UINT32_MAX);
        for(unsigned k:{0U,1U,2U,3U,5U}) {
            auto a=b.actor(k);a.put8(0,1);a.put32(4,k);a.put32(0x14,k==5?1:0);
            a.put32(0x28,30);a.put32(0x2c,1000);a.put32(0x30,k==0?1:700);
            a.put32(0x38,100);a.put32(0xa8,100);a.put32(0x140,32);a.put32(0x144,32);
            a.put32(0x148,100);a.put32(0x14c,32);a.put32(0x150,100);a.put32(0x174,UINT32_MAX);
            a.put32(0x58,18);a.put32(0x5c,22);
        }
        b.actor(5).put32(0x434,1);game.random.inject(std::vector<std::uint32_t>(64,roll));
        require(startNativeBattleScript(b,retail,1,5,4,413)&&battleSharedActionScriptFrame(b,retail),
            "Caustic Spittle must use the shared retail action-script owner");
        BattleScriptVisualServices services;services.sharedAction=true;services.castPayloads=true;
        services.genericTargets=true;services.actorFields=true;
        unsigned effects=0,poisonEffects=0,palettes=0,resets=0;
        services.effect=[&](int owner,int target,unsigned spread,bool hitOnly,unsigned kind,int id,unsigned variant,unsigned priority) {
            require(owner==5&&spread==1&&kind==3&&!variant&&priority==7,"Caustic Spittle effect roles");
            if(!hitOnly&&id==194&&target==5)++effects;
            else if(hitOnly&&id==38&&target==5)++poisonEffects;
            else throw std::runtime_error("Unexpected Caustic Spittle effect target="+std::to_string(target)+
                " id="+std::to_string(id)+" hitOnly="+std::to_string(hitOnly));
        };
        services.paletteEffect=[&](int slot,unsigned who,unsigned kind,unsigned color) {
            require(slot==5&&who==1&&kind==1&&color==3,"Caustic Spittle palette");++palettes;
        };
        services.paletteNormal=[&](int slot,unsigned who) {
            require(slot>=0&&slot<4&&who==3,"Caustic Spittle palette reset");++resets;
        };
        BattleScriptRuntimeWork work;
        for(unsigned i=0;i<32&&v.i32(0x81c0)>=0;++i) {
            execNativeBattleScript(work,b,retail,game,5,{}, {}, {},services);
            v.put32(0x7df4,0);v.put32(0x7df8,0);
        }
        require(v.i32(0x81c0)==-1&&work.completedFrames==1&&effects==1&&palettes==1&&resets==1,
            "Caustic Spittle visits its retail targets and retires");
        unsigned damage=0,slow=0,poison=0;
        for(const auto& trace:work.trace) {
            if(trace.pc==132709)++damage;
            if(trace.pc==132816)++slow;
            if(trace.pc==132842)++poison;
        }
        require(damage==1&&slow==3&&poison==(roll<=50?3U:0U)&&poisonEffects==(roll<=50?3U:0U),
            "Caustic Spittle skips lethal targets and applies its random-gated Poison");
    }
}
void enemyScriptShake() {
    // Baugauven's SHAKE operands. The isolated wait lets us inspect the
    // live shake table before the following SHAKE_STOP.
    const auto bytes=script({0x32,3,0,2,0x02,1,0x33,0xff});
    auto b=image();
    constexpr unsigned backgroundShake=0xe4, actorShake=0x100;
    const std::array<std::uint32_t,7> started{1,0,0,3,0,0,2}, original{1,2,3,4,5,6,7};
    for(unsigned i=0;i<original.size();++i) {
        b.view().put32(backgroundShake+4*i,original[i]);
        b.view().put32(actorShake+4*i,original[i]);
    }
    require(startNativeBattleScript(b,bytes,0,5,100,0),"Enemy shake frame");
    BattlePersistentState persistent;
    BattleScriptRuntimeWork archived;
    require(unsupported([&]{execNativeBattleScript(archived,b,bytes,persistent,5);})==
        "Native BattleScriptExec retained pc=28 opcode=50 owner=5 selected=5: Opcode 50 has not been reconstructed",
        "Archived enemy shake boundary");
    for(unsigned i=0;i<original.size();++i)
        require(b.view().u32(backgroundShake+4*i)==original[i],"Missing shake service leaves background intact");

    BattleScriptVisualServices services;
    services.shake=true;
    BattleScriptRuntimeWork work;
    require(execNativeBattleScript(work,b,bytes,persistent,5,{}, {}, {},services),"Enemy shake runs before the scripted wait");
    for(unsigned i=0;i<started.size();++i)
        require(b.view().u32(backgroundShake+4*i)==started[i]&&b.view().u32(actorShake+4*i)==original[i],
            "SHAKE writes only the original background fields");

    b.view().put32(0x7df4,b.view().u32(0x7df4)&~2U);
    b.view().put32(0x7df8,0);
    require(!execNativeBattleScript(work,b,bytes,persistent,5,{}, {}, {},services)&&work.completedFrames==1&&!persistent.random.used(),
        "Enemy shake clears and retires without an RNG draw");
    for(unsigned i=0;i<original.size();++i)
        require(!b.view().u32(backgroundShake+4*i)&&b.view().u32(actorShake+4*i)==original[i],
            "SHAKE_STOP clears only the original background shake table");
}
void playerScriptModel() {
    for(unsigned model:{0U,17U,65535U}) {
        const auto bytes=script({0x38,std::uint8_t(model>>8),std::uint8_t(model),0x83,0x24,0xff});
        BattleState b;BattlePersistentState game;auto v=b.view();auto a=b.actor(0);
        v.put32(0x81c0,UINT32_MAX);v.put32(0x8130,UINT32_MAX);
        a.put8(0,1);a.put32(4,0);a.put32(0x10,7);a.put32(0x14,0);a.put64(8,8);
        auto member=game.members[7].view();
        require(startNativeBattleScript(b,bytes,0,0,0,0),"Player model script frame");
        BattleScriptRuntimeWork retained;
        require(unsupported([&]{execNativeBattleScript(retained,b,bytes,game,5);}).find("Opcode 56 has not been reconstructed")!=std::string::npos,
            "Missing player model service preserves the archived boundary");
        std::vector<unsigned> calls;
        BattleScriptVisualServices services;
        services.playerModel=[&](int selected,unsigned image,unsigned palette,unsigned animation){
            setBattleScriptPlayerModel(b,game,selected,image,palette,animation,
                [&](unsigned slot){
                    require(slot==0&&member.u16(0xb2)==model&&member.u8(0xb0)==(model!=0)&&
                        member.u8(0xb4)==0x83&&member.u8(0xb5)==0x24,"Player model operands precede refresh");
                    calls.push_back(1);
                },[&](unsigned slot){require(slot==0,"Wait animation targets selected player");calls.push_back(2);});
        };
        BattleScriptRuntimeWork work;
        require(!execNativeBattleScript(work,b,bytes,game,5,{},{},{},services)&&work.completedFrames==1&&
            calls==std::vector<unsigned>{1,2}&&!game.random.used(),
            "Player model refreshes and restores wait animation before script completion");
        a.put8(0,0);services.playerModel(0,model,0x83,0x24);
        require(calls==std::vector<unsigned>{1,2,1,2},"Player model operation does not test the actor's present flag");
        const auto saved=member.bytes().data;const auto callsBefore=calls;
        setBattleScriptPlayerModel(b,game,-1,1,2,3,{},{});
        b.actor(5).put32(0x14,1);
        setBattleScriptPlayerModel(b,game,5,1,2,3,{},{});
        require(member.bytes().data==saved&&calls==callsBefore,"Invalid selection and enemy leave the player model unchanged");
        a.put64(8,0);
        require(unsupported([&]{setBattleScriptPlayerModel(b,game,0,1,2,3,[](unsigned){},[](unsigned){});}).find("persistent member")!=std::string::npos&&member.bytes().data==saved,
            "A missing persistent member retains an explicit boundary");
    }
}
void enemyScriptModel() {
    for(const bool animate:{false,true})for(const int depth:{0,1}) {
        const auto bytes=script({0x35,0,89,0x83,std::uint8_t(animate),0xff});
        BattleState b;
        BattlePersistentState persistent;
        auto v=b.view(), enemy=b.actor(5);
        v.put32(0x81c0,UINT32_MAX);
        v.put32(0x8130,UINT32_MAX);
        for(unsigned i=0;i<13;++i)v.put32(0x8138+4*i,UINT32_MAX);
        enemy.put32(4,5);
        enemy.put32(0x14,1);
        enemy.put8(0,1);
        enemy.put32(0x30,2700);
        enemy.put32(0xbc,0x10);
        enemy.put32(0x608,depth);
        if(depth) {
            v.put32(0x8134,1);
            v.put32(0x8138,5);
            enemy.put8(0x504,1);
            enemy.put32(0x528,11);
        }
        unsigned loads=0,hidden=0;
        BattleActionServices actions;
        actions.hideStatus=[&](unsigned slot){require(slot==5,"Hide status for the selected enemy");++hidden;};
        BattleEnemyTransformServices transform;
        transform.model=[&](unsigned slot,int model,int variant) {
            require(slot==5&&model==89&&variant==0x83&&(enemy.u32(0xbc)&0x4000U),"Original model word, unsigned variation and result bit");
            ++loads;
        };
        const auto before=b.words;
        require(!setBattleScriptEnemyModel(b,persistent,-1,89,0,animate,actions,transform)&&
            !setBattleScriptEnemyModel(b,persistent,0,89,0,animate,actions,transform)&&b.words==before,
            "Invalid selections and party actors leave the battle unchanged");
        enemy.put8(0,0);
        require(setBattleScriptEnemyModel(b,persistent,5,89,0,animate,actions,transform)&&
            enemy.u32(0xbc)==0x4010&&!loads&&!hidden&&enemy.i32(0x608)==depth,
            "An absent enemy yields with its result flag and without loading a model");
        enemy.put8(0,1);
        enemy.put32(0xbc,0x10);
        require(startNativeBattleScript(b,bytes,0,5,100,0),"Enemy model script frame");
        BattleScriptRuntimeWork retained;
        require(unsupported([&]{execNativeBattleScript(retained,b,bytes,persistent,5);}).find(
            "Opcode 53 has not been reconstructed")!=std::string::npos&&!loads,"Historical model boundary remains available");
        BattleScriptVisualServices visuals;
        visuals.enemyModel=[&](int slot,int model,int variant,bool flicker){
            return setBattleScriptEnemyModel(b,persistent,slot,model,variant,flicker,actions,transform);
        };
        BattleScriptRuntimeWork work;
        require(execNativeBattleScript(work,b,bytes,persistent,5,{}, {}, {},visuals)&&work.instructions==1&&
            v.i32(0x81c0)==0&&v.i32(0x81e0)==33,"Model swap yields with the next script PC");
        const unsigned record=0x508+32*(depth?2:0);
        require(enemy.i32(record)==21&&enemy.i32(record+8)==(animate?0:100)&&enemy.i32(0x608)==(depth?2:0)&&
            (!depth||enemy.i32(0x528)==11)&&enemy.u32(0xbc)==0x10&&enemy.i32(0x30)==2700&&
            loads==1&&hidden==unsigned(!depth)&&!persistent.random.used(),"Model swap queues the original transform action without changing combat state");
    }
}
void actorScriptPosition() {
    const auto bytes=script({0x53,2,0xff,0xfd,0x00,0x96,0xff});
    for(const int selected:{-1,4,12,13}) {
        auto b=image();
        BattlePersistentState persistent;
        require(startNativeBattleScript(b,bytes,0,5,100,0),"Position script frame");
        b.view().put32(0x81dc,std::uint32_t(selected));
        BattleScriptRuntimeWork retained;
        require(unsupported([&]{execNativeBattleScript(retained,b,bytes,persistent,5);}).find(
            "Opcode 83 has not been reconstructed")!=std::string::npos,"Historical position boundary");
        unsigned positions=0;
        BattleScriptVisualServices visuals;
        visuals.position=[&](int slot,unsigned mode,int x,int y) {
            require(slot==selected&&mode==2&&x==-3&&y==150,"SET_POS passes the selected actor and signed big-endian coordinates");
            ++positions;
        };
        BattleScriptRuntimeWork work;
        require(!execNativeBattleScript(work,b,bytes,persistent,5,{}, {}, {},visuals)&&work.completedFrames==1&&
            work.trace.front().next==34&&positions==unsigned(selected>=0&&selected<13)&&!persistent.random.used(),
            "SET_POS advances six bytes without yielding or drawing RNG");
    }
}
void sceneScriptCast() {
    // Drake's scripted Esuna shape (bank 0, PC 9747): 6E 03 flag p3 ind power:be16 magic:be16.
    const auto bytes=script({0x6e,3,0,0,0,0,75,0,70,0xff});
    BattleScriptVisualServices visuals;visuals.sceneCast=true;visuals.castPayloads=true;
    const auto arrange=[](BattleState& b,BattlePersistentState& game){
        auto caster=b.actor(5);caster.put8(0,1);caster.put32(4,5);caster.put32(0x14,1);caster.put32(0x38,17);
        auto target=b.actor(0);target.put8(0,1);target.put32(4,0);target.put32(0x30,19);target.put32(0xb4,4);
        b.view().put32(0x81c0,UINT32_MAX);b.view().put32(0x7f08,1);b.view().put64(0x7f10,battleActorHandle(0));
        game.magic[70].view().put16(0x40,4);game.random.inject({11,13,17,19});
    };
    for(unsigned bank:{0U,1U}){
        BattleState b;BattlePersistentState game;arrange(b,game);
        require(startNativeBattleScript(b,bytes,bank,5,4,0),"Scripted scene cast did not start");
        auto expected=b;auto expectedGame=game;
        BattleScriptRuntimeWork work;
        if(bank==0){
            applyBattleScriptMagicAttack(expected,expectedGame,5,70,75,true);
            std::vector<unsigned> atbResets;
            const auto resetATB=[&](unsigned slot){atbResets.push_back(slot);};
            require(!execNativeBattleScript(work,b,bytes,game,5,{}, {},resetATB,visuals)&&work.completedFrames==1&&
                work.trace.front().next==37&&work.trace.front().completed,"Bank-0 ATK_CAST executes and consumes nine bytes");
            // The following END_ACTION pops the frame and resets the owner's ATB (mode 4).
            expected.view().put32(0x81c0,UINT32_MAX);expected.view().put32(0x81e4,255);
            require(b.words==expected.words&&game.random.used()==expectedGame.random.used()&&b.actor(5).i32(0x38)==17,
                "Bank-0 ATK_CAST uses the same resolver and leaves MP unchanged");
            require(atbResets==std::vector<unsigned>{5},"Mode-4 END_ACTION resets only the owner's ATB");
        }else{
            const auto stop=unsupported([&]{execNativeBattleScript(work,b,bytes,game,5,{}, {}, {},visuals);});
            require(stop.find("Opcode 110 has not been reconstructed")!=std::string::npos&&!game.random.used(),
                "Bank-0 cast support leaves bank-1 admission unchanged");
        }
    }
    {   // Without the service the archived boundary is unchanged: no write, no RNG draw.
        BattleState b;BattlePersistentState game;arrange(b,game);
        require(startNativeBattleScript(b,bytes,0,5,4,0),"Archived scene cast did not start");
        BattleScriptRuntimeWork work;
        require(unsupported([&]{execNativeBattleScript(work,b,bytes,game,5);})==
            "Native BattleScriptExec retained pc=28 opcode=110 owner=5 selected=5: Opcode 110 has not been reconstructed"&&
            !game.random.used()&&b.actor(0).i32(0x30)==19&&b.actor(0).u32(0xb4)==4&&b.actor(0).u32(0xbc)==0&&
            b.actor(5).i32(0x46c)==0&&b.actor(5).i32(0xa8)==0,"Archived bank-0 ATK_CAST boundary");
    }
    {   // Original guard: magic <= 0 casts nothing but still consumes the nine-byte instruction.
        const auto none=script({0x6e,3,0,0,0,0,75,0,0,0x02,1,0xff});
        BattleState b;BattlePersistentState game;arrange(b,game);
        require(startNativeBattleScript(b,none,0,5,4,0),"Empty scene cast did not start");
        BattleScriptRuntimeWork work;
        require(execNativeBattleScript(work,b,none,game,5,{}, {}, {},visuals)&&work.trace.front().next==37&&
            !game.random.used()&&b.actor(0).i32(0x30)==19&&b.actor(0).u32(0xb4)==4&&b.actor(5).i32(0x46c)==0,
            "ATK_CAST with magic 0 leaves the caster, targets and RNG untouched");
    }
    {   // A payload family no native owner holds stays an explicit stop.
        BattleState b;BattlePersistentState game;arrange(b,game);game.magic[70].view().put16(0x22,7);
        require(startNativeBattleScript(b,bytes,0,5,4,0),"Unowned scene cast did not start");
        BattleScriptRuntimeWork work;
        require(unsupported([&]{execNativeBattleScript(work,b,bytes,game,5,{}, {}, {},visuals);})
            .find("Script ATTACK magic requires its native damage payload owner")!=std::string::npos&&!game.random.used(),
            "Unowned bank-0 payload family is not approximated");
    }
    {   // Sibling ATTACK sub-operations are not admitted by the cast service.
        const auto physical=script({0x6e,0,0,0,0,0,150,0,0,0,1,0xff});
        BattleState b;BattlePersistentState game;arrange(b,game);
        require(startNativeBattleScript(b,physical,0,5,4,0),"Scene physical did not start");
        BattleScriptRuntimeWork work;
        require(unsupported([&]{execNativeBattleScript(work,b,physical,game,5,{}, {}, {},visuals);})
            .find("Battle script ATTACK sub-operation requires its native owner")!=std::string::npos&&!game.random.used(),
            "Bank-0 cast service leaves ATK_PHYSICAL explicit");
    }
    require(battleScriptSceneCastLegacyBoundary("BattleScene retained Native BattleScriptExec retained pc=9747 opcode=110 owner=5 selected=5: Opcode 110 has not been reconstructed: formation 50 from Map 405"),
        "Archived missing scene-cast owner is recognized");
    require(!battleScriptSceneCastLegacyBoundary("BattleScene retained Native BattleScriptExec retained pc=9766 opcode=61 owner=5 selected=5: Opcode 61 has not been reconstructed: formation 50 from Map 405")&&
        !battleScriptSceneCastLegacyBoundary("Native BattleScriptExec retained pc=9747 opcode=110 owner=5 selected=5: Opcode 110 has not been reconstructed"),
        "Other stops are not mistaken for the archived scene-cast boundary");
}
}
void scenePhysicalAttack() {
    // Monster 94's "Jump" (bank 0, PC 12416): 6E 00 flag p3 ind power:be16 element race status:be16.
    const auto bytes=script({0x6e,0,0,0,0,0,200,0,0,0,5,0xff});
    BattleScriptVisualServices visuals;visuals.scenePhysical=true;
    const auto arrange=[](BattleState& b,BattlePersistentState& game){
        auto attacker=b.actor(5);attacker.put8(0,1);attacker.put32(4,5);attacker.put32(0x10,94);attacker.put32(0x14,1);
        attacker.put32(0x28,30);attacker.put32(0x2c,1000);attacker.put32(0x30,700);attacker.put32(0xa8,100);attacker.put32(0x174,UINT32_MAX);
        for(unsigned off:{0x140U,0x144U,0x14cU})attacker.put32(off,32);attacker.put32(0x148,100);attacker.put32(0x150,100);
        attacker.put32(0x1f4,20);attacker.put32(0x1f8,4);
        auto target=b.actor(0);target.put8(0,1);target.put32(4,0);target.put32(0x10,0);target.put32(0x14,0);
        target.put32(0x28,30);target.put32(0x2c,2000);target.put32(0x30,1900);target.put32(0xa8,100);target.put32(0x174,UINT32_MAX);
        for(unsigned off:{0x140U,0x144U,0x14cU})target.put32(off,32);target.put32(0x148,100);target.put32(0x150,100);
        b.view().put32(0x81c0,UINT32_MAX);b.view().put32(0x7f08,1);b.view().put64(0x7f10,battleActorHandle(0));
        game.members[0];game.random.inject({11,1234,9000,43,8127,9999,4321,9});
    };
    {
        BattleState b;BattlePersistentState game;arrange(b,game);
        require(startNativeBattleScript(b,bytes,0,5,4,0),"Scene physical did not start");
        auto expected=b;auto expectedGame=game;
        applyBattleScriptPhysicalAttack(expected,expectedGame,5,200,0,0,5,false);
        std::vector<unsigned> atb;
        BattleScriptRuntimeWork work;
        require(!execNativeBattleScript(work,b,bytes,game,5,{}, {},[&](unsigned slot){atb.push_back(slot);},visuals)&&
            work.trace.front().next==39&&work.trace.front().completed,"Bank-0 ATK_PHYSICAL executes and consumes eleven bytes");
        expected.view().put32(0x81c0,UINT32_MAX);expected.view().put32(0x81e4,255);
        require(b.words==expected.words&&game.random.used()==expectedGame.random.used()&&expectedGame.random.used()>0,
            "Bank-0 ATK_PHYSICAL uses the ARM-verified physical owner with its RNG draws");
        require(atb==std::vector<unsigned>{5},"Mode-4 END_ACTION resets only the owner's ATB");
    }
    {   // Without the service: the archived boundary, no write, no draw.
        BattleState b;BattlePersistentState game;arrange(b,game);
        require(startNativeBattleScript(b,bytes,0,5,4,0),"Archived scene physical did not start");
        const auto before=b.actor(0).i32(0x30);BattleScriptRuntimeWork work;
        require(unsupported([&]{execNativeBattleScript(work,b,bytes,game,5);})==
            "Native BattleScriptExec retained pc=28 opcode=110 owner=5 selected=5: Opcode 110 has not been reconstructed"&&
            !game.random.used()&&b.actor(0).i32(0x30)==before,"Archived bank-0 ATK_PHYSICAL boundary");
        BattleScriptVisualServices castOnly;castOnly.sceneCast=true;
        BattleState c;BattlePersistentState other;arrange(c,other);
        require(startNativeBattleScript(c,bytes,0,5,4,0),"Cast-only scene physical did not start");
        BattleScriptRuntimeWork second;
        require(unsupported([&]{execNativeBattleScript(second,c,bytes,other,5,{}, {}, {},castOnly);})
            .find("Battle script ATTACK sub-operation requires its native owner")!=std::string::npos&&!other.random.used(),
            "The cast service alone keeps ATK_PHYSICAL at its archived stop");
    }
    {   // Bank 1 is not admitted by the bank-0 service; sub-op 1 stays explicit in bank 0.
        BattleState b;BattlePersistentState game;arrange(b,game);
        require(startNativeBattleScript(b,bytes,1,5,4,0),"Bank-1 scene physical did not start");
        BattleScriptRuntimeWork work;
        require(unsupported([&]{execNativeBattleScript(work,b,bytes,game,5,{}, {}, {},visuals);})
            .find("Opcode 110 has not been reconstructed")!=std::string::npos&&!game.random.used(),"Bank-0 physical leaves bank 1 unchanged");
        const auto magic=script({0x6e,1,0,0,0,0,100,0,0,50,0,0,0,0,0xff});
        BattleState c;BattlePersistentState other;arrange(c,other);
        require(startNativeBattleScript(c,magic,0,5,4,0),"Bank-0 sub-op 1 did not start");
        BattleScriptRuntimeWork second;
        require(unsupported([&]{execNativeBattleScript(second,c,magic,other,5,{}, {}, {},visuals);})
            .find("Battle script ATTACK sub-operation requires its native owner")!=std::string::npos,"Bank-0 sub-op 1 stays explicit");
    }
    require(battleScriptNormalMagicLegacyBoundary("BattleScene retained Native BattleScriptExec retained pc=12416 opcode=110 owner=5 selected=5: Battle script ATTACK sub-operation requires its native owner: formation 65 from Map 805"),
        "Archived Formation 65 stop is recognized");
}
void joinPartyScript() {
    // Drake's JOIN_PARTY 9 followed by SELECT party_chara(9) and a one-frame wait.
    const auto bytes=script({0x3d,9,0x0b,1,0,0,9,0x02,1,0xff});
    struct Calls {std::vector<std::string> order;};
    const auto services=[](BattleState& b,Calls& calls){
        BattleScriptVisualServices visuals;
        visuals.join.setPartyMember=[&calls](int slot,int id){calls.order.push_back("party "+std::to_string(slot)+" "+std::to_string(id));};
        visuals.join.setPlayerParam=[&b,&calls](unsigned slot,int id){
            auto a=b.actor(slot);a.put8(0,1);a.put32(0x10,std::uint32_t(id));a.put32(0x14,0);a.put32(0xa0,0);
            calls.order.push_back("param "+std::to_string(slot));};
        visuals.join.waitAnimation=[&calls](unsigned slot){calls.order.push_back("wait "+std::to_string(slot));};
        visuals.join.hideStatus=[&calls](unsigned slot){calls.order.push_back("hide "+std::to_string(slot));};
        visuals.join.enter=[&b,&calls](unsigned slot){calls.order.push_back("enter "+std::to_string(slot)+" "+std::to_string(b.actor(slot).i32(0x63c)));};
        return visuals;
    };
    const auto arrange=[]{
        auto b=image();auto a=b.actor(1);
        for(unsigned i=0;i<0x100;i+=4)a.put32(0x508+i,0x5a5a5a5aU);
        a.put32(0x608,0);a.put8(0x504,1);a.put8(0x506,1);a.put32(0x638,77);a.put32(0x63c,1);
        b.view().put32(0x7dfc,1);b.view().put32(0x6ce8,3);
        return b;
    };
    {
        auto b=arrange();BattlePersistentState game;Calls calls;const auto visuals=services(b,calls);
        std::vector<unsigned> atb;const auto resetATB=[&](unsigned slot){atb.push_back(slot);calls.order.push_back("atb "+std::to_string(slot));};
        require(startNativeBattleScript(b,bytes,0,5,100,0),"JOIN_PARTY frame");
        BattleScriptRuntimeWork work;
        require(execNativeBattleScript(work,b,bytes,game,5,{}, {},resetATB,visuals),"JOIN_PARTY runs to the scripted wait");
        const std::vector<std::string> expected{"party 1 9","param 1","wait 1","hide 1","enter 1 412","atb 1"};
        require(calls.order==expected,"JOIN_PARTY calls its owners in the original order for the first absent slot");
        const auto a=b.actor(1);const auto v=b.view();
        require(v.u32(0x7dfc)==2&&a.i32(0x638)==0&&a.i32(0x608)==-1&&!a.u8(0x504)&&!a.u8(0x506)&&v.u32(0x6ce8)==2,
            "JOIN_PARTY counts the member and applies ResetChrAction");
        for(unsigned i=0;i<0x100;i+=4)require(a.u32(0x508+i)==(i<0x20?0U:0x5a5a5a5aU),"ResetChrAction clears only the current 32-byte record");
        require(work.trace.at(0).pc==28&&work.trace.at(0).next==30&&v.i32(0x81cc+0x10)==1&&!game.random.used(),
            "JOIN_PARTY takes two bytes, draws no RNG, and the next SELECT finds the newcomer");
    }
    {   // A present party actor already has the character: nothing happens.
        auto b=arrange();b.actor(0).put32(0x10,9);const auto before=b;BattlePersistentState game;Calls calls;const auto visuals=services(b,calls);
        require(!joinBattleScriptParty(b,5,9,visuals.join,[](unsigned){})&&calls.order.empty()&&b.words==before.words,
            "JOIN_PARTY ignores a character already in the battle party");
    }
    {   // No absent party slot: nothing happens. Enemy slots are not candidates.
        auto b=arrange();for(unsigned k=0;k<5;++k){b.actor(k).put8(0,1);b.actor(k).put32(0x10,k);}b.actor(7).put8(0,0);
        const auto before=b;BattlePersistentState game;Calls calls;const auto visuals=services(b,calls);
        require(!joinBattleScriptParty(b,5,9,visuals.join,[](unsigned){})&&calls.order.empty()&&b.words==before.words,
            "JOIN_PARTY without a free party slot is a no-op");
        require(!joinBattleScriptParty(b,0,9,visuals.join,[](unsigned){})&&calls.order.empty(),"An empty active party joins nobody");
    }
    {   // A record address outside the actor has no owner here.
        auto b=arrange();b.actor(1).put32(0x608,100);BattlePersistentState game;Calls calls;const auto visuals=services(b,calls);
        require(unsupported([&]{joinBattleScriptParty(b,5,9,visuals.join,[](unsigned){});})==
            "JOIN_PARTY ResetChrAction record lies outside the actor image","Out-of-image ResetChrAction stays explicit");
    }
    {   // Archived boundary without the services; bank 1 is not admitted.
        auto b=arrange();const auto before=b.actor(1).u8(0);BattlePersistentState game;
        require(startNativeBattleScript(b,bytes,0,5,100,0),"Archived JOIN_PARTY frame");
        BattleScriptRuntimeWork work;
        require(unsupported([&]{execNativeBattleScript(work,b,bytes,game,5);})==
            "Native BattleScriptExec retained pc=28 opcode=61 owner=5 selected=5: Opcode 61 has not been reconstructed"&&
            b.actor(1).u8(0)==before&&b.view().u32(0x7dfc)==1,"Archived JOIN_PARTY boundary");
        auto other=arrange();Calls calls;const auto visuals=services(other,calls);
        require(startNativeBattleScript(other,bytes,1,5,100,0),"Bank-1 JOIN_PARTY frame");
        BattleScriptRuntimeWork second;
        require(unsupported([&]{execNativeBattleScript(second,other,bytes,game,5,{}, {},[](unsigned){},visuals);})
            .find("Opcode 61 has not been reconstructed")!=std::string::npos&&calls.order.empty(),"JOIN_PARTY is admitted for bank 0 only");
    }
    require(battleScriptJoinLegacyBoundary("BattleScene retained Native BattleScriptExec retained pc=9766 opcode=61 owner=5 selected=5: Opcode 61 has not been reconstructed: formation 50 from Map 405")&&
        !battleScriptJoinLegacyBoundary("BattleScene retained Native BattleScriptExec retained pc=9747 opcode=110 owner=5 selected=5: Opcode 110 has not been reconstructed: formation 50 from Map 405"),
        "Archived JOIN_PARTY stop is recognized");
}
void sceneAttackModifiers() {
    // Formation 93 (Map 1012, bank 0 script 101, PC 13533): 71 element race status:be16, then
    // ACTION by the owner. The service is the bank-1 owner (setBattleScriptAttackModifiers).
    const auto bytes=script({0x71,0,0,0,3,0xff});
    const auto arrange=[](BattleState& b,BattlePersistentState&){
        auto owner=b.actor(5);owner.put8(0,1);owner.put32(4,5);owner.put32(0x10,95);owner.put32(0x14,1);
        owner.put32(0x2c,9200);owner.put32(0x30,9200);owner.put32(0xac,7);owner.put32(0xb0,9);
        b.view().put32(0x81c0,UINT32_MAX);
    };
    BattleScriptVisualServices visuals;visuals.sceneModifiers=true;
    {
        BattleState b;BattlePersistentState game;arrange(b,game);
        require(startNativeBattleScript(b,bytes,0,5,4,0),"Scene modifiers did not start");
        auto expected=b;setBattleScriptAttackModifiers(expected,5,0,0,3);
        BattleScriptRuntimeWork work;
        require(!execNativeBattleScript(work,b,bytes,game,5,{}, {}, [](unsigned){},visuals)&&work.trace.front().next==33&&work.trace.front().completed,
            "Bank-0 ATTACK_MODS executes and consumes five bytes");
        expected.view().put32(0x81c0,UINT32_MAX);expected.view().put32(0x81e4,255);
        require(b.actor(5).u32(0xac)==0&&b.actor(5).u32(0xb0)==0&&b.view().u32(0x81c8)==3&&b.words==expected.words,
            "Bank-0 ATTACK_MODS writes the owner's element, race and status modifiers");
    }
    {   // Without the service the archived stop text is kept and nothing is written.
        BattleState b;BattlePersistentState game;arrange(b,game);
        require(startNativeBattleScript(b,bytes,0,5,4,0),"Archived scene modifiers did not start");
        BattleScriptRuntimeWork work;
        require(unsupported([&]{execNativeBattleScript(work,b,bytes,game,5);})==
            "Native BattleScriptExec retained pc=28 opcode=113 owner=5 selected=5: Opcode 113 has not been reconstructed"&&
            b.actor(5).u32(0xac)==7&&b.view().u32(0x81c8)==0,"Archived bank-0 ATTACK_MODS boundary");
    }
    require(battleScriptSceneModifierLegacyBoundary("BattleScene retained Native BattleScriptExec retained pc=13533 opcode=113 owner=5 selected=5: Opcode 113 has not been reconstructed: formation 93 from Map 1012")&&
        !battleScriptSceneModifierLegacyBoundary("BattleScene retained Native BattleScriptExec retained pc=13533 opcode=110 owner=5 selected=5: Opcode 110 has not been reconstructed: formation 93 from Map 1012"),
        "Scene modifier legacy boundary predicate");
}
void asmodaiRetailScript(const char* root) {
   if(!root)return;
   BattleScriptBuffer retail;retail.references=1;
   retail.bytes=Bytes::load(std::filesystem::path(root)/"bsc.dat");
   const auto f=formation(Bytes::load(std::filesystem::path(root)/"form.bin"),0,113);
   require(f.found&&f.script==0&&f.enemyIds.size()==3,"Actual formation113 hook or enemy count differs");
   const auto entry=mainEntry(retail.bytes,0,132);
   require(entry.record==17148,"Actual Asmodai script132 record differs");
   require(retail.bytes.data.at(17445)==0x18&&retail.bytes.data.at(17446)==0&&
       retail.bytes.data.at(17447)==1&&retail.bytes.data.at(17448)==0&&
       retail.bytes.data.at(17449)==255&&retail.bytes.data.at(17450)==10&&
       retail.bytes.data.at(17451)==0&&retail.bytes.data.at(17452)==0x1a&&
       retail.bytes.data.at(17453)==0,
       "Actual Asmodai PC17445 packet differs");
   State state;state.selectedSlot=5;std::array<unsigned,6> fadeArgs{};
   state.screenFade=[&](unsigned layer,unsigned color,unsigned from,unsigned to,unsigned frames,bool continuous){
       fadeArgs={layer,color,from,to,frames,unsigned(continuous)};
   };
   state.clearScreenFade=[&](unsigned layer){require(layer==0,"Actual FADE_CLEAR layer differs");};
   ScriptMachine fadeMachine(retail.bytes,17445,entry.section,entry.sectionEnd);
   const auto first=fadeMachine.step(state);
   require(first.next==17452&&first.outcome==Outcome::running&&
       fadeArgs==std::array<unsigned,6>{0,1,0,255,10,0},
       "Actual FADE_SCREEN packet did not execute native operands");
   ScriptMachine wait(retail.bytes,17452,entry.section,entry.sectionEnd);
   const auto second=wait.step(state);
   require(second.next==17454&&second.outcome==Outcome::yielded&&(state.pending&0x10U),
       "Actual FADE_WAIT 0 packet did not set the native wait owner");
}
void retailFormationInit(const char* root){
    if(!root)return;
    BattleScriptBuffer retail;retail.references=1;retail.bytes=Bytes::load(std::filesystem::path(root)/"bsc.dat");
    for(int script:{1001,1002}){
        BattleState b;BattlePersistentState game;BattleInitWork init;BattleScriptRuntimeWork work;
        b.view().put32(0x81c0,UINT32_MAX);b.view().put32(0x8130,UINT32_MAX);b.view().put32(0x8bc0,script);
        for(unsigned k=0;k<13;++k)b.actor(k).put32(4,k);
        for(unsigned k:{0U,1U,5U,12U}){auto a=b.actor(k);a.put8(0,1);a.put32(0x14,k<5?0:1);a.put32(0x10,k<5?k:48);if(k<5){a.put64(8,k+1);game.members[k];}}
        unsigned models=0,waits=0;std::vector<unsigned> owners;
        BattleScriptVisualServices visuals;visuals.actorFields=true;visuals.statusBits=true;
        visuals.playerModel=[&](int slot,unsigned image,unsigned palette,unsigned animation){
            setBattleScriptPlayerModel(b,game,slot,image,palette,animation,[&](unsigned){++models;},[&](unsigned){++waits;});};
        const auto start=[&](unsigned slot,int id){owners.push_back(slot);return startNativeBattleScript(b,retail,0,slot,0,id);};
        const auto execute=[&]{execNativeBattleScript(work,b,retail,game,5,{},{},{},visuals);};
        require(runBattleFormationInit(init,b,retail.bytes,start,execute)&&owners==std::vector<unsigned>{0,1,5,12}&&
            init.formationInitChecked&&b.view().i32(0x81c0)==-1&&work.completedFrames==4&&!game.random.used(),
            "Retail appearance/Toad formation hooks execute all present actors and retire their mode-0 frames");
        const unsigned modelCount=script==1001?4:8;
        require(models==modelCount&&waits==modelCount,"Each retail hook refreshes the selected party models in original order");
        const unsigned status=script==1001?0:0x20;
        require((b.actor(0).u32(0xb4)&0x20)==status&&(b.actor(1).u32(0xb4)&0x20)==status&&
            !b.actor(5).u32(0xb4)&&!b.actor(12).u32(0xb4),"Formation status applies to the original party-character selections");
    }
    for(unsigned partyCount:{1U,2U}){
        BattleState b;BattlePersistentState game;BattleInitWork init;BattleScriptRuntimeWork work;
        b.view().put32(0x81c0,UINT32_MAX);b.view().put32(0x8130,UINT32_MAX);b.view().put32(0x8bc0,1004);
        for(unsigned k=0;k<13;++k){auto a=b.actor(k);a.put32(4,k);a.put32(0x10,k);a.put32(0x14,k<5?0:1);a.put32(0x30,100);a.put32(0x2c,100);}
        for(unsigned k=0;k<partyCount;++k)b.actor(k).put8(0,1);
        b.actor(0).put32(0x10,3); // This hook explicitly selects Sarah before counting targets.
        for(unsigned k:{5U,12U})b.actor(k).put8(0,1);
        BattleScriptVisualServices visuals;visuals.actorFields=true;visuals.actorVariables=true;visuals.genericTargets=true;
        runBattleFormationInit(init,b,retail.bytes,
            [&](unsigned slot,int id){return startNativeBattleScript(b,retail,0,slot,0,id);},
            [&]{execNativeBattleScript(work,b,retail,game,5,{},{},{},visuals);});
        require(init.formationInitChecked&&work.completedFrames==partyCount+2&&!game.random.used(),"Formation 1004 retires each hook without RNG");
        for(unsigned k:{0U,5U,12U})require(bool(b.actor(k).u8(0x62f))==(partyCount==1),"Formation 1004 no-death branch uses the actual party count");
    }
}
// Chaos Elgo's LOAD_BG / BG_EFFECT (BattleScriptExec cases 0x34 / 0x36).
void battleBackgroundOps() {
    BattlePersistentState persistent;
    const auto bytes=script({0x34,19,2, 0x36,0,0,3,0x00,0xe8,0, 0x36,1,0,0,0,0,0, 0xff});
    auto b=image();b.view().put32(0x154,7);b.view().put32(0x158,50);b.view().put32(0x15c,3);
    require(startNativeBattleScript(b,bytes,0,5,0,0),"Background script did not start");
    BattleScriptRuntimeWork work;BattleScriptVisualServices services;
    std::vector<std::array<int,4>> calls;
    services.loadBackground=[&](unsigned image,unsigned variant){calls.push_back({0,int(image),int(variant),0});};
    services.backgroundEffect=[&](unsigned slot,unsigned bank,int entry,unsigned variant){calls.push_back({int(slot+1),int(bank),entry,int(variant)});};
    services.stopBackgroundEffect=[&](unsigned slot){calls.push_back({-1,int(slot),0,0});};
    execNativeBattleScript(work,b,bytes,persistent,5,{},{},{},services);
    require(calls==std::vector<std::array<int,4>>{{0,19,2,0},{1,4,232,0},{-1,0,0,0}}&&work.instructions==4&&
        b.view().u32(0x154)==0&&b.view().u32(0x158)==0&&b.view().u32(0x15c)==0&&!persistent.random.used(),
        "LOAD_BG reloads texture 12 and clears the battlefield element; BG_EFFECT plays bank kind+1 or stops its slot");
    const auto bad=script({0x36,0,0,6,0,1,0,0xff});
    auto c=image();require(startNativeBattleScript(c,bad,0,5,0,0),"Bad-kind script did not start");
    BattleScriptRuntimeWork badWork;bool threw=false;
    try{execNativeBattleScript(badWork,c,bad,persistent,5,{},{},{},services);}catch(const Unsupported&){threw=true;}
    require(threw,"BG_EFFECT kinds past the six-entry table are refused");
    BattleScriptVisualServices none;auto d=image();require(startNativeBattleScript(d,bytes,0,5,0,0),"Unbound script did not start");
    BattleScriptRuntimeWork noneWork;threw=false;
    try{execNativeBattleScript(noneWork,d,bytes,persistent,5,{},{},{},none);}catch(const Unsupported&){threw=true;}
    require(threw,"Without a background owner LOAD_BG keeps its boundary");
}
int main(int argc,char** argv) {
    try {
        entryFrames();noDeathOwnerAndRetainedFrame(argc>1?argv[1]:nullptr);sharedBanksAndSuspension();
        asmodaiRetailScript(argc>1?argv[1]:nullptr);
        unsupportedEndAndInstructionRetention();nativeGuardsAndUnboundedRun();actorScalarBank();otherValueBank();itemValueBank();learnedCondition();
        battleEndingFlags();battleClearCommand();battleMusicReservations();battleBackgroundOps();topMessagesAndSecondarySound();truncatedPresentationInstructions();formulaAttackOwner();scriptedEscapeHandoff();effectActorRoles();
        globalByteFlags();byteFlagBranchesAndRefresh();byteFlagBoundaryRetention();retailVictoryByteSequence(argc>1?argv[1]:nullptr);
        stealActorParameters();stealAttackAwards();nestedPartyAttack();standalonePartyAction();scriptedFadeClear();asmodaiFadeOrdinaryScript();statusConditions();scriptImpactOverride();
        if(argc>2)hitConditions(argv[2]);
        actorIdentityReads();
        retailPhysicalBodySlam(argc>1?argv[1]:nullptr);
        retailBlaster(argc>1?argv[1]:nullptr);
        retailSirenSong(argc>1?argv[1]:nullptr);
        retailVoltageCross(argc>1?argv[1]:nullptr);
        retailBodySlam(argc>1?argv[1]:nullptr);retailStatusActionScripts(argc>1?argv[1]:nullptr);retailUpheaval(argc>1?argv[1]:nullptr);retailDoubleshot(argc>1?argv[1]:nullptr);retailDecisiveShot(argc>1?argv[1]:nullptr);retailMissing(argc>1?argv[1]:nullptr);retailToadsong(argc>1?argv[1]:nullptr);retailEyeGouge(argc>1?argv[1]:nullptr);retailCausticSpittle(argc>1?argv[1]:nullptr);
        enemyScriptShake();
        enemyScriptModel();playerScriptModel();
        actorScriptPosition();
        sceneScriptCast();
        joinPartyScript();
        scenePhysicalAttack();
        sceneAttackModifiers();
        retailFormationInit(argc>1?argv[1]:nullptr);
        std::cout<<"Battle-script contracts passed with zero failures\n";
        return 0;
    }catch(const std::exception& e) {std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
