#include "field_actor_appearance.h"
#include "field_runtime.h"
#include <fstream>
#include <iostream>
using namespace seraph;
namespace {
using A=FieldActor;
void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
template<class F>void rejects(F f){bool stop=false;try{f();}catch(const Unsupported&){stop=true;}check(stop,"Missing owner must retain an explicit boundary");}
Bytes constants(){Bytes c{std::vector<std::uint8_t>(256)};c.data[11]=125;return c;}
FieldEvent event(const std::vector<std::uint8_t>& packet){FieldEvent e{};e.header[1]=8;e.header[7]=1;e.header[8]=5;e.commands={{0,packet},{10,{0x57}}};return e;}
void arm(const std::filesystem::path& file){
    std::ifstream in(file);std::string header;std::getline(in,header);check(header=="SERAPH_ACTOR_APPEARANCE_ARM_V1","Native appearance fixture header");unsigned id,cases=0;
    while(in>>id){
        std::vector<std::uint8_t> packet;for(unsigned i=0;i<9;i++){int v;in>>v;packet.push_back(std::uint8_t(v));}
        std::array<int,5> values;std::array<int,8> party;std::array<FieldActorAppearance,8> members;
        for(auto& v:values)in>>v;for(auto& v:party)in>>v;for(auto& m:members)in>>m.parent>>m.image>>m.palette;
        std::array<std::array<int,2>,3> keys;for(auto& key:keys)in>>key[0]>>key[1];std::array<int,4> defaults;for(auto& v:defaults)in>>v;
        std::array<FieldActor,3> input;for(auto& a:input)for(auto& v:a.words)in>>v;FieldActor expected;for(auto& v:expected.words)in>>v;
        std::array<int,10> scratch;std::array<int,12> expectedCalls;for(auto& v:scratch)in>>v;for(auto& v:expectedCalls)in>>v;check(bool(in),"Truncated native appearance profile");
        FieldBanks banks(0);constexpr int indices[]{32,47,111,191,255};for(unsigned i=0;i<5;i++)if(packet[3]&(1U<<i))banks.setVariable(2,indices[i],values[i]);
        FieldMachine vm({event(packet)},8);check(vm.step(banks)==FieldOutcome::service&&vm.location().block==0,"Decode must retain service until the owner acknowledges it");
        check(vm.scriptWork()==scratch,"Original ten-word scratch differs");const auto args=vm.service()->arguments;check(args.size()==7&&args[0]==packet[1]&&args[1]==packet[2],"Decoded source/mask differs");for(unsigned i=0;i<5;i++)check(args[2+i]==values[i],"Original byte/indirect operand differs");
        FieldResources resources{[](const auto&,int,int){throw std::runtime_error("Isolated native profile requested an image");return FieldImage{};}};FieldActors actors(constants(),resources,{});
        for(unsigned i=0;i<3;i++){actors.at(i)=input[i];auto& info=const_cast<FieldCharacterImage&>(resources.characters()[i]);info.image=keys[i][0];info.palette=keys[i][1];}
        std::vector<int> calls;FieldActorAppearanceServices services;
        services.member=[&](int n){return members.at(n);};services.partyMember=[&](int n){return members.at(party.at(n));};
        services.loadImage=[&](unsigned slot,int image,int palette){calls.insert(calls.end(),{1,int(slot),image,palette});auto& info=const_cast<FieldCharacterImage&>(resources.characters()[3]);info.image=image;info.palette=palette;actors.at(slot)[A::image]=3;};
        services.resetCommand=[&](unsigned slot){calls.insert(calls.end(),{2,int(slot),144,0});};
        services.bindAnimation=[&](unsigned slot){calls.insert(calls.end(),{3,int(slot),actors.at(slot)[A::header40],actors.at(slot)[A::anime]});};
        services.defaultImage=[&](unsigned slot){if(slot==0){const auto m=members.at(*std::find_if(party.begin(),party.end(),[](int n){return n>=0;}));return std::array<int,2>{m.image,m.palette};}return std::array<int,2>{defaults.at((slot-1)*2),defaults.at((slot-1)*2+1)};};
        const auto slot=changeFieldActorAppearance(actors,resources,packet[1],packet[2],values,services);
        if(actors.at(slot).words!=expected.words){std::cerr<<"Native case "<<id<<" mode="<<int(packet[1])<<" mask="<<int(packet[2])<<'\n';for(unsigned i=0;i<50;i++)if(actors.at(slot).words[i]!=expected.words[i])std::cerr<<" word="<<i<<" expected="<<expected.words[i]<<" actual="<<actors.at(slot).words[i]<<'\n';throw std::runtime_error("Complete original actor record differs");}
        check(calls==std::vector<int>(expectedCalls.begin(),expectedCalls.end()),"Original load/reset/bind order differs");for(unsigned i=0;i<3;i++)if(i!=slot)check(actors.at(i).words==input[i].words,"Appearance command changed a non-target actor");
        vm.completeService();check(vm.location().block==1,"Owned service must acknowledge exactly one packet");++cases;
    }
    check(in.eof()&&cases==512,"All512 native appearance profiles must execute");std::cout<<cases<<" original dispatcher/source/mask/indirection/full actor/scratch/order comparisons pass\n";
}
void resourcesAndBoundaries(){
    unsigned loads=0,resets=0,binds=0;bool failLoad=false;
    FieldResources r{[&](const std::string& prefix,int,int){check(prefix=="fldchr","Original field character image owner");if(failLoad)throw Unsupported("Deliberate asset failure");++loads;FieldImage image;image.pixels={1,1,{255,255,255,255}};return image;}};
    FieldActors actors(constants(),r,{});auto& a=actors.at(1);a[A::id]=8;a[A::anime]=1;a[A::header40]=9;a[A::flags]=0x8000;a[A::look]=0;a[A::facing]=3;
    actors.at(2)[A::id]=9;actors.at(2)[A::header40]=5;actors.at(2)[A::anime]=7;
    actors.setAppearanceImage(1,111,0);actors.setAppearanceImage(2,112,1);const auto first=a[A::image],second=actors.at(2)[A::image];check(loads==2,"Two initial cold loads");
    FieldActorAppearanceServices services;services.loadImage=[&](unsigned slot,int image,int palette){actors.setAppearanceImage(slot,image,palette);};
    services.resetCommand=[&](unsigned slot){check(actors.at(slot)[A::header40]==9||actors.at(slot)[A::header40]==5,"Command must see old parent");++resets;};
    services.bindAnimation=[&](unsigned slot){check(actors.at(slot)[A::animeBase]==actors.at(slot)[A::anime]-actors.at(slot)[A::look],"New metadata must precede binding");++binds;};
    services.defaultImage=[](unsigned){return std::array<int,2>{111,0};};
    changeFieldActorAppearance(actors,r,0,0,{8,0,0,0,0},services);check(loads==2&&resets==1&&binds==1&&r.characters()[first].owners==1&&!(a[A::flags]&0x8000),"No-mask refresh must reuse texture but reset/bind and clear matching override");
    changeFieldActorAppearance(actors,r,3,15,{8,9,0,0,0},services);check(loads==2&&a[A::image]==second&&r.characters()[second].owners==2&&r.characters()[first].image==-1,"Actor copy must share the actual image registry and release its last old owner");
    check(a[A::anime]==7&&a[A::look]==2&&a[A::facing]==3&&(a[A::flags]&0x8000),"Selected sequence changes logical look while preserving the command owner's physical facing");
    check(r.palette.targets.actors[1].imageInfo==second&&r.palette.controllers.texture(44+second).valid,"Palette and texture must use the shared registry owner");
    changeFieldActorAppearance(actors,r,0,6,{8,0,113,2,0},services);check(loads==3&&r.characters()[second].owners==1&&r.characters()[a[A::image]].image==113,"Cold replacement must transfer just the target's ownership");
    const auto before=a.words;const auto count=resets;failLoad=true;rejects([&]{changeFieldActorAppearance(actors,r,0,6,{8,0,114,2,0},services);});check(a.words==before&&resets==count,"Asset failure must retain the existing resource-owner guard before reset");failLoad=false;
    rejects([&]{changeFieldActorAppearance(actors,r,0,15,{404,0,1,0,0},services);});rejects([&]{changeFieldActorAppearance(actors,r,3,15,{8,404,0,0,0},services);});
    rejects([&]{changeFieldActorAppearance(actors,r,1,15,{8,0,0,0,0},services);});rejects([&]{changeFieldActorAppearance(actors,r,0,15,{8,1,-1,0,0},services);});
    auto absent=services;absent.bindAnimation={};rejects([&]{changeFieldActorAppearance(actors,r,0,0,{8,0,0,0,0},absent);});check(resets==count,"Missing service must not partially execute a reset");
    FieldBanks banks(0);FieldSceneServices scene(constants());scene.actorAppearance=[](const auto&){throw Unsupported("Deliberate missing animation owner");};FieldEventLoop loop({event({0x5a,0,8,0,8,9,111,0,2})});
    rejects([&]{loop.tick(banks,{},scene);});rejects([&]{loop.tick(banks,{},scene);});check(loop.trace().back().block==0,"Throwing owner must not acknowledge the original packet");
    std::cout<<"Actual resource reuse/share/cold replacement/palette lifetime and explicit unowned-service boundaries pass\n";
}
}
int main(int argc,char** argv){try{check(argc==2,"Expected original appearance fixture");arm(argv[1]);resourcesAndBoundaries();return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
