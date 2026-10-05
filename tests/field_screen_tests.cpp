#include "field_screen_replay.h"
#include "field_actors.h"
#include <iostream>
#include <fstream>
#include <sstream>
using namespace seraph;
namespace {
int setup(const std::filesystem::path& path) {
    std::ifstream file(path);std::string line;std::getline(file,line);screen_test::require(line=="SERAPH_FIELD_SHAKE_ARM_V1","Shake setup fixture version");int count=0;
    while(std::getline(file,line)) if(!line.empty()) {
        std::istringstream in(line);std::string hex;in>>hex;std::vector<std::uint8_t> packet;for(std::size_t i=0;i<hex.size();i+=2) packet.push_back(std::uint8_t(std::stoul(hex.substr(i,2),nullptr,16)));
        std::array<int,16> work,expected;for(auto& n:work) in>>n;for(auto& n:expected) in>>n;int wait;in>>wait;screen_test::require(bool(in),"Truncated shake setup fixture");
        Bytes c;c.data.resize(512);FieldResources resources([](const auto&,int,int){return FieldImage{};});FieldActors actors(c,resources,{});
        for(unsigned i=0;i<64;++i) {actors.at(i)[FieldActor::id]=1000+int(i);actors.at(i)[FieldActor::slot]=int(i);}
        actors.at(0)[FieldActor::id]=0;actors.at(17)[FieldActor::id]=6;actors.at(31)[FieldActor::id]=125;actors.at(32)[FieldActor::id]=255;actors.at(63)[FieldActor::id]=6;
        const auto before=actors.slots();FieldBanks banks(0);FieldEvent e{};e.header[1]=9;e.commands={{17,packet}};FieldMachine vm({e},9);
        screen_test::require(vm.step(banks)==FieldOutcome::service,"Shake setup request");vm.applyShakeService(work,&actors);
        screen_test::require(work==expected && vm.waiting()==bool(wait) && vm.location().block==1,"Native shake setup differs from ARM");
        for(unsigned i=0;i<64;++i) screen_test::require(actors.at(i).words==before[i].words,"Shake target selection changed actors");++count;
    }
    screen_test::require(count==64,"Shake setup ARM inventory");return count;
}
void boundaries() {
    FieldBanks banks(0);FieldEvent e{};e.header[1]=9;e.commands={{17,{0x2c,1,0,0,1,4,0,6,0,0,2,1,7,0}},{31,{0xff}}};
    FieldMachine vm({e},9);screen_test::require(vm.step(banks)==FieldOutcome::service,"Shake service not retained");bool stopped=false;
    try {vm.completeService();} catch(const Unsupported&) {stopped=true;}screen_test::require(stopped && vm.location().block==0,"Unowned shake advanced PC");
    std::array<int,16> w{};vm.applyShakeService(w,nullptr);screen_test::require(vm.waiting() && vm.location().block==1 && w[12]==1,"Shake wait setup");
    std::vector<FieldTrigger> triggers;fieldMoveShake(w,triggers);screen_test::require(triggers.empty() && vm.tickWait(nullptr,&triggers),"Shake trigger came one frame early");
    fieldMoveShake(w,triggers);screen_test::require(triggers.size()==1 && triggers[0].type==15 && !vm.tickWait(nullptr,&triggers) && triggers.size()==1,"Shake wait/completion consumes trigger or timing wrong");
    auto steady=e;steady.commands.resize(1);steady.commands[0].bytes[4]=0;FieldMachine perpetual({steady},9);perpetual.step(banks);perpetual.applyShakeService(w,nullptr);screen_test::require(!perpetual.waiting() && w[12]==0,"Zero-duration steady shake incorrectly waits");
    w[1]=1;const auto before=w;stopped=false;try {fieldMoveShake(w,triggers);} catch(const Unsupported&) {stopped=true;}screen_test::require(stopped && w==before,"Unowned presentation helper changed shake before refusal");
    for(std::size_t n=1;n<14;++n) {auto shortEvent=e;shortEvent.commands[0].bytes.resize(n);FieldMachine shortVm({shortEvent},9);stopped=false;try {shortVm.step(banks);} catch(const std::exception&) {stopped=true;}screen_test::require(stopped && shortVm.location().block==0 && !shortVm.service(),"Truncated shake advanced PC");}
}
}
int main(int argc,char** argv) {int pass=0,fail=0;try {screen_test::require(argc==3,"Expected frozen screen transport and shake setup fixture");pass=screen_test::replay(oracle::load(argv[1]).at("document"));pass+=setup(argv[2]);boundaries();++pass;}catch(const std::exception& e) {++fail;std::cout<<"FAIL "<<e.what()<<'\n';}std::cout<<pass<<" screen checks, "<<fail<<" failures\n";return fail?1:0;}
