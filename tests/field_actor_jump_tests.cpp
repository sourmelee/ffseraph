#include "field_actor_commands.h"
#include <fstream>
#include <iostream>
#include <sstream>
using namespace seraph;
namespace {
using A=FieldActor;
void require(bool ok,const char* why) {if(!ok) throw std::runtime_error(why);}
struct World {
    FieldResources resources{[](const auto&,int,int)->FieldImage {throw std::runtime_error("unexpected jump image work");}};
    FieldActors actors;
    FieldTileMap map;
    std::array<std::vector<FieldChip>,2> chips;
    std::array<FieldActorAnimationState,64> clocks;
    FieldActorCommands commands;
    World(const Bytes& c,const Bytes& types):actors(c,resources,{}),commands{actors,c,types,map,chips,
        [this](std::size_t i)->FieldActorAnimationState&{return clocks.at(i);},
        [](FieldCell)->std::optional<FieldContactEvent>{return {};},[](int){return 0;}} {
        map.start.width=map.start.height=8;map.layers.resize(3);
        for(auto& l:map.layers) {l.enabled=true;l.tiles.assign(64,0);}chips[0]={{15,0}};
    }
};
void replay(const std::string& line,const Bytes& constants,const Bytes& types) {
    std::istringstream row(line);char mode;int command,ticks,height;row>>mode>>command>>ticks>>height;
    A a,expected;std::array<std::int32_t,32> queue{};
    for(auto& n:a.words) row>>n;for(auto& n:queue) row>>n;for(auto& n:expected.words) row>>n;
    int seq,count,triggerType,triggerParam;float phase,rate;
    row>>seq>>phase>>rate>>count>>triggerType>>triggerParam;require(bool(row),"truncated jump fixture");
    std::string extra;require(!(row>>extra),"extra jump fixture fields");
    auto c=constants;c.data[0x5a]=std::uint8_t(height);World w(c,types);const auto slot=std::size_t(a[A::slot]);
    w.actors.at(slot)=a;w.actors.commands(slot)=queue;w.clocks[slot]={2,7.25f,1.5f,true};
    const auto other=w.actors.slots();std::vector<FieldTrigger> triggers;
    if(mode=='D') {
        if(command==0x30 || command==0x32) fieldActorJumpCommand(w.actors.at(slot),w.clocks[slot],command,
            fieldJumpDestination(a,queue,a[A::commandIndex],w.map,w.chips),c,types);
        else fieldActorStateCommand(w.actors.at(slot),w.clocks[slot],command,c,types);
        for(int i=0;i<ticks;++i) fieldActorMotor(w.actors.at(slot),w.clocks[slot],w.map,w.chips,types);
    } else {
        require(mode=='Q',"unknown jump fixture mode");
        require(w.commands.start(6,5,4,3,{0x30,0x31,0x30,0x31}),"missing jump actor");
        for(int i=0;i<ticks;++i) if(const auto t=w.commands.tick(slot)) triggers.push_back(*t);
    }
    if(w.actors.at(slot).words!=expected.words) {
        for(unsigned i=0;i<50;++i) if(w.actors.at(slot).words[i]!=expected.words[i])
            std::cout<<" word"<<i<<" got="<<w.actors.at(slot).words[i]<<" expected="<<expected.words[i]<<'\n';
        throw std::runtime_error("jump actor differs from ARM");
    }
    require(w.clocks[slot].sequence==seq && w.clocks[slot].phase==phase && w.clocks[slot].rate==rate,"jump controller differs from ARM");
    require(w.actors.commands(slot)==queue,"jump changed original command storage");
    require(triggers.size()==std::size_t(count),"jump completion trigger count differs from ARM");
    if(count) require(triggers.back().type==triggerType && triggers.back().parameter==triggerParam,"jump completion trigger differs from ARM");
    for(unsigned i=0;i<64;++i) if(i!=slot) require(w.actors.at(i).words==other[i].words,"jump changed unrelated actor");
}
void boundaries(const Bytes& c,const Bytes& types) {
    World w(c,types);auto& a=w.actors.at(7);a=initialFieldActor(c,7);a[A::id]=8;a[A::flags]=0x4c03;
    a[A::x]=a[A::y]=4;a[A::pixelX]=a[A::pixelY]=144;a[A::state]=2;a[A::animeType]=0;
    a[A::speed]=a[A::baseSpeed]=a[A::normalSpeed]=2;a[A::baseFrequency]=4;
    for(const auto& values:std::vector<std::vector<std::int32_t>>{{0x30,4,0x31},{0x30,0xc,0x31},{0x30,0x14,0x31},{0x30,0x1a,0x31}}) {
        const auto before=a.words;const auto queue=w.actors.commands(7);const auto clock=w.clocks[7];bool refused=false;
        try {w.commands.start(8,5,4,3,values);} catch(const Unsupported&) {refused=true;}
        require(refused && a.words==before && w.actors.commands(7)==queue && w.clocks[7].sequence==clock.sequence && w.clocks[7].phase==clock.phase && w.clocks[7].rate==clock.rate,"unsupported moving jump mutated owners");
    }
    a[A::flags]|=0x40;const auto before=a.words;const auto queue=w.actors.commands(7);bool refused=false;
    w.commands.retainLegacyStationaryCollision=true;
    try {w.commands.start(8,5,4,3,{0x30,0x31});} catch(const Unsupported&) {refused=true;}
    require(refused && a.words==before && w.actors.commands(7)==queue,"legacy collidable jump failure changed");
    w.commands.retainLegacyStationaryCollision=false;
    a[A::flags]&=~0x40;require(w.commands.start(8,5,4,3,{0x30,0x31}),"stationary jump start");
    require(fieldActorActionActive(w.actors,5),"jump lost event owner");
    w.actors.resetForLoadMap(c);require(w.actors.commands(7)==std::array<std::int32_t,32>{} && !fieldActorActionActive(w.actors,5),"map release retained jump owner");
    require(fieldParabola(32,0,0)==-1,"original zero-span parabola sentinel");
}
}
int main(int argc,char** argv) {
    int pass=0,fail=0;
    try {
        require(argc==2,"Expected actor jump fixture");std::ifstream file(argv[1]);std::string line;std::getline(file,line);
        require(line=="SERAPH_ACTOR_JUMP_ARM_V1","jump fixture version");
        const auto bytes=[&]{std::getline(file,line);Bytes b;std::istringstream in(line);int n;while(in>>n) b.data.push_back(std::uint8_t(n));return b;};
        const auto c=bytes(),types=bytes();int rows=0;
        while(std::getline(file,line)) if(!line.empty()) {try {replay(line,c,types);++pass;} catch(const std::exception& e) {++fail;std::cout<<"FAIL ARM jump "<<rows<<": "<<e.what()<<'\n';}++rows;}
        require(rows==256,"jump fixture inventory");boundaries(c,types);++pass;
    } catch(const std::exception& e) {++fail;std::cout<<"FAIL "<<e.what()<<'\n';}
    std::cout<<pass<<" actor-jump cases, "<<fail<<" failures\n";return fail?1:0;
}
