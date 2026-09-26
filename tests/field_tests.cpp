#include "field_runtime.h"
#include <algorithm>
#include <iostream>
#include <limits>

using namespace seraph;
namespace {
int checks=0,failures=0;
void check(bool ok,const char* name) { ++checks;if(!ok) ++failures;std::cout<<(ok?"PASS ":"FAIL ")<<name<<'\n'; }
template<class F> void rejects(F fn,const char* name) { bool ok=false;try { fn(); } catch(const std::runtime_error&) { ok=true; }check(ok,name); }
FieldEvent event(int id,std::initializer_list<std::vector<std::uint8_t>> commands) {
    FieldEvent e{};e.header[0]=std::uint8_t(unsigned(id)>>8);e.header[1]=std::uint8_t(id);
    e.header[7]=1;
    for(const auto& c:commands) e.commands.push_back({100+e.commands.size()*30,c});return e;
}
Bytes map(const std::filesystem::path& root,const std::vector<MapPackEntry>& index,int id) {
    auto i=std::find_if(index.begin(),index.end(),[&](const MapPackEntry& e){return e.mapId==id;});
    if(i==index.end()) throw std::runtime_error("Retail map missing");
    return mapPackChunk(Bytes::load(root/("mpk0_"+std::to_string(i->pack)+".dat")),*i);
}
}
int main(int argc,char** argv) {
    try {
        FieldBanks s(3);
        check(s.page()==3 && !s.flag(5,31) && s.variable(2,511)==0,"new-game clearing includes six pages and global flags");
        s.setVariable(1,79,-7);check(s.variable(2,351)==-7,"page-three variable aliases work word 351");
        s.setVariable(2,32,91);s.setVariable(5,2,0);check(s.variable(1,0)==91,"work-bank alias survives page switch");
        s.setFlag(1,511,true);s.setVariable(5,2,255);
        check(s.page()==3 && !s.flag(1,511),"special page 255 restores scenario base page");
        s.setVariable(5,2,0);check(s.flag(1,511),"paged flags remain isolated");
        s.setFlag(0,127,true);s.setVariable(5,2,5);check(s.flag(0,127),"global flags survive page switch");
        rejects([&]{s.flag(2,96);},"reject flag word beyond original bank");
        rejects([&]{s.variable(1,80);},"reject unverified page-bank overflow");
        rejects([&]{s.variable(2,-1);},"reject negative reference into unrelated memory");
        rejects([&]{s.variable(5,4);},"unknown main mode is not fabricated as field");
        s.mainMode=5;check(s.variable(5,4)==1,"main mode five is normalized to one");
        s.setVariable(5,6,-123);check(s.variable(5,6)==1,"special boolean write normalizes nonzero");
        s.setVariable(5,2,-1);check(s.page()==-1,"signed invalid page assignment retained for diagnosis");
        rejects([&]{s.variable(1,0);},"invalid page cannot silently select page zero");
        s.setVariable(5,2,300);check(s.page()==3,"all page values at least 255 restore base");
        for(int op=0;op<=9;++op) {
            const std::array<bool,10> expected{false,true,false,true,false,true,true,true,true,false};
            check(fieldCompare(-2,op,3)==expected[op],"signed ScriptIf comparison contract");
        }
        check(fieldCompare(0,7,1) && !fieldCompare(0,7,0),"field OR condition is truthiness, not arithmetic");
        check(fieldCalculate(2147483647,1,1)==std::numeric_limits<std::int32_t>::min() && fieldCalculate(std::numeric_limits<std::int32_t>::min(),4,-1)==std::numeric_limits<std::int32_t>::min(),"field arithmetic wraps addition and signed division overflow");
        check(fieldCalculate(-7,4,3)==-2 && fieldCalculate(-7,5,3)==-1 && fieldCalculate(99,9,7)==0,"field division truncates, unknown operation writes zero unlike BSC");
        rejects([&]{fieldReference(s,5,0,0,0);},"unimplemented party reference stops instead of returning zero");
        check(fieldReference(s,9,999,999,-7)==-7 && fieldReference(s,2,0,0,-7)==1,"literal and boolean references preserve source rules");
        auto e=event(12,{{0x57}});e.header[8]=7;e.header[2]=1;e.header[3]=2;e.header[4]=2;e.header[5]=1;e.header[46]=3;
        auto t=fieldRangeTriggers({e},s,3,1,2,true,true);
        check(t.size()==3 && t[0].type==0x1c && t[1].type==0x1b && t[2].type==0x1d,"range triggers retain original insertion order");
        check(fieldRangeTriggers({e},s,3,3,2,false,false).empty() && fieldRangeTriggers({e},s,2,1,2,false,false).empty(),"range excludes right edge and wrong layer");
        check(fieldEventStarts({e},0,s,t,false) && !fieldEventStarts({e},0,s,t,true),"boot7 consumes matching trigger but active root cannot restart");
        check(!fieldEventStarts({e},0,s,{},false),"boot7 does not start without trigger");
        e.header[8]=0;check(!fieldEventStarts({e},0,s,t,false),"boot0 is call-only");
        e.header[8]=4;e.header[9]=1;e.header[10]=0;e.header[12]=7;e.header[13]=1;
        check(!fieldEventStarts({e},0,s,{},false),"auto event respects appearance flag");s.setFlag(0,7,true);
        check(fieldEventStarts({e},0,s,{},false),"appearance flag enables auto event");
        auto duplicate=e;duplicate.header[9]=0;s.setFlag(0,7,false);
        check(!fieldEventStarts({e,duplicate},1,s,{},false),"duplicate event IDs use first local/common appearance record");
        e.header[9]=0;e.header[31]=1;rejects([&]{fieldEventAppears(e,s);},"unknown member appearance predicate cannot be skipped");
        auto caller=event(1,{{0x66,1,0,1,4,0,0},{0x6b,2,1,0,0,0,0,0,9},{0x57}});
        auto callee=event(260,{{0x32,0,2},{0x6b,2,1,0,0,0,0,0,5},{0x57}});
        FieldMachine vm({caller,callee},1);
        check(vm.step(s)==FieldOutcome::running && vm.depth()==2 && vm.location().event==260,"common event call pushes real continuation");
        check(vm.step(s)==FieldOutcome::waiting && vm.location().block==1,"timer saves next command before yielding");
        check(vm.step(s)==FieldOutcome::waiting && vm.tickWait(),"wait cannot be bypassed by stepping");
        check(!vm.tickWait(),"field timer two releases on second poll");
        vm.step(s);check(s.variable(2,0)==5,"callee writes shared work bank");vm.step(s);
        check(vm.depth()==1 && vm.location().event==1 && vm.location().block==1,"END returns to caller, not end of root");
        vm.step(s);check(s.variable(2,0)==9,"caller resumes after call");
        check(vm.step(s)==FieldOutcome::finished && vm.finished(),"root finishes after its own END");
        for(auto raw:{std::uint16_t(0),std::uint16_t(0xffff)}) {
            FieldMachine zero({event(0,{{0x32,std::uint8_t(raw>>8),std::uint8_t(raw)},{0x57}})},0);
            check(zero.step(s)==FieldOutcome::waiting && !zero.tickWait(),"nonpositive original wait still yields once");
        }
        FieldMachine implicit({event(0,{{0x66,0,0,0,1,0,0},{0x57}}),event(1,{})},0);
        implicit.step(s);check(implicit.step(s)==FieldOutcome::running && implicit.depth()==1,"empty callee implicitly returns");
        FieldMachine missing({event(0,{{0x66,0,0,0,2,0,0}})},0);
        rejects([&]{missing.step(s);},"missing call does not fall back to event zero");check(missing.location().block==0,"failed call retains diagnostic continuation");
        FieldMachine bad({event(0,{{0x6b,2,2,0,0,0,0,0,1,0xff,0xff,0,0,0,2}})},0);
        s.setVariable(2,0,99);rejects([&]{bad.step(s);},"bulk write rejects invalid second index");check(s.variable(2,0)==99,"failed bulk write leaves banks intact");
        FieldMachine svc({event(0,{{0x35,0,0,1},{0x57}})},0);
        check(svc.step(s)==FieldOutcome::service && svc.service()->arguments[0]==1,"original BGM command issues explicit service request");
        check(svc.step(s)==FieldOutcome::service && svc.location().block==0,"unserved audio retains same command");
        svc.completeService();check(svc.step(s)==FieldOutcome::finished,"acknowledged service resumes continuation");
        FieldMachine unknown({event(0,{{0x01,0,0}})},0);rejects([&]{unknown.step(s);},"unsupported narration cannot be treated as no-op");
        Bytes constants;constants.data.resize(144);constants.data[11]=125;
        FieldSceneServices scene(constants);
        scene.apply({{0,0,0},0x35,{1}});
        check(scene.currentMapBgm==1 && scene.soundReservation->id==1 && !scene.soundReservation->restart,"BGM reservation preserves unknown playback state");
        scene.playingBgm=1;scene.apply({{0,0,0},0x35,{1}});
        check(scene.soundReservation->restart==false,"same playing track does not request restart");
        scene.apply({{0,0,0},0x35,{100}});check(scene.currentMapBgm==1,"field BGM IDs at least100 do not reserve or replace map BGM");
        auto sync=event(0,{{0x32,0,2},{0x57}});sync.header[8]=4;
        auto gated=event(1,{{0x6b,2,1,0,1,0,0,0,8},{0x57}});gated.header[8]=4;
        auto parallel=event(2,{{0x04,0,0,0,0,9,0,1},{0x57}});parallel.header[8]=5;
        FieldBanks loopBanks(0);FieldEventLoop loop({sync,gated,parallel});
        check(loop.tick(loopBanks,{},scene).outcome==FieldOutcome::waiting && loopBanks.variable(2,1)==0 && loopBanks.flag(0,9),"synchronous wait gates later root but permits parallel flag mutation");
        loop.tick(loopBanks,{},scene);check(loopBanks.variable(2,1)==0,"field wait is not consumed in its creation pass");
        loop.tick(loopBanks,{},scene);check(loopBanks.variable(2,1)==8,"later synchronous root runs when earlier timer ends");
        FieldMachine calc({event(0,{{0x03,0x0a,0,0,2,0,1,0,1,0,0,0,0,0,0,0,4},{0x57}})},0);
        calc.step(loopBanks);check(loopBanks.variable(2,1)==12,"native field SetReferenceVariable writes literal arithmetic");
        if(argc==2) {
            const std::filesystem::path root=argv[1];const auto index=mapPackIndex(Bytes::load(root/"mpkh0.dat"));
            const auto scenario=scenarioStarts(Bytes::load(root/"boot_data.dat")).at(0);
            auto banks=scenarioFieldBanks(scenario,0);const auto bytes=map(root,index,0);const auto start=fieldMapStart(bytes);
            const auto fieldConstants=Bytes::load(root/"field_constant.dat");
            auto local=fieldEvents(bytes),all=local;auto common=fieldEvents(map(root,index,fieldConstants.sbe16(0x8d)));all.insert(all.end(),common.begin(),common.end());
            check(banks.page()==0 && banks.variable(5,0)==0,"retail scenario0 selects original flag/variable page zero");
            const auto triggers=fieldRangeTriggers(local,banks,int(start.layer),start.x,start.y,false,false);
            check(triggers.size()==1 && triggers[0].type==0x1c && triggers[0].parameter==1,"retail map0 default spawn generates event1 range trigger");
            check(fieldEventStarts(all,0,banks,triggers,false) && fieldEventStarts(all,1,banks,triggers,false) && !fieldEventStarts(all,2,banks,triggers,false),"retail opening selects auto event0 and range event1, not alternate event2");
            FieldMachine opening(all,0);opening.step(banks);
            check(opening.location().block==2 && opening.location().sourceOffset==227,"retail fresh ScriptIf jumps to block2 music request");
            check(opening.step(banks)==FieldOutcome::service && opening.service()->opcode==0x35 && opening.service()->arguments[0]==1,"retail execution stops at unserved ReserveBGM(1) without forged state");
            banks.setFlag(1,109,true);FieldMachine alternate(all,0);alternate.step(banks);
            check(alternate.location().block==1,"retail existing flag109 follows different conditional branch");alternate.step(banks);
            check(alternate.location().block==3 && alternate.step(banks)==FieldOutcome::service && alternate.service()->arguments==std::vector<std::int32_t>{125,0},"retail flagged branch skips music and requests hide control actor125");
            FieldMachine intro(all,1);
            check(intro.step(banks)==FieldOutcome::service && intro.service()->opcode==0x27 && intro.service()->arguments[7]==7,"retail palette request preserves original mask7 without bool normalization");
            rejects([&]{intro.completeService();},"palette cannot be acknowledged without wait/controller semantics");
            banks=scenarioFieldBanks(scenario,0);FieldSceneServices openingScene(fieldConstants);FieldEventLoop openingLoop(all);
            auto dispatch=openingLoop.tick(banks,triggers,openingScene);
            check(dispatch.outcome==FieldOutcome::service && dispatch.service->location.event==1 && dispatch.service->location.block==0 && dispatch.service->location.sourceOffset==303,"retail file-order dispatcher finishes event0 and reaches event1 palette service");
            check(openingScene.currentMapBgm==1 && !openingScene.controlVisible && openingLoop.trace().size()==5,"retail execution reserves music1 and hides actual constant-defined control actor125");
        }
    } catch(const std::exception& e) {++failures;std::cout<<"ERROR "<<e.what()<<'\n';}
    std::cout<<checks<<" field checks, "<<failures<<" failures\n";return failures ? 1 : 0;
}
