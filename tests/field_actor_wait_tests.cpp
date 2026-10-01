#include "field_actor_commands.h"
#include <fstream>
#include <iostream>
#include <sstream>
using namespace seraph;
namespace {
using A=FieldActor;
void require(bool ok,const char* why) {if(!ok) throw std::runtime_error(why);}
FieldEvent event(int id,int boot,std::initializer_list<std::vector<std::uint8_t>> commands) {
    FieldEvent e{};e.header[0]=std::uint8_t(id>>8);e.header[1]=std::uint8_t(id);e.header[7]=1;e.header[8]=std::uint8_t(boot);
    for(const auto& c:commands) e.commands.push_back({e.commands.size()*10,c});return e;
}
struct World {
    FieldResources resources{[](const auto&,int,int)->FieldImage {throw std::runtime_error("unexpected image work");}};
    FieldActors actors;
    explicit World(const Bytes& c):actors(c,resources,{}) {}
};
void speed(const std::string& line,Bytes c) {
    std::istringstream row(line);char kind;int lo,hi,target,input,old,expectedDuration;A before,expected;
    row>>kind>>lo>>hi>>target>>input>>old;for(auto& v:before.words) row>>v;for(auto& v:expected.words) row>>v;row>>expectedDuration;
    require(bool(row),"speed record truncated");std::string extra;require(!(row>>extra),"speed record suffix");
    c.data[0x32]=std::uint8_t(lo);c.data[0x34]=std::uint8_t(hi);World w(c);w.actors.at(7)=before;
    const auto other=w.actors.slots();std::optional<int> duration=old;FieldBanks banks(0);
    FieldMachine vm({event(10,0,{{0x1f,std::uint8_t(target),std::uint8_t(input)},{0xff}})},10);
    require(vm.step(banks)==FieldOutcome::service,"speed request missing");bool refused=false;
    try {vm.completeService();} catch(const Unsupported&) {refused=true;}
    require(refused && vm.location().block==0,"speed acknowledged without owner");
    vm.applySpeedService(w.actors,c,duration);
    require(w.actors.at(7).words==expected.words && duration==expectedDuration,"speed ARM mismatch");
    for(unsigned i=0;i<64;++i) if(i!=7) require(w.actors.at(i).words==other[i].words,"speed changed unrelated actor");
    require(vm.location().block==1 && !vm.waiting(),"speed script protocol");
}
void motor(const std::string& line,const Bytes& types) {
    std::istringstream row(line);char kind;int enabled,active,seq;float phase,rate;A a,expected;
    row>>kind>>enabled;for(auto& v:a.words) row>>v;row>>active;for(auto& v:expected.words) row>>v;row>>seq>>phase>>rate;
    require(bool(row),"elevation record truncated");std::string extra;require(!(row>>extra),"elevation record suffix");
    FieldTileMap map;map.start.width=map.start.height=8;map.layers.resize(1);map.layers[0].enabled=true;map.layers[0].tiles.assign(64,0);
    std::array<std::vector<FieldChip>,2> chips;chips[0]={{15,0}};FieldActorAnimationState clock{2,7.25f,1.5f,enabled!=0};
    const bool running=fieldActorMotor(a,clock,map,chips,types);
    require(a.words==expected.words && running==(active!=0) && clock.sequence==seq && clock.phase==phase && clock.rate==rate,"stationary elevation ARM mismatch");
}
void waitOwnership(const Bytes& c) {
    World w(c);auto& a=w.actors.at(7);a[A::id]=8;a[A::flags]=0x800;a[A::state]=4;a[A::eventOwner]=10;
    FieldBanks banks(0);FieldMachine vm({event(10,0,{{0x69},{0xff}})},10);
    require(vm.step(banks)==FieldOutcome::service,"wait request missing");bool refused=false;
    try {vm.completeService();} catch(const Unsupported&) {refused=true;}
    require(refused,"generic wait acknowledgement");vm.applyActorWaitService(w.actors);
    require(vm.actorWaitOwner()==10 && vm.location().block==1,"actor wait stores executing owner");
    std::vector<FieldTrigger> queue{{0x14,7},{0x15,8}};
    require(vm.tickWait(nullptr,&queue,nullptr,nullptr,&w.actors) && queue.size()==2,"wrong trigger released owner wait");
    a[A::state]=2;queue.assign(32,{99,0});
    require(vm.tickWait(nullptr,&queue,nullptr,nullptr,&w.actors) && queue.size()==32,"full queue must drop polled completion");
    queue.clear();require(!vm.tickWait(nullptr,&queue,nullptr,nullptr,&w.actors) && queue.size()==1 && queue[0].type==0x15 && queue[0].parameter==10,"poll produces same-pass completion");
    a[A::state]=4;FieldMachine second({event(10,0,{{0x69},{0xff}})},10);second.step(banks);second.applyActorWaitService(w.actors);
    require(!second.tickWait(nullptr,&queue,nullptr,nullptr,&w.actors) && queue.size()==1,"matching trigger must not be consumed, even if actor is active");
    a[A::flags]=0;FieldMachine inactive({event(10,0,{{0x69},{0xff}})},10);inactive.step(banks);inactive.applyActorWaitService(w.actors);
    require(!inactive.waiting(),"inactive actor must not suspend");
}
void scheduler(const Bytes& c) {
    // A single-pass hit is lost behind the synchronous wait; parallel still runs.
    auto first=event(10,4,{{0x32,0,1},{0x57}});
    auto hit=event(11,1,{{0x04,0,0,0,0,2,0,1},{0x57}});
    auto parallel=event(12,5,{{0x04,0,0,0,0,3,0,1},{0x57}});
    FieldBanks banks(0);FieldSceneServices scene(c);scene.eventMode=FieldEventMode{0x20000,0x20000};
    FieldEventLoop loop({first,hit,parallel});loop.tick(banks,{{0x1e,11}},scene);
    require(loop.rootCount()==1 && !loop.eventActive(11) && banks.flag(0,3) && !banks.flag(0,2),"sync drop/parallel ordering");
    require(scene.eventMode->next==0x20100 && scene.eventMode->nextParameter==0,"synchronous wait mode root index");
    loop.tick(banks,{},scene);require(!banks.flag(0,2),"one-shot select must not restart without trigger");
    // Actor wait in a called event suspends the caller, but owner is the callee ID.
    World w(c);auto& a=w.actors.at(1);a[A::id]=8;a[A::flags]=0x800;a[A::state]=4;a[A::eventOwner]=11;
    auto root=event(10,4,{{0x66,0,0,0,11,0,0},{0x04,0,0,0,0,4,0,1},{0x57}});
    auto callee=event(11,0,{{0x69},{0x57}});FieldEventLoop called({root,callee},&w.actors);
    FieldSceneServices other(c);other.eventMode=FieldEventMode{0x20000,0x20000};
    called.tick(banks,{},other);require(called.rootWaiting(0) && called.eventActive(11) && !banks.flag(0,4),"callee wait must suspend root");
    a[A::state]=2;called.tick(banks,{},other);require(banks.flag(0,4) && !called.rootWaiting(0),"callee completion resumes caller same pass");
}
}
int main(int argc,char** argv) {
    int pass=0,fail=0;
    try {
        require(argc==2,"Expected speed fixture");std::ifstream in(argv[1]);std::string line;std::getline(in,line);require(line=="SERAPH_ACTOR_SPEED_ARM_V1","fixture version");
        const auto bytes=[&]{std::getline(in,line);std::istringstream row(line);Bytes b;int v;while(row>>v) b.data.push_back(std::uint8_t(v));return b;};
        const auto c=bytes(),motorConstants=bytes(),types=bytes();(void)motorConstants;int rows=0;
        while(std::getline(in,line)) if(!line.empty()) {try {if(line[0]=='S') speed(line,c);else motor(line,types);++pass;} catch(const std::exception& e) {++fail;std::cout<<"FAIL ARM "<<rows<<": "<<e.what()<<'\n';}++rows;}
        require(rows==192,"ARM fixture inventory");waitOwnership(c);++pass;scheduler(c);++pass;
    } catch(const std::exception& e) {++fail;std::cout<<"FAIL "<<e.what()<<'\n';}
    std::cout<<pass<<" actor-wait/speed cases, "<<fail<<" failures\n";return fail?1:0;
}
