#include "field_actors.h"
#include "field_motor.h"
#include "field_runtime.h"
#include <cstring>
#include <fstream>
#include <iostream>
#include <limits>
#include <sstream>
using namespace seraph;
namespace {
using A=FieldActor;
constexpr std::array<int,6> workIndices{32,47,111,112,191,255};
void require(bool ok,const char* message) {if(!ok) throw std::runtime_error(message);}
Bytes constants() {Bytes c;c.data.resize(0x80);c.data[11]=125;return c;}
FieldTileMap geometry(int width=27,int height=45) {FieldTileMap m;m.start.width=width;m.start.height=height;return m;}
FieldEvent script(const std::vector<std::uint8_t>& packet) {
    FieldEvent e{};e.header[1]=250;e.header[7]=1;e.header[8]=4;
    e.commands={{77,packet},{99,{0x1b,0,8}}};return e;
}
void sameActors(const FieldActors& actors,const std::array<A,64>& expected) {
    for(unsigned i=0;i<64;++i) require(actors.at(i).words==expected[i].words,"actor record changed outside original position contract");
}
void samePalette(const FieldPaletteScene& actual,const FieldPaletteScene& expected) {
    require(actual.targets.mapChips==expected.targets.mapChips,"position changed chip ownership");
    for(unsigned i=0;i<64;++i) {
        const auto& a=actual.targets.actors[i];const auto& e=expected.targets.actors[i];
        require(a.eventId==e.eventId && a.imageInfo==e.imageInfo && a.active==e.active,"position changed actor palette target");
    }
    for(int i=0;i<512;++i) {
        const auto& a=actual.controllers.controller(i);const auto& e=expected.controllers.controller(i);
        require(a.flags==e.flags && a.elapsed==e.elapsed && a.duration==e.duration && a.loops==e.loops && a.reverse==e.reverse
            && a.target.blend==e.target.blend && a.target.multiply==e.target.multiply && a.target.add==e.target.add,"position changed palette controller");
        const auto& x=actual.controllers.texture(i);const auto& y=expected.controllers.texture(i);
        require(x.valid==y.valid && x.references==y.references && x.color.blend==y.color.blend
            && x.color.multiply==y.color.multiply && x.color.add==y.color.add,"position changed texture state");
    }
}
template<class F> void unsupported(F f,const char* message) {
    bool stopped=false;try {f();} catch(const Unsupported&) {stopped=true;}require(stopped,message);
}
void replay(const std::string& line) {
    std::istringstream in(line);std::uint32_t seed;int width,height,slot,duplicate,mask,indirect;
    in>>seed>>width>>height>>slot>>duplicate>>mask>>indirect;
    std::array<int,6> operands{};std::array<std::int32_t,6> work{};
    for(auto& n:operands) in>>n;for(auto& n:work) in>>n;
    A before,after;for(auto& n:before.words) in>>n;for(auto& n:after.words) in>>n;
    require(bool(in),"truncated position fixture");
    std::string extra;require(!(in>>extra),"extra position fixture fields");
    require(slot>=0 && slot<64 && (duplicate==-1 || duplicate==63),"invalid position fixture actor slots");
    const auto c=constants();FieldBanks banks(0);
    FieldResources resources([](const auto&,int,int)->FieldImage{throw std::runtime_error("position unexpectedly loaded an image");});
    FieldActorServices services;
    services.command=[](A&,int){throw std::runtime_error("position unexpectedly changed an action/controller");};
    services.random=[](int)->int{throw std::runtime_error("position unexpectedly drew RNG");};
    FieldActors actors(c,resources,services);
    for(unsigned i=0;i<64;++i) for(auto& word:actors.at(i).words) {
        seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;std::memcpy(&word,&seed,sizeof word);
    }
    for(unsigned i=0;i<64;++i) actors.at(i)[A::id]=1000+int(i);
    actors.at(5)[A::id]=-1;actors.at(std::size_t(slot))=before;
    if(duplicate>=0) actors.at(std::size_t(duplicate))[A::id]=before[A::id];
    for(unsigned i=0;i<64;++i) resources.palette.targets.actors[i]={actors.at(i)[A::id],int(i),(actors.at(i)[A::flags]&0x400)!=0};
    resources.palette.controllers.loadImage(44,true,7);
    resources.palette.controllers.setChange(44,2,{12,34,56,255},19,3,false);
    const auto palette=resources.palette;auto expected=actors.slots();expected[std::size_t(slot)]=after;
    std::vector<std::uint8_t> packet{0x20,std::uint8_t(mask),std::uint8_t(indirect)};
    for(auto n:operands) {require(n>=0 && n<=255,"fixture packet byte out of range");packet.push_back(std::uint8_t(n));}
    for(unsigned i=0;i<6;++i) banks.setVariable(2,workIndices[i],work[i]);
    const auto map=geometry(width,height);FieldMachine vm({script(packet)},250);
    require(vm.step(banks)==FieldOutcome::service && vm.location().block==0,"position did not retain decoded request");
    std::vector<std::int32_t> arguments{mask};
    for(unsigned i=0;i<6;++i) arguments.push_back((indirect&(1U<<i))?work[i]:operands[i]);
    require(vm.service()->arguments==arguments,"packet signedness/indirection or mask decoding mismatch");
    unsupported([&]{vm.completeService();},"generic completion bypassed position ownership");
    require(vm.location().block==0 && vm.service()->arguments==arguments,"rejected completion changed request");
    vm.applyPositionService(actors,map);
    require(vm.location().block==1 && !vm.service(),"position service did not advance exactly one block");
    sameActors(actors,expected);samePalette(resources.palette,palette);
    for(int i=0;i<512;++i) {
        int expectedWork=0;for(unsigned j=0;j<6;++j) if(i==workIndices[j]) expectedWork=work[j];
        require(banks.variable(2,i)==expectedWork,"position changed work or persistent-page alias");
    }
    unsupported([&]{vm.step(banks);},"next opcode was not retained");
    require(vm.location().block==1 && vm.location().sourceOffset==99,"next instruction moved after unsupported opcode");
    sameActors(actors,expected);
}
void ownership() {
    int loads=0,commands=0,draws=0;
    FieldResources resources([&](const auto&,int,int){++loads;return FieldImage{{1,1,{1,2,3,255}},{},{},{}};});
    std::array<FieldActorAnimationState,64> clocks{};
    for(unsigned i=0;i<64;++i) {clocks[i].sequence=int(i);clocks[i].phase=float(i)+0.5f;clocks[i].rate=0.75f;clocks[i].enabled=(i%2)!=0;}
    const auto oldClocks=clocks;
    FieldActorServices services;
    services.command=[&](A& a,int){++commands;clocks.at(std::size_t(a[A::slot])).select(0,16);};
    services.random=[&](int){++draws;return 0;};
    FieldActors actors(constants(),resources,services);
    auto& actor=actors.at(0);actor[A::id]=6;actors.at(1)[A::id]=125;
    actor[A::flags]=0x480a;actor[A::state]=4;actor[A::eventOwner]=12;
    actor[A::commandIndex]=7;actor[A::commandCount]=19;actor[A::elapsed]=17;
    actor[A::look]=3;actor[A::previousLook]=2;
    resources.setCharacterImage(0,77,0);resources.setCharacterImage(1,77,0);
    actor[A::image]=actors.at(1)[A::image]=0;
    actors.setVisible(6,false);actors.setVisible(125,true);
    resources.palette.controllers.setChange(44,2,{12,34,56,255},17,2,true);
    const auto palette=resources.palette;const auto* pixels=resources.characters()[0].asset->pixels.rgba.data();
    auto expected=actors.slots();auto& e=expected[0];
    e[A::layer]=2;e[A::x]=26;e[A::y]=0;e[A::z]=0;e[A::pixelX]=848;e[A::pixelY]=16;
    e[A::origin]=0x20001a;e[A::moveDirection]=7;e[A::facing]=1;e[A::previousLook]=3;e[A::look]=1;
    actors.setPosition(6,31,{2,std::numeric_limits<int>::max(),-1,7,std::numeric_limits<int>::min()},geometry());
    sameActors(actors,expected);samePalette(resources.palette,palette);
    require(loads==1 && commands==0 && draws==0,"position invoked resource/action/RNG services");
    require(resources.characters()[0].owners==2 && resources.characters()[0].asset->pixels.rgba.data()==pixels,"position replaced shared character image");
    for(unsigned i=0;i<64;++i) require(clocks[i].sequence==oldClocks[i].sequence && clocks[i].phase==oldClocks[i].phase
        && clocks[i].rate==oldClocks[i].rate && clocks[i].enabled==oldClocks[i].enabled,"position changed animation controller");
}
void failures() {
    FieldResources resources([](const auto&,int,int)->FieldImage{throw std::runtime_error("unexpected image load");});
    FieldActors actors(constants(),resources,{});actors.at(0)[A::id]=6;
    const auto before=actors.slots();const auto palette=resources.palette;FieldBanks banks(0);
    // All failures retain the original actor and packet so an absent owner is never acknowledged.
    for(int scenario=0;scenario<6;++scenario) {
        auto map=geometry();std::vector<std::uint8_t> packet{0x20,31,0,6,1,2,3,4,5};
        if(scenario==0) packet[3]=250;
        else if(scenario==1) map.start.width=0;
        else if(scenario==2) map.start.height=-1;
        else if(scenario==3) packet[7]=8;
        else if(scenario==4) {packet[2]=16;packet[7]=255;banks.setVariable(2,255,-1);}
        else {packet[1]=0;actors.at(0)[A::moveDirection]=-1;}
        const auto original=actors.slots();FieldMachine vm({script(packet)},250);
        require(vm.step(banks)==FieldOutcome::service,"invalid position packet was not retained");
        const auto args=vm.service()->arguments;
        unsupported([&]{vm.applyPositionService(actors,map);},"unsafe position request was acknowledged");
        sameActors(actors,original);samePalette(resources.palette,palette);
        require(vm.location().block==0 && vm.service()->arguments==args,"failed position service advanced or replaced request");
        actors.at(0)=before[0];
    }
}
void integration() {
    FieldResources resources([](const auto&,int,int)->FieldImage{throw std::runtime_error("unexpected image load");});
    const auto c=constants();FieldActors actors(c,resources,{});FieldBanks banks(0);FieldSceneServices scene(c);
    auto& a=actors.at(0);a[A::id]=6;a[A::x]=0;a[A::y]=21;a[A::pixelX]=31;a[A::pixelY]=680;
    a[A::moveDirection]=3;a[A::look]=2;a[A::previousLook]=1;a[A::z]=-31;
    const auto before=actors.slots();const auto map=geometry();
    // High mask bits are ignored; only elevation is requested, like Map101's packet.
    const auto event=script({0x20,0xf0,0xc0,6,0,0,0,0,2});
    FieldEventLoop noMap({event},&actors);const auto first=noMap.tick(banks,{},scene);
    require(first.service && first.service->opcode==0x20 && first.service->location.block==0,"missing geometry was silently acknowledged");sameActors(actors,before);
    FieldSceneServices bare(c);FieldEventLoop noActors({event},nullptr,&map);
    require(noActors.tick(banks,{},bare).service.has_value(),"missing actors were silently acknowledged");
    FieldEventLoop loop({event},&actors,&map);
    auto boundary=[&]{
        bool stopped=false;try {loop.tick(banks,{},scene);} catch(const Unsupported& e) {stopped=std::string(e.what()).find("Unimplemented field opcode 27")!=std::string::npos;}
        require(stopped && loop.trace().back().block==1 && loop.trace().back().sourceOffset==99,"loop did not retain next look-actor instruction");
    };
    boundary();auto expected=before;auto& e=expected[0];
    e[A::pixelX]=16;e[A::pixelY]=688;e[A::z]=64;e[A::origin]=0x21500;e[A::facing]=3;e[A::look]=3;e[A::previousLook]=2;
    sameActors(actors,expected);boundary();sameActors(actors,expected);
}
void malformed() {
    const std::vector<std::uint8_t> full{0x20,31,63,32,47,111,112,191,255};
    FieldBanks banks(0);
    for(std::size_t size=1;size<full.size();++size) {
        FieldMachine vm({script({full.begin(),full.begin()+std::ptrdiff_t(size)})},250);
        bool stopped=false;try {vm.step(banks);} catch(const std::exception&) {stopped=true;}
        require(stopped && vm.location().block==0 && !vm.service(),"truncated position packet advanced or created partial service");
    }
}
}
int main(int argc,char** argv) {
    int pass=0,fail=0;
    try {
        require(argc==2,"Expected actor-position ARM fixture");std::ifstream file(argv[1]);std::string line;
        std::getline(file,line);require(line=="SERAPH_ACTOR_POSITION_ARM_V1","position fixture version");int rows=0;
        while(std::getline(file,line)) if(!line.empty()) {try {replay(line);++pass;} catch(const std::exception& e) {++fail;std::cout<<"FAIL ARM "<<rows<<": "<<e.what()<<'\n';}++rows;}
        require(rows==256,"position ARM inventory");
        for(auto test:{ownership,failures,integration,malformed}) {try {test();++pass;} catch(const std::exception& e) {++fail;std::cout<<"FAIL boundary: "<<e.what()<<'\n';}}
    } catch(const std::exception& e) {++fail;std::cout<<"FAIL "<<e.what()<<'\n';}
    std::cout<<pass<<" actor-position cases, "<<fail<<" failures\n";return fail?1:0;
}
