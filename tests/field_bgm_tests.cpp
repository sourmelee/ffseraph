#include "field_runtime.h"
#include <fstream>
#include <iostream>
#include <sstream>
using namespace seraph;
namespace {
void require(bool ok,const char* text) {if(!ok) throw std::runtime_error(text);}
FieldEvent script(int mode,int wait,int ticks) {FieldEvent e{};e.commands={{0,{0x34,std::uint8_t(mode),std::uint8_t(wait),std::uint8_t(unsigned(ticks)>>8),std::uint8_t(ticks)}},{5,{0x57}}};return e;}
std::vector<FieldTrigger> queue(std::istream& in) {int n;in>>n;std::vector<FieldTrigger> out;for(int i=0;i<n;++i){int t,p;in>>t>>p;out.push_back({t,p});}return out;}
void replay(const std::string& line) {
    std::istringstream in(line);char kind;in>>kind;FieldBanks banks(0);
    if(kind=='P') {
        int mode,enabled,ticks,prior,m,e,d,flag,type,param;in>>mode>>enabled>>ticks>>prior>>m>>e>>d>>flag>>type>>param;
        FieldMachine vm({script(mode,enabled,ticks)},0);FieldBgmFade fade{91,33,prior};
        require(vm.step(banks)==FieldOutcome::service,"missing fade service");vm.applyBgmFadeService(fade);
        require(fade.mode==m && fade.elapsed==e && fade.duration==d,"original BGMFadeSet state");
        require(vm.waiting()==bool(flag) && (vm.bgmWait() ? 11 : 0)==type && vm.bgmWait().value_or(0)==param,"original optional wait11");
        require(vm.location().block==1 && !vm.service(),"fade scheduling did not advance PC");
    } else if(kind=='S') {
        int playing,restart,mode,id,flag,map;in>>playing>>restart>>mode>>id>>flag>>map;
        Bytes constants;constants.data.resize(12);FieldSceneServices scene(constants);scene.playingBgm=playing;scene.currentMapBgm=91;
        FieldEvent ev{};ev.commands={{0,{0x37}},{1,{0x57}}};FieldMachine vm({ev},0);vm.step(banks);
        require(scene.apply(*vm.service()),"stop reservation not serviced");vm.completeService();
        const auto& r=*scene.soundReservation;
        require(r.id==id && r.mode==mode && r.sourceFlag1c==bool(flag) && r.restart==bool(restart) && scene.currentMapBgm==map && scene.playingBgm==playing,"original stop reservation/state");
    } else {
        int ticks;in>>ticks;auto q=queue(in);int ret,type,param;in>>ret>>type>>param;auto after=queue(in);
        FieldMachine vm({script(0,1,ticks)},0);FieldBgmFade fade;vm.step(banks);vm.applyBgmFadeService(fade);
        const bool waiting=vm.tickWait(nullptr,&q);
        require(waiting==bool(ret) && (vm.bgmWait() ? 11 : 0)==type && vm.bgmWait().value_or(0)==param,"original wait11 result");
        require(q.size()==after.size(),"wait11 queue length");for(std::size_t i=0;i<q.size();++i) require(q[i].type==after[i].type && q[i].parameter==after[i].parameter,"wait11 queue content");
    }
    require(bool(in),"truncated fixture");
}
void boundary(int n) {
    FieldBanks banks(0);Bytes constants;constants.data.resize(12);FieldSceneServices scene(constants);
    if(n==0) {FieldMachine vm({script(0,0,24)},0);vm.step(banks);bool refused=false;try{vm.completeService();}catch(const Unsupported&){refused=true;}require(refused && vm.location().block==0 && vm.service(),"generic fade acknowledgement advanced");}
    if(n==1) {auto e=script(0,0,24);e.header[7]=1;e.header[8]=4;FieldEventLoop loop({e});require(loop.tick(banks,{},scene).service.has_value(),"missing sound provider bypassed");scene.bgmFade.emplace();require(loop.tick(banks,{},scene).outcome==FieldOutcome::running && scene.bgmFade->duration==24,"nonblocking fade failed to continue same pass");}
    if(n==2) {FieldMachine vm({script(0,1,1)},0);FieldBgmFade fade;vm.step(banks);vm.applyBgmFadeService(fade);std::vector<FieldTrigger> q(32,{99,0});require(vm.tickWait(nullptr,&q) && vm.bgmWait()==0,"queue overflow did not retain wait");q.clear();require(!vm.tickWait(nullptr,&q) && vm.step(banks)==FieldOutcome::finished,"expired wait did not retry completion next pass");}
    if(n==3) {scene.apply({{0,0,0},0x37,{}});require(scene.currentMapBgm==0 && !scene.playingBgm && !scene.soundReservation->restart,"stop invented unknown playback state");}
}
}
int main(int argc,char** argv) {
    int pass=0,fail=0;
    try {if(argc!=2) throw std::runtime_error("Expected BGM fixture");std::ifstream file(argv[1]);std::string line;std::getline(file,line);require(line=="SERAPH_BGM_ARM_V1","fixture version");int count=0;
        while(std::getline(file,line)) if(!line.empty()){try{replay(line);++pass;}catch(const std::exception& e){++fail;std::cout<<"FAIL ARM["<<count<<"] "<<e.what()<<'\n';}++count;}
        require(count==416,"BGM fixture inventory");for(int i=0;i<4;++i){try{boundary(i);++pass;}catch(const std::exception& e){++fail;std::cout<<"FAIL boundary["<<i<<"] "<<e.what()<<'\n';}}
    }catch(const std::exception& e){++fail;std::cout<<"ERROR "<<e.what()<<'\n';}
    std::cout<<pass<<" BGM checks, "<<fail<<" failures\n";return fail ? 1 : 0;
}
