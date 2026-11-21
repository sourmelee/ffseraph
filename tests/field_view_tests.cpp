#include "field_actors.h"
#include "field_runtime.h"
#include <fstream>
#include <iostream>
#include <sstream>
using namespace seraph;
namespace {
using A=FieldActor;
void require(bool ok,const char* text) {if(!ok) throw std::runtime_error(text);}
Bytes constants() {Bytes c;c.data.resize(256);c.data[11]=125;c.data[0x9b]=90;return c;}
FieldEvent script(const std::vector<std::uint8_t>& packet) {
    FieldEvent e{};e.header[1]=250;e.header[7]=1;e.header[8]=4;
    e.commands={{0,packet},{30,{0xff}}};return e;
}
void sameActors(const FieldActors& actors,const std::array<A,64>& before) {
    for(unsigned i=0;i<64;++i) require(actors.at(i).words==before[i].words,"view command mutated actor ownership/state");
}
void replay(const std::string& line) {
    std::istringstream in(line);char kind;in>>kind;
    auto c=constants();FieldBanks banks(0);FieldSceneServices scene(c);
    FieldResources resources([](const auto&,int,int)->FieldImage{throw std::runtime_error("unexpected image load");});
    FieldActors actors(c,resources,{});FieldTileMap map;map.start.width=27;map.start.height=45;
    map.clampCamera=true;map.overhead=17;map.layers.resize(2);map.layers[0].scrollX=8;map.layers[1].scrollY=16;
    int look=-19;std::array<std::uint32_t,22> selection;
    for(unsigned i=0;i<22;++i) selection[i]=i*71+5;
    std::vector<std::uint8_t> packet;auto expectedSelection=selection;int expectedLook=look;
    std::uint32_t expectedFlags=0;bool expectedOption=false;
    if(kind=='C') {
        int mask,operand,work,slot,assigned,old;in>>mask>>operand>>work>>slot>>assigned>>old>>expectedLook;
        for(unsigned i=0;i<64;++i) {actors.at(i)[A::id]=1000+int(i);actors.at(i)[A::slot]=int(i);}
        if(slot>=0) {
            const int target=(mask&1)?work:operand;
            actors.at(std::size_t(slot))[A::id]=target;actors.at(std::size_t(slot))[A::slot]=assigned;
            if(slot==5 || slot==17) actors.at(63)[A::id]=target;
        }
        look=old;banks.setVariable(2,operand,work);packet={0x1b,std::uint8_t(mask),std::uint8_t(operand)};
    } else if(kind=='O') {
        int angle,wait,minimum,maximum;in>>angle>>wait>>minimum>>maximum;c.data[0x9a]=std::uint8_t(minimum);c.data[0x9b]=std::uint8_t(maximum);
        for(unsigned i=12;i<=16;++i) {std::int32_t n;in>>n;selection[i]=std::uint32_t(n);}
        expectedSelection=selection;
        for(unsigned i=12;i<=16;++i) {std::int32_t n;in>>n;expectedSelection[i]=std::uint32_t(n);}
        packet={0x43,std::uint8_t(angle),0,0,std::uint8_t(wait)};
    } else if(kind=='M') {
        unsigned selector,value;int mirror,expected;in>>selector>>value>>map.scriptFlags>>mirror>>expectedFlags>>expected;
        map.optionDc33=mirror!=0;expectedOption=expected!=0;
        packet={0x64,std::uint8_t(selector>>8),std::uint8_t(selector),std::uint8_t(value>>8),std::uint8_t(value)};
    } else throw std::runtime_error("unknown view fixture row");
    require(bool(in),"truncated view fixture");std::string extra;require(!(in>>extra),"extra view fixture fields");
    const auto before=actors.slots();scene.view={&actors,&map,&look,&selection,&c};
    FieldMachine vm({script(packet)},250);require(vm.step(banks)==FieldOutcome::service,"view packet was not retained");
    require(scene.apply(*vm.service()),"supported view packet lacked owners");vm.completeService();
    require(vm.location().block==1 && !vm.waiting(),"immediate view packet created wait or advanced wrong PC");
    sameActors(actors,before);require(selection==expectedSelection && look==expectedLook,"native camera/oblique result mismatch");
    require(map.scriptFlags==expectedFlags && map.optionDc33==expectedOption,"native map option result mismatch");
    require(map.clampCamera && map.overhead==17 && map.start.width==27 && map.start.height==45
        && map.layers.size()==2 && map.layers[0].scrollX==8 && map.layers[1].scrollY==16,"map option changed unrelated map data");
    require(scene.controlEventId==125 && scene.controlVisible && scene.nextFrameTriggers.empty(),"view command changed control/trigger ownership");
}
void missingOwners() {
    auto c=constants();FieldSceneServices scene(c);
    for(auto packet:std::vector<std::vector<std::uint8_t>>{{0x1b,0,8},{0x43,70,0,0,1},{0x64,0,64,0,0}}) {
        FieldBanks banks(0);FieldEventLoop loop({script(packet)});const auto result=loop.tick(banks,{},scene);
        require(result.service && result.service->location.block==0 && result.service->opcode==packet[0],"missing view owners were acknowledged");
    }
}
void guardedScopes() {
    auto c=constants();FieldSceneServices scene(c);FieldTileMap map;map.scriptFlags=0xdeadbeef;map.optionDc33=true;
    std::array<std::uint32_t,22> work;work.fill(71);const auto before=work;
    scene.view.map=&map;scene.view.selectionWork=&work;scene.view.constants=&c;
    for(auto args:std::vector<std::vector<std::int32_t>>{{70,1,0},{70,-1,0},{70,30,1}}) {
        bool refused=false;try {scene.apply({{0,0,0},0x43,args});} catch(const Unsupported&) {refused=true;}
        require(refused && work==before,"timed oblique boundary mutated state");
    }
    // Selector 16 (0x800, FC+0xdc31) is owned from 0.1.248; 0x12 mixes it with an explicit bit and still refuses before writing.
    // Selector 5 (32) now has a native-verified camera owner; its positive and
    // archived negative cases are covered by field_camera_clamp_contracts.
    for(int selector:{2,4,8,128,0x43,0x103,0x12}) {
        bool refused=false;try {scene.apply({{0,0,0},0x64,{selector,0}});} catch(const Unsupported&) {refused=true;}
        require(refused && map.scriptFlags==0xdeadbeef && map.optionDc33,"unsupported map flag owner mutated state");
    }
    scene.view.retainLegacyOverheadBoundary=true;
    bool refused=false;try {scene.apply({{0,0,0},0x64,{0x200,0}});} catch(const Unsupported&) {refused=true;}
    require(refused&&scene.view.legacyOverheadBoundaryEncountered&&map.scriptFlags==0xdeadbeef,
        "archived map event-start gate retains its failure without a store");
    scene.view.retainLegacyOverheadBoundary=false;
    require(scene.apply({{0,0,0},0x64,{0x200,0}})&&map.scriptFlags==(0xdeadbeefU&~0x2000U)&&map.optionDc33,
        "event-start gate clears only its original bit");
    require(scene.apply({{0,0,0},0x64,{0x200,0x2000}})&&map.scriptFlags==0xdeadbeef&&map.optionDc33,
        "event-start gate sets only its original bit");
}
void integration() {
    auto c=constants();FieldSceneServices scene(c);FieldBanks banks(0);FieldResources r([](const auto&,int,int){return FieldImage{{1,1,{1,2,3,255}},{},{},{}};});
    FieldActors actors(c,r,{});actors.at(0)[A::id]=125;actors.at(7)[A::id]=8;
    r.setCharacterImage(7,10,0);const auto* pixels=r.characters()[0].asset->pixels.rgba.data();
    r.palette.controllers.setChange(44,2,{2,3,4,255},17,2,true);const auto palette=r.palette;
    const auto before=actors.slots();int look=0;std::array<std::uint32_t,22> work{};work[12]=40;
    FieldTileMap map;map.scriptFlags=0x1234;map.optionDc33=true;
    scene.view={&actors,&map,&look,&work,&c};auto e=script({0x1b,0,8});
    e.commands={{0,{0x1b,0,8}},{4,{0x43,70,0,0,1}},{10,{0x64,0,64,0,0}},{16,{0xff}}};
    FieldEventLoop loop({e},&actors,&map);
    for(int repeat=0;repeat<2;++repeat) {
        bool stopped=false;try {loop.tick(banks,{},scene);} catch(const Unsupported& ex) {stopped=std::string(ex.what()).find("Unimplemented field opcode 255")!=std::string::npos;}
        require(stopped && loop.trace().back().block==3 && look==7 && work[12]==70 && work[13]==40 && work[14]==70 && work[15]==0 && work[16]==0,"view corridor did not retain next boundary");
        require(map.scriptFlags==(0x1234U&~0x200U) && !map.optionDc33,"live map option mask");sameActors(actors,before);
        require(r.characters()[0].owners==1 && r.characters()[0].asset->pixels.rgba.data()==pixels && r.palette.targets.actors[7].imageInfo==0,"view commands changed character image ownership");
        const auto& actual=r.palette.controllers.controller(44);const auto& expected=palette.controllers.controller(44);
        require(actual.flags==expected.flags && actual.elapsed==expected.elapsed && actual.duration==expected.duration && actual.loops==expected.loops && actual.target.multiply==expected.target.multiply,"view commands changed palette controller");
    }
}
void malformed() {
    for(auto full:std::vector<std::vector<std::uint8_t>>{{0x1b,1,255},{0x43,70,0,0,1},{0x64,0,64,0,0}})
        for(std::size_t n=1;n<full.size();++n) {
            FieldBanks banks(0);FieldMachine vm({script({full.begin(),full.begin()+std::ptrdiff_t(n)})},250);
            bool refused=false;try {vm.step(banks);} catch(const std::exception&) {refused=true;}
            require(refused && vm.location().block==0 && !vm.service(),"truncated view packet advanced");
        }
}
}
int main(int argc,char** argv) {
    int pass=0,fail=0;
    try {
        require(argc==2,"Expected view ARM fixture");std::ifstream file(argv[1]);std::string line;
        std::getline(file,line);require(line=="SERAPH_FIELD_VIEW_ARM_V1","view fixture version");int rows=0;
        while(std::getline(file,line)) if(!line.empty()) {try {replay(line);++pass;} catch(const std::exception& e) {++fail;std::cout<<"FAIL ARM "<<rows<<": "<<e.what()<<'\n';}++rows;}
        require(rows==192,"view fixture inventory");
        for(auto test:{missingOwners,guardedScopes,integration,malformed}) {try {test();++pass;} catch(const std::exception& e) {++fail;std::cout<<"FAIL boundary: "<<e.what()<<'\n';}}
    } catch(const std::exception& e) {++fail;std::cout<<"FAIL "<<e.what()<<'\n';}
    std::cout<<pass<<" field-view cases, "<<fail<<" failures\n";return fail?1:0;
}
