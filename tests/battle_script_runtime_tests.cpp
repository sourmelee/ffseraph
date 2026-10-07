#include "battle_script_runtime.h"
#include <algorithm>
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
    bytes=script({0xfe});b=image();require(startNativeBattleScript(b,bytes,0,5,0,0),"Mode0 END_TURN did not start");
    auto expected=b;expected.actor(5).put32(0x19c,0);expected.view().put32(0x81c0,UINT32_MAX);expected.view().put32(0x81e4,0xfe);work={};
    require(!execNativeBattleScript(work,b,bytes,persistent,5) && b.words==expected.words,"Mode0 END_TURN must clear owner turn count before real pop");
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
}
int main(int argc,char** argv) {
    try {
        entryFrames();noDeathOwnerAndRetainedFrame(argc>1?argv[1]:nullptr);sharedBanksAndSuspension();
        unsupportedEndAndInstructionRetention();nativeGuardsAndUnboundedRun();
        std::cout<<"5 grouped source/frame/actor/banks/end/retention contracts, 0 failures; no new ARM vectors\n";
        return 0;
    }catch(const std::exception& e) {std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
