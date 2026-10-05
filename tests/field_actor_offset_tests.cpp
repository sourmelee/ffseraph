#include "field_actors.h"
#include "field_runtime.h"
#include <fstream>
#include <iostream>
#include <sstream>
using namespace seraph;
namespace {
using A=FieldActor;
void require(bool ok,const char* msg) {if(!ok) throw std::runtime_error(msg);}
FieldEvent script(std::vector<std::uint8_t> packet) {FieldEvent e{};e.header[1]=250;e.header[7]=1;e.header[8]=4;e.commands={{10,std::move(packet)}};return e;}
void boundaryCases() {
    FieldBanks banks(0);Bytes c;c.data.resize(256);FieldResources resources([](const auto&,int,int){return FieldImage{};});FieldActors actors(c,resources,{});
    for(auto opcode:{0x22,0x23}) {
        const std::vector<std::uint8_t> packet{std::uint8_t(opcode),19,0x80,0};
        for(std::size_t size=1;size<packet.size();++size) {FieldMachine vm({script({packet.begin(),packet.begin()+std::ptrdiff_t(size)})},250);bool stopped=false;
            try {vm.step(banks);} catch(const std::exception&) {stopped=true;}require(stopped && vm.location().block==0 && !vm.service(),"Truncated offset advanced PC");}
        FieldMachine vm({script(packet)},250);require(vm.step(banks)==FieldOutcome::service && vm.service()->arguments==std::vector<std::int32_t>{19,-32768},"Signed offset decode");
        bool stopped=false;try {vm.completeService();} catch(const Unsupported&) {stopped=true;}require(stopped && vm.location().block==0,"Offset acknowledged without actor owner");
        const auto before=actors.slots();vm.applyOffsetService(actors);require(vm.location().block==1,"Missing offset actor did not return");
        for(unsigned i=0;i<64;++i) require(actors.at(i).words==before[i].words,"Missing offset target changed actors");
    }
}
}
int main(int argc,char** argv) {
    int pass=0,fail=0;
    try {
        require(argc==2,"Expected actor offset fixture");std::ifstream file(argv[1]);std::string line;std::getline(file,line);require(line=="SERAPH_ACTOR_OFFSET_ARM_V1","Offset fixture version");int count=0;
        while(std::getline(file,line)) if(!line.empty()) {
            try {
                std::istringstream in(line);int opcode,target,slot,offset,clamp,follow,fx,fy,cx,cy;in>>opcode>>target>>slot>>offset>>clamp>>follow>>fx>>fy;A a,expected;
                for(auto& w:a.words) in>>w;for(auto& w:expected.words) in>>w;in>>cx>>cy;require(bool(in),"Truncated offset fixture");
                Bytes c;c.data.resize(256);FieldResources resources([](const auto&,int,int){return FieldImage{};});FieldActors actors(c,resources,{});
                for(unsigned i=0;i<64;++i) actors.at(i)[A::id]=1000+int(i);actors.at(std::size_t(slot))=a;if(slot!=63) actors.at(63)[A::id]=target;
                const auto before=actors.slots();FieldBanks banks(0);FieldMachine vm({script({std::uint8_t(opcode),std::uint8_t(target),std::uint8_t(unsigned(offset)>>8),std::uint8_t(offset)})},250);
                require(vm.step(banks)==FieldOutcome::service,"Offset packet was not retained");vm.applyOffsetService(actors);
                require(vm.location().block==1 && !vm.waiting(),"Offset PC/wait protocol");require(actors.at(std::size_t(slot)).words==expected.words,"Native offset differs from ARM");
                for(unsigned i=0;i<64;++i) if(i!=unsigned(slot)) require(actors.at(i).words==before[i].words,"Offset changed another actor");
                require(fieldCameraPosition(155,640,expected[A::pixelX],expected[A::offsetX],unsigned(fx),clamp!=0,follow!=0)==cx && fieldCameraPosition(142,384,expected[A::pixelY],expected[A::offsetY],unsigned(fy),clamp!=0,follow!=0)==cy,"Offset camera differs from ARM");++pass;
            } catch(const std::exception& e) {++fail;std::cout<<"FAIL offset "<<count<<": "<<e.what()<<'\n';}++count;
        }
        require(count==128,"Offset fixture inventory");boundaryCases();++pass;
    } catch(const std::exception& e) {++fail;std::cout<<"FAIL "<<e.what()<<'\n';}
    std::cout<<pass<<" actor-offset cases, "<<fail<<" failures\n";return fail?1:0;
}
