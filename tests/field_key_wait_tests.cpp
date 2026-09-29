#include "field_runtime.h"
#include <fstream>
#include <iostream>
#include <sstream>
using namespace seraph;
namespace {
FieldEvent script(std::uint32_t p) {FieldEvent e{};e.commands={{0,{0x67,std::uint8_t(p>>24),std::uint8_t(p>>16),std::uint8_t(p>>8),std::uint8_t(p)}},{5,{0x57}}};return e;}
void require(bool ok,const char* text) {if(!ok) throw std::runtime_error(text);}
std::vector<FieldTrigger> queue(std::istream& in) {int n;in>>n;std::vector<FieldTrigger> out;for(int i=0;i<n;++i) {int t,p;in>>t>>p;out.push_back({t,p});}return out;}
void vector(const std::string& line) {
    std::istringstream in(line);char kind;std::uint32_t packed;in>>kind>>packed;
    FieldMachine vm({script(packed)},0);FieldBanks banks(0);banks.setVariable(0,3,77);
    require(vm.step(banks)==FieldOutcome::service,"opcode67 must request keyboard service");FieldEventMode mode{0x20000,0x20000};
    vm.applyKeyService(mode,5,false);
    if(kind=='P') {
        std::uint32_t flag,type,param,request,next,force;in>>flag>>type>>param>>request>>next>>force;
        require(flag==1 && type==2 && vm.keyWait()==param && request==1 && std::uint32_t(mode.next)==next && force==0 && mode.nextParameter==5,"original opcode67 packet/transition mismatch");
    } else {
        std::uint32_t keys;in>>keys;auto input=queue(in);
        int ret,type;std::uint32_t parameter,value,keysAfter;in>>ret>>type>>parameter>>value>>keysAfter;auto after=queue(in);
        const bool waiting=vm.tickWait(nullptr,&input,&banks,&keys);
        require(waiting==bool(ret) && (vm.keyWait() ? 2 : 0)==type && vm.keyWait().value_or(0)==parameter,"original wait state mismatch");
        require(std::uint32_t(banks.variable(0,3))==value && keys==keysAfter,"original variable/keyboard word mismatch");
        require(input.size()==after.size(),"original queue length mismatch");
        for(std::size_t i=0;i<input.size();++i) require(input[i].type==after[i].type && input[i].parameter==after[i].parameter,"original queue contents mismatch");
    }
    require(bool(in),"truncated key wait fixture");
}
void boundary(int index) {
    FieldBanks banks(0);FieldMachine vm({script(0x31f)},0);vm.step(banks);FieldEventMode mode{0x20000,0x20000};
    if(index==0) {bool threw=false;try{vm.completeService();}catch(const Unsupported&){threw=true;}require(threw && vm.location().block==0,"generic acknowledgement skipped key wait");}
    if(index==1) {mode.current=0x10000;bool threw=false;try{vm.applyKeyService(mode,0,false);}catch(const Unsupported&){threw=true;}require(threw && vm.service() && !vm.keyWait() && vm.location().block==0,"unsupported scene transition mutated continuation");}
    if(index==2) {vm.applyKeyService(mode,0,true);require(mode.next==0x20000 && vm.waiting(),"parallel key wait requested synchronous mode");}
    if(index==3) {vm.applyKeyService(mode,0,false);std::vector<FieldTrigger> t;std::uint32_t keys=0x100000;require(!vm.tickWait(nullptr,&t,&banks,&keys) && vm.step(banks)==FieldOutcome::finished && banks.variable(0,3)==16,"key wait did not resume its next command");}
}
}
int main(int argc,char** argv) {
    int pass=0,fail=0;
    try {
        if(argc!=2) throw std::runtime_error("Expected key wait fixture");std::ifstream file(argv[1]);std::string line;std::getline(file,line);
        require(line=="SERAPH_KEY_WAIT_ARM_V1","key wait fixture version");int count=0;
        while(std::getline(file,line)) if(!line.empty()) {try{vector(line);++pass;}catch(const std::exception& e){++fail;std::cout<<"FAIL ARM["<<count<<"] "<<e.what()<<'\n';}++count;}
        require(count==576,"key wait fixture inventory changed");
        for(int i=0;i<4;++i) {try{boundary(i);++pass;}catch(const std::exception& e){++fail;std::cout<<"FAIL boundary["<<i<<"] "<<e.what()<<'\n';}}
    }catch(const std::exception& e){++fail;std::cout<<"ERROR "<<e.what()<<'\n';}
    std::cout<<pass<<" key wait checks, "<<fail<<" failures\n";return fail ? 1 : 0;
}
