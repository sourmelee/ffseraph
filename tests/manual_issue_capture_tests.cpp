#include "manual_issue_capture.h"
#include <algorithm>
#include <chrono>
#include <fstream>
#include <iostream>
#include <sstream>

using namespace seraph;
namespace {
void require(bool ok,const char* reason){if(!ok)throw std::runtime_error(reason);}
std::string read(const std::filesystem::path& path){const auto b=Bytes::load(path);return {b.data.begin(),b.data.end()};}
}
int main(int argc,char** argv){try{
    require(argc==2,"Expected an isolated build output directory");
    const auto dir=std::filesystem::path(argv[1])/("manual-issue-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    ManualIssueInputs input;
    for(unsigned frame=0;frame<300;++frame){
        StoryInput tick;tick.keys=0x80000;input.attempting(frame,tick);input.finished(false);
    }
    StoryInput name;name.kind=StoryInput::Kind::name;name.text="Sample";
    input.attempting(300,name);input.finished(true);
    input.attempting(301,StoryInput{});
    const auto failImage=[](const auto& path){
        std::ofstream png(path);png<<"partial PNG";png.close();throw std::runtime_error("test image failure");
    };
    const auto noImage=writeManualIssueBundle(dir,"test diagnostic",input,failImage);
    require(!noImage.screenshot&&!std::filesystem::exists(noImage.directory/"screen.png"),"Image failure left a partial screenshot");
    const auto text=read(noImage.directory/"diagnostic.txt");
    require(text.find("test image failure")!=std::string::npos&&text.find("test diagnostic")!=std::string::npos,
        "Image failure must retain the diagnostic and failure reason");
    const auto csv=read(noImage.directory/"recent-inputs.csv");
    require(std::count(csv.begin(),csv.end(),'\n')==241&&csv.find("\n62,0,0x80000,0,0,completed\n")!=std::string::npos&&
        csv.find("\n300,1,0x0,0,0,field service\n301,0,0x0,0,0,attempted\n")!=std::string::npos&&csv.find("Sample")==std::string::npos,
        "Input capture must keep the latest 240 outcomes in order and omit typed text");
    const auto next=writeManualIssueBundle(dir,"second report",input,{});
    require(next.directory!=noImage.directory&&read(noImage.directory/"recent-inputs.csv")==csv&&
        read(next.directory/"diagnostic.txt").find("No completed game frame")!=std::string::npos,"Reports must publish independently");
    for(const auto& entry:std::filesystem::directory_iterator(dir))require(entry.path().filename().string().find("issue-")==0,"An unpublished directory was exposed");
    std::cout<<"Manual issue capture: bounded inputs, omitted text, diagnostic-only fallback and independent bundles\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
