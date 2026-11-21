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
FieldEvent script(int id,int visible) {
    FieldEvent e{};e.header[1]=250;e.header[7]=1;e.header[8]=4;
    e.commands={{0,{0x21,std::uint8_t(id),std::uint8_t(visible)}},{3,{0xff}}};return e;
}
void stopAtNext(FieldEventLoop& loop,FieldBanks& banks,FieldSceneServices& scene,std::size_t offset=3) {
    bool stopped=false;
    try {loop.tick(banks,{},scene);} catch(const Unsupported& e) {
        stopped=std::string(e.what()).find("Unimplemented field opcode 255")!=std::string::npos;
    }
    require(stopped && loop.trace().back().block==1 && loop.trace().back().sourceOffset==offset,"actor command did not advance to retained next opcode");
}
void initializeActors(FieldActors& actors,FieldResources& resources,std::uint32_t seed,int target,int slot) {
    for(unsigned i=0;i<64;++i) for(auto& word:actors.at(i).words) {
        seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;std::memcpy(&word,&seed,sizeof word);
    }
    for(unsigned i=0;i<64;++i) actors.at(i)[A::id]=1000+int(i);
    actors.at(5)[A::id]=-1;
    if(slot>=0) {actors.at(std::size_t(slot))[A::id]=target;if(slot==17) actors.at(63)[A::id]=target;}
    for(unsigned i=0;i<64;++i) resources.palette.targets.actors[i]={actors.at(i)[A::id],int(i),(actors.at(i)[A::flags]&0x800)!=0};
}
void verifyActors(FieldActors& actors,FieldResources& resources,const std::array<FieldActor,64>& expected,
                  const decltype(FieldResources::palette.targets.actors)& targets,int slot) {
    for(unsigned i=0;i<64;++i) {
        require(actors.at(i).words==expected[i].words,"native ARM full actor-record mismatch");
        const auto& actual=resources.palette.targets.actors[i];
        const bool active=int(i)==slot ? (expected[i][A::flags]&0x800)!=0 : targets[i].active;
        require(actual.eventId==targets[i].eventId && actual.imageInfo==targets[i].imageInfo && actual.active==active,"palette selection mirror or unrelated target changed");
    }
}
void replay(const std::string& line) {
    std::istringstream in(line);std::uint32_t seed;int target,visible,slot;in>>seed>>target>>visible>>slot;
    require(bool(in),"visibility fixture header");
    const auto c=constants();FieldResources resources([](const auto&,int,int)->FieldImage{throw std::runtime_error("unexpected image load");});
    FieldActors actors(c,resources,{});initializeActors(actors,resources,seed,target,slot);
    const auto targets=resources.palette.targets.actors;auto expected=actors.slots();
    for(auto& word:expected[slot<0?0:std::size_t(slot)].words) in>>word;
    require(bool(in),"truncated visibility fixture");
    FieldSceneServices scene(c);FieldBanks banks(0);FieldEventLoop loop({script(target,visible)},&actors);
    const bool expectedControl=target==125 && slot>=0 ? visible!=0 : scene.controlVisible;
    stopAtNext(loop,banks,scene);
    verifyActors(actors,resources,expected,targets,slot);
    require(scene.controlVisible==expectedControl,"control visibility mirror mismatch");
    const auto before=actors.slots();stopAtNext(loop,banks,scene);
    for(unsigned i=0;i<64;++i) require(actors.at(i).words==before[i].words,"retained next opcode changed actor state");
}
void replayParameters(const std::string& line) {
    std::istringstream in(line);
    std::uint32_t seed;
    int target,slot,size;
    in>>seed>>target>>slot>>size;
    require(bool(in) && slot>=-1 && slot<64 && size>=7 && size<=15,"actor parameters fixture header");
    std::vector<std::uint8_t> command;
    for(int i=0;i<size;++i) {
        unsigned value;
        in>>value;
        require(bool(in) && value<=255,"actor parameters fixture command");
        command.push_back(std::uint8_t(value));
    }
    std::array<std::int32_t,10> scratch{};
    for(auto& word:scratch) in>>word;
    const auto c=constants();
    FieldResources resources([](const auto&,int,int)->FieldImage{throw std::runtime_error("unexpected image load");});
    FieldActors actors(c,resources,{});
    initializeActors(actors,resources,seed,target,slot);
    const auto targets=resources.palette.targets.actors;
    auto expected=actors.slots();
    for(auto& word:expected[slot<0?0:std::size_t(slot)].words) in>>word;
    require(bool(in),"truncated actor parameters fixture");

    FieldBanks banks(0);
    if(command[1]&1) banks.setVariable(2,command[2],target);
    FieldEvent event=script(0,0);
    event.commands={{0,command},{std::size_t(size),{0xff}}};
    FieldMachine vm({event},250);
    vm.step(banks);
    require(vm.service() && vm.scriptWork()==scratch,"native ARM script work mismatch");

    FieldSceneServices scene(c);
    FieldEventLoop loop({event},&actors);
    const bool expectedControl=target==125 && slot>=0 ? (expected[std::size_t(slot)][A::flags]&0x400)!=0 : scene.controlVisible;
    stopAtNext(loop,banks,scene,std::size_t(size));
    verifyActors(actors,resources,expected,targets,slot);
    require(scene.controlVisible==expectedControl,"packed parameters control visibility mirror mismatch");
    stopAtNext(loop,banks,scene,std::size_t(size));
    verifyActors(actors,resources,expected,targets,slot);
}
void truncatedParameters() {
    FieldEvent event=script(0,0);
    event.commands={{0,{0x7a,0,125,0,0,0,1}}};
    FieldMachine vm({event},250);
    FieldBanks banks(0);
    bool rejected=false;
    try {vm.step(banks);} catch(const std::exception&) {rejected=true;}
    require(rejected && !vm.service() && vm.scriptWork()==std::array<std::int32_t,10>{},"truncated parameters published a partial service");
}
void ownership() {
    int loads=0;FieldResources r([&](const auto&,int,int){++loads;return FieldImage{{1,1,{1,2,3,255}},{},{},{}};});
    FieldActors actors(constants(),r,{});
    actors.at(0)[A::id]=6;actors.at(1)[A::id]=125;
    actors.at(0)[A::flags]=0x800;
    actors.at(1)[A::flags]=0x800;
    r.setCharacterImage(0,77,0);r.setCharacterImage(1,77,0);
    actors.at(0)[A::image]=actors.at(1)[A::image]=0;
    actors.setVisible(6,true);actors.setVisible(125,true);
    r.palette.controllers.setChange(44,2,{10,20,30,255},17,2,true);
    const auto controller=r.palette.controllers.controller(44);const auto texture=r.palette.controllers.texture(44);
    const auto* pixels=r.characters()[0].asset->pixels.rgba.data();const auto before=actors.at(0);
    require(actors.setVisible(6,false),"existing NPC lookup failed");
    auto expected=before;expected[A::flags]&=~0x400;
    require(actors.at(0).words==expected.words,"visibility changed appearance/action/position/image words");
    require(r.palette.targets.select(1,6,r.palette.controllers).test(44),"hiding an enabled actor dropped its named palette target");
    actors.setVisible(125,false);
    const auto hiddenTargets=r.palette.targets.select(0,2,r.palette.controllers);
    require(hiddenTargets.count()==1 && hiddenTargets.test(44),"two hidden enabled owners must still select their shared image once");
    actors.setVisible(6,true);
    require(r.palette.targets.select(1,6,r.palette.controllers).test(44),"show changed the palette target of an enabled actor");
    const auto& actual=r.palette.controllers.controller(44);const auto& tex=r.palette.controllers.texture(44);
    require(actual.flags==controller.flags && actual.elapsed==controller.elapsed && actual.duration==controller.duration && actual.loops==controller.loops && actual.reverse==controller.reverse && actual.target.blend==controller.target.blend && actual.target.multiply==controller.target.multiply && actual.target.add==controller.target.add,"visibility changed palette controller");
    require(tex.valid==texture.valid && tex.references==texture.references && tex.color.blend==texture.color.blend && tex.color.multiply==texture.color.multiply && tex.color.add==texture.color.add,"visibility changed texture state");
    require(loads==1 && r.characters()[0].owners==2 && r.characters()[0].asset->pixels.rgba.data()==pixels && r.palette.targets.actors[0].imageInfo==0 && r.palette.targets.actors[1].imageInfo==0,"visibility released/reloaded shared image ownership");
}
void appearance() {
    FieldResources r([](const auto&,int,int)->FieldImage{throw std::runtime_error("unexpected load");});
    FieldActors actors(constants(),r,{});actors.at(0)[A::id]=6;actors.at(0)[A::state]=2;actors.at(0)[A::flags]=0x4c00;
    FieldEvent e{};e.header[1]=6;
    actors.setVisible(6,false);const auto before=actors.at(0);
    actors.update(e,true);
    require(actors.at(0).words==before.words && !(actors.at(0)[A::flags]&0x400),"appearance refresh undid script visibility");
    require(r.palette.targets.actors[0].active,"appearance refresh dropped the hidden enabled palette target");
}
void missingRegistry() {
    const auto c=constants();FieldBanks banks(0);FieldSceneServices scene(c);
    FieldEventLoop npc({script(6,0)});const auto result=npc.tick(banks,{},scene);
    require(result.service && result.service->opcode==0x21 && result.service->location.block==0,"unowned NPC was silently acknowledged");
    FieldEventLoop control({script(125,0)});stopAtNext(control,banks,scene);
    require(!scene.controlVisible,"existing logical control-only host regressed");
}
}
int main(int argc,char** argv) {
    int pass=0,fail=0;
    try {
        const bool parameters=argc==3 && std::string(argv[1])=="--parameters";
        require(argc==2 || parameters,"Expected actor ARM fixture");
        std::ifstream file(argv[parameters?2:1]);std::string line;
        std::getline(file,line);
        require(line==(parameters?"SERAPH_ACTOR_PARAMETERS_ARM_V1":"SERAPH_ACTOR_VISIBILITY_ARM_V1"),"actor fixture version");
        int rows=0;
        const auto specimen=parameters?replayParameters:replay;
        while(std::getline(file,line)) if(!line.empty()) {try {specimen(line);++pass;} catch(const std::exception& e) {++fail;std::cout<<"FAIL ARM "<<rows<<": "<<e.what()<<'\n';}++rows;}
        require(rows==(parameters?128:64),"actor ARM inventory");
        const auto boundaries=parameters?std::vector{truncatedParameters}:std::vector{ownership,appearance,missingRegistry};
        for(auto test:boundaries) {try {test();++pass;} catch(const std::exception& e) {++fail;std::cout<<"FAIL boundary: "<<e.what()<<'\n';}}
    } catch(const std::exception& e) {++fail;std::cout<<"FAIL "<<e.what()<<'\n';}
    std::cout<<pass<<" actor-visibility cases, "<<fail<<" failures\n";return fail?1:0;
}
