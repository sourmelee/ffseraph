#include "field_runtime.h"
#include "story_save.h"
#include <fstream>
#include <iostream>

using namespace seraph;
namespace {
void require(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
void applyFlags(FieldSceneServices& scene,const std::string& op){
    require(op.size()==10,"Expected a five-byte app-flags packet");
    FieldCommand command{0,{}};
    for(unsigned i=0;i<op.size();i+=2)command.bytes.push_back(std::uint8_t(std::stoul(op.substr(i,2),nullptr,16)));
    FieldEvent e{0,{},{std::move(command)}};e.header[1]=1;
    FieldBanks banks(0);FieldMachine vm({e},1);
    require(vm.step(banks)==FieldOutcome::service&&vm.service()->opcode==0x70&&scene.apply(*vm.service()),
        "App-flags packet needs its field scene owner");
}
void menuGate(const std::filesystem::path& root,const std::filesystem::path& checkpoint){
    const auto layout=[](FieldStoryRuntime& r){r.setFieldTextLayout([](const auto& text){return int(text.size())*10;});};
    auto r=loadNativeSave(readNativeSave(checkpoint),root,layout,storyReplayDataFingerprint(root));
    for(unsigned i=0;i<60&&!r->canOpenFieldMenu();++i)applyStoryInput(*r,{});
    require(r->canOpenFieldMenu(),"Expected a controllable field from the copied checkpoint");
    const auto before=storyStateFingerprint(*r);
    applyFlags(r->scene,"7000000001");
    require(!r->canOpenFieldMenu()&&storyStateFingerprint(*r)!=before,"Bit zero gates menu access and participates in exact replay");
    applyFlags(r->scene,"7000010001");
    require(r->canOpenFieldMenu()&&storyStateFingerprint(*r)==before,"Re-enabling the menu must restore the exact previous state");
}
}
int main(int argc,char** argv){try{
    require(argc==2||argc==4,"Expected an ARM fixture and optional assets plus checkpoint");
    std::ifstream in(argv[1]);std::string line;
    require(bool(std::getline(in,line))&&line.find("aa99b35a7db6dbf58bd8cf0077a6282c2fb7a79b60df53a5b133ce3a2a0e5227")!=std::string::npos,
        "Expected pinned FFOracle vectors");
    require(bool(std::getline(in,line))&&line.find("4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e")!=std::string::npos,
        "Expected original Android ARM provenance");
    const Bytes constants{std::vector<std::uint8_t>(12)};
    FieldSceneServices scene(constants);
    require(scene.appFlags==UINT32_MAX,"Original app flags initialize to all ones");
    unsigned count=0;std::string op;
    while(in>>op){std::uint32_t before,expected;require(bool(in>>std::hex>>before>>expected),"Truncated app-flag vector");
        scene.appFlags=before;applyFlags(scene,op);require(scene.appFlags==expected,"SetAppFlags differs from original ARM");++count;}
    require(count==12,"Incomplete ARM app-flag vector projection");
    if(argc==4)menuGate(argv[2],argv[3]);
    std::cout<<count<<" original ARM SetAppFlags cases match\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
