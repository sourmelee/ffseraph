#include "field_runtime.h"
#include <fstream>
#include <iostream>
#include <sstream>
using namespace seraph;
namespace {
void require(bool ok,const char* text) {if(!ok) throw std::runtime_error(text);}
FieldEvent script(int id=0) {FieldEvent e{};e.header[1]=std::uint8_t(id);e.header[7]=1;e.header[8]=4;e.commands={{0,{0x41,0,0,101,0,0,0,1,0,1,0,0}},{12,{0x6b,2,1,0,15,0,0,0,99}},{21,{0x57}}};return e;}
void replay(const std::string& line) {
    std::istringstream in(line);int mask,source,pending;in>>mask>>source>>pending;
    auto e=script();e.commands[0].bytes={0x41,std::uint8_t(mask)};
    for(int j=0;j<5;++j) {int x;in>>x;e.commands[0].bytes.push_back(std::uint8_t(unsigned(x)>>8));e.commands[0].bytes.push_back(std::uint8_t(x));}
    FieldBanks banks(0);for(int j=0;j<16;++j){std::int32_t x;in>>x;banks.setVariable(2,j,x);}
    std::array<std::int32_t,6> expected;for(auto& x:expected) in>>x;int next,param,s,p;in>>next>>param>>s>>p;require(bool(in),"truncated map fixture");
    FieldMachine vm({e},0);vm.step(banks);FieldMapChange state{true,bool(source),bool(pending)};FieldEventMode mode{0x20100,0x20100,0,7};vm.applyMapChangeService(state,mode);
    require(state.load==expected && mode.next==next && mode.nextParameter==param && state.continueSource==bool(s) && state.continuePending==bool(p),"original map-change state");
    require(mode.current==0x20100 && vm.location().block==1 && !vm.service(),"request prematurely changed current mode or retained old PC");
}
void boundary(int n) {
    FieldBanks banks(0);FieldMachine vm({script()},0);vm.step(banks);FieldMapChange change{true};FieldEventMode mode{0x20100,0x20100,0,7};
    if(n==0) {bool refused=false;try{vm.completeService();}catch(const Unsupported&){refused=true;}require(refused && vm.service() && vm.location().block==0,"generic acknowledgement skipped transition");}
    if(n==1 || n==2) {
        if(n==1) change.inFieldGameMode=false;else change.load=std::array<std::int32_t,6>{8,0,0,0,0,0};
        auto old=change.load;bool refused=false;try{vm.applyMapChangeService(change,mode);}catch(const Unsupported&){refused=true;}
        require(refused && change.load==old && mode.next==0x20100 && mode.nextParameter==7 && vm.location().block==0,"unsupported map context mutated state");
    }
    if(n==3 || n==4) {
        Bytes constants;constants.data.resize(12);FieldSceneServices scene(constants);scene.eventMode=mode;
        auto parallel=script(1);parallel.header[8]=5;parallel.commands.erase(parallel.commands.begin());
        FieldEventLoop loop({script(),parallel});
        require(loop.tick(banks,{},scene).service.has_value(),"missing map owner was bypassed");scene.mapChange=change;
        require(loop.tick(banks,{},scene).outcome==FieldOutcome::transition && banks.variable(2,15)==0 && loop.trace().size()==1,"map request ran later synchronous/parallel instructions");
        if(n==4) {scene.nextFrameTriggers={{99,7}};bool refused=false;try{loop.tick(banks,{},scene);}catch(const Unsupported&){refused=true;}
            require(refused && scene.eventMode->current==0x20100 && scene.nextFrameTriggers.size()==1 && banks.variable(2,15)==0,"new frame mutated old scene before teardown ownership");}
    }
}
}
int main(int argc,char** argv) {
    int pass=0,fail=0;
    try {if(argc!=2) throw std::runtime_error("Expected map-change fixture");std::ifstream file(argv[1]);std::string line;std::getline(file,line);require(line=="SERAPH_MAP_CHANGE_ARM_V1","fixture version");int count=0;
        while(std::getline(file,line)) if(!line.empty()){try{replay(line);++pass;}catch(const std::exception& e){++fail;std::cout<<"FAIL ARM["<<count<<"] "<<e.what()<<'\n';}++count;}
        require(count==256,"map fixture inventory");for(int i=0;i<5;++i){try{boundary(i);++pass;}catch(const std::exception& e){++fail;std::cout<<"FAIL boundary["<<i<<"] "<<e.what()<<'\n';}}
    }catch(const std::exception& e){++fail;std::cout<<"ERROR "<<e.what()<<'\n';}
    std::cout<<pass<<" map-change checks, "<<fail<<" failures\n";return fail ? 1 : 0;
}
