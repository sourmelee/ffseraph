#include "field_screen_replay.h"
#include "field_actors.h"
#include "field_story.h"
#include <iostream>
#include <fstream>
#include <random>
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
void liveRandomStream(const std::filesystem::path& root) {
    constexpr unsigned seed=731;
    FieldStoryRuntime runtime(root,seed);
    const auto draws=runtime.randomDraws;
    std::mt19937 expected(seed);
    expected.discard(draws);
    const auto rand=[&](int bound){return int(expected()&0x7fffffffU)%bound;};
    auto& shake=runtime.work.shake;
    auto& triggers=runtime.scene.nextFrameTriggers;
    fieldSetShake(shake,{1,3,2,7,1,5,1,1,1,0},nullptr);
    for(unsigned frame=0;frame<3;++frame) {
        const int x=(rand(15)-7)/2,y=(rand(11)-5)/2;
        runtime.scene.finishFrame(false);
        screen_test::require(runtime.randomDraws==draws+2*(frame+1),"Live shake consumes two shared RNG words per frame");
        if(frame<2)screen_test::require(shake[6]==x&&shake[7]==y,"Live shake stores exact shared-stream offsets");
    }
    screen_test::require(shake[0]==-1&&triggers.size()==1&&triggers.front().type==0xf,"Live shake clears and emits one completion trigger");
    screen_test::require(runtime.banks.randomReference(37)==rand(37),"Field script RNG continues after shake");
    screen_test::require(runtime.battlePersistent.random.rand(11)==rand(11)&&runtime.randomDraws==draws+8,
        "Battle RNG continues the same stream after the field script");
}
}
int main(int argc,char** argv) {int pass=0,fail=0;try {screen_test::require(argc==4,"Expected frozen screen transport, shake setup fixture and retail assets");pass=screen_test::replay(oracle::load(argv[1]).at("document"));pass+=setup(argv[2]);boundaries();++pass;liveRandomStream(argv[3]);++pass;}catch(const std::exception& e) {++fail;std::cout<<"FAIL "<<e.what()<<'\n';}std::cout<<pass<<" screen checks, "<<fail<<" failures\n";return fail?1:0;}
