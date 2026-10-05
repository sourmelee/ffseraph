#include "field_actors.h"
#include "field_runtime.h"
#include <cstring>
#include <fstream>
#include <iostream>
#include <sstream>
using namespace seraph;
namespace {
using A=FieldActor;
void require(bool ok,const char* text) {if(!ok) throw std::runtime_error(text);}
Bytes constants() {Bytes c;c.data.resize(0x80);c.data[11]=125;return c;}
FieldEvent script(int id,int enabled) {
    FieldEvent e{};e.header[1]=250;e.header[7]=1;e.header[8]=4;
    e.commands={{0,{0x24,std::uint8_t(id),std::uint8_t(enabled)}},{3,{0xff}}};return e;
}
void stopAtNext(FieldEventLoop& loop,FieldBanks& banks,FieldSceneServices& scene) {
    bool stopped=false;
    try {loop.tick(banks,{},scene);} catch(const Unsupported& e) {
        stopped=std::string(e.what()).find("Unimplemented field opcode 255")!=std::string::npos;
    }
    require(stopped && loop.trace().back().block==1 && loop.trace().back().sourceOffset==3,"collision did not advance to retained next opcode");
}
void replay(const std::string& line) {
    std::istringstream in(line);std::uint32_t seed;int target,enabled,slot;in>>seed>>target>>enabled>>slot;
    const auto c=constants();FieldResources resources([](const auto&,int,int)->FieldImage{throw std::runtime_error("unexpected image load");});
    FieldActors actors(c,resources,{});
    for(unsigned i=0;i<64;++i) for(auto& word:actors.at(i).words) {
        seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;std::memcpy(&word,&seed,sizeof word);
    }
    for(unsigned i=0;i<64;++i) actors.at(i)[A::id]=1000+int(i);
    actors.at(5)[A::id]=-1;
    if(slot>=0) {actors.at(std::size_t(slot))[A::id]=target;if(slot==17) actors.at(63)[A::id]=target;}
    for(unsigned i=0;i<64;++i) resources.palette.targets.actors[i]={actors.at(i)[A::id],int(i),(actors.at(i)[A::flags]&0x400)!=0};
    const auto targets=resources.palette.targets.actors;auto expected=actors.slots();
    for(auto& word:expected[slot<0?0:std::size_t(slot)].words) in>>word;
    require(bool(in),"truncated collision fixture");
    FieldSceneServices scene(c);FieldBanks banks(0);FieldEventLoop loop({script(target,enabled)},&actors);
    const bool expectedControl=scene.controlVisible;
    stopAtNext(loop,banks,scene);
    for(unsigned i=0;i<64;++i) {
        require(actors.at(i).words==expected[i].words,"native ARM full actor-record mismatch");
        const auto& actual=resources.palette.targets.actors[i];
        const bool active=targets[i].active;
        require(actual.eventId==targets[i].eventId && actual.imageInfo==targets[i].imageInfo && actual.active==active,"palette selection mirror or unrelated target changed");
    }
    require(scene.controlVisible==expectedControl,"control collision mirror mismatch");
    const auto before=actors.slots();stopAtNext(loop,banks,scene);
    for(unsigned i=0;i<64;++i) require(actors.at(i).words==before[i].words,"retained next opcode changed actor state");
}
void collisionAndOwnership() {
    int loads=0;FieldResources r([&](const auto&,int,int){++loads;return FieldImage{{1,1,{1,2,3,255}},{},{},{}};});
    const auto c=constants();FieldActors actors(c,r,{});actors.at(0)[A::id]=125;actors.at(0)[A::flags]=0xc40;
    r.setCharacterImage(0,77,0);const auto* pixels=r.characters()[0].asset->pixels.rgba.data();
    const auto controller=r.palette.controllers.controller(44);const auto texture=r.palette.controllers.texture(44);
    FieldTileMap map;std::array<std::vector<FieldChip>,2> chips;
    auto pass=[&] {std::vector<FieldCollisionActor> collision(1);collision[0].flags=std::uint32_t(actors.at(0)[A::flags]);return fieldMovePass(map,chips,collision,0,0,0,{});};
    require(pass()==FieldPass::terrain,"Enabled actor must check map bounds");
    require(actors.setCollisionEnabled(125,false) && pass()==FieldPass::open,"Disabled collision must bypass map/bounds lookup");
    require(actors.setCollisionEnabled(125,true) && pass()==FieldPass::terrain,"Collision re-enable must restore bounds checking");
    const auto& after=r.palette.controllers.controller(44);const auto& tex=r.palette.controllers.texture(44);
    require(after.flags==controller.flags && after.elapsed==controller.elapsed && after.duration==controller.duration && after.loops==controller.loops && after.target.blend==controller.target.blend && tex.references==texture.references && tex.valid==texture.valid,"Collision changed palette controller/texture");
    require(loads==1 && r.characters()[0].owners==1 && r.characters()[0].asset->pixels.rgba.data()==pixels,"Collision changed image ownership");
}
void missingRegistry() {
    const auto c=constants();FieldBanks banks(0);FieldSceneServices scene(c);
    FieldEventLoop loop({script(125,0)});const auto result=loop.tick(banks,{},scene);
    require(result.service && result.service->opcode==0x24 && result.service->location.block==0,"Unowned collision flag was acknowledged");
    FieldMachine vm({script(125,255)},250);require(vm.step(banks)==FieldOutcome::service && vm.service()->arguments==std::vector<std::int32_t>{125,1},"Collision bool byte decoding");
    bool stopped=false;try {vm.completeService();} catch(const Unsupported&) {stopped=true;}require(stopped && vm.location().block==0,"Unowned collision advanced PC");
    for(std::size_t size=1;size<3;++size) {auto e=script(125,0);e.commands[0].bytes.resize(size);FieldMachine shortVm({e},250);stopped=false;try {shortVm.step(banks);} catch(const std::exception&) {stopped=true;}require(stopped && shortVm.location().block==0 && !shortVm.service(),"Truncated collision packet advanced PC");}
}
}
int main(int argc,char** argv) {
    int pass=0,fail=0;try {require(argc==2,"Expected actor collision ARM fixture");std::ifstream file(argv[1]);std::string line;
        std::getline(file,line);require(line=="SERAPH_ACTOR_COLLISION_ARM_V1","Collision fixture version");int rows=0;
        while(std::getline(file,line)) if(!line.empty()) {try {replay(line);++pass;} catch(const std::exception& e) {++fail;std::cout<<"FAIL ARM "<<rows<<": "<<e.what()<<'\n';}++rows;}
        require(rows==64,"Collision ARM inventory");collisionAndOwnership();++pass;missingRegistry();++pass;
    } catch(const std::exception& e) {++fail;std::cout<<"FAIL "<<e.what()<<'\n';}
    std::cout<<pass<<" actor-collision cases, "<<fail<<" failures\n";return fail?1:0;
}
