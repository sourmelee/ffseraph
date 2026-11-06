#include "field_message_replay.h"
#include <fstream>
#include <iostream>
#include <sstream>
using namespace seraph;
using message_test::require;
namespace {
FieldEvent event(std::vector<std::uint8_t> op) {FieldEvent e{};e.header[1]=10;e.header[7]=1;e.header[8]=4;e.commands={{100,std::move(op)},{200,{0x57}}};return e;}
int soundArm(const std::filesystem::path& path) {
    std::ifstream file(path);std::string line;std::getline(file,line);require(line=="SERAPH_SOUND_EFFECT_ARM_V1","sound fixture version");int count=0;
    while(std::getline(file,line)) if(!line.empty()) {
        std::istringstream row(line);int code,mask,operand,value,id,kind,pending,reused;row>>code>>mask>>operand>>value>>id>>kind>>pending>>reused;require(bool(row),"sound fixture truncation");
        FieldBanks banks(0);banks.setVariable(2,mask?operand:0,value);Bytes c{std::vector<std::uint8_t>(512)};FieldSceneServices scene(c);
        scene.currentMapBgm=7;scene.soundReservation=FieldSoundReservation{7,0,false,false};const auto u=std::uint32_t(operand);
        FieldMachine vm({event({std::uint8_t(code),std::uint8_t(mask),std::uint8_t(u>>8),std::uint8_t(u)})},10);
        require(vm.step(banks)==FieldOutcome::service && scene.apply(*vm.service()),"sound service missing");vm.completeService();
        const auto& out=*scene.soundEffectReservation;require(out.id==id && out.kind==kind && out.pending==bool(pending) && out.reused==bool(reused),"sound reservation differs from ARM");
        require(scene.currentMapBgm==7 && scene.soundReservation->id==7 && vm.location().block==1 && !vm.waiting(),"SE changed BGM or script wait");++count;
    }
    require(count==128,"sound ARM inventory");return count;
}
int setup(const std::filesystem::path& path) {
    std::ifstream file(path);std::string line;std::getline(file,line);require(line=="SERAPH_MESSAGE_SETUP_ARM_V1","message setup version");int count=0;
    while(std::getline(file,line)) if(!line.empty()) {
        std::istringstream row(line);int def,n,lines,close,style,align,flags,defaults,show;row>>def>>n>>lines>>close>>style>>align>>flags>>defaults>>show;
        std::array<int,12> expected;for(auto& v:expected) row>>v;require(bool(row),"setup fixture truncated");Bytes c{std::vector<std::uint8_t>(512)};c.data[0x6e]=std::uint8_t(def);c.data[0x70]=std::uint8_t(n);
        FieldMessage m;for(int i=0;i<lines;++i) m.lines.push_back("line"+std::to_string(i));const auto text=m.lines;
        m.words.fill(27);m.speaker="old";m.set(text,"speaker",close,style,unsigned(align),flags,defaults!=0,false,show,c);
        const auto& w=m.words;const std::array<int,12> out{w[0],w[1],w[2],w[3],int(m.alignment),w[4],w[5],w[6],w[7],w[8],m.nameShown,w[9]};
        require(out==expected && m.lines==text && m.speaker=="speaker","fresh SetMessage differs from ARM/retains old line owner");++count;
    }
    require(count==64,"message setup inventory");return count;
}
int projections(const std::filesystem::path& flow,const std::filesystem::path& dialog) {
    const auto flowData=oracle::load(flow),dialogData=oracle::load(dialog);
    int count=0;for(const auto& v:flowData.at("document").at("vectors").array) {
        const auto& s=v.at("state");auto op=message_test::unhex(s.at("op").string());if(op[0]!=0x36 && op[0]!=0x38) continue;
        FieldBanks banks(0);const auto& bank=s.at("bank2").array;for(std::size_t i=0;i<bank.size();++i) banks.setVariable(2,int(i),message_test::word(bank[i].number()));
        FieldMachine vm({event(op)},10);require(vm.step(banks)==FieldOutcome::service,"portable SE decode");Bytes c{std::vector<std::uint8_t>(512)};FieldSceneServices scene(c);require(scene.apply(*vm.service()),"portable SE ownership");
        const auto& hooks=v.at("expect").at("hooks").array;require(hooks.size()==1 && hooks[0].at(0).string()=="SoundCtrlClass::ReserveSE" && scene.soundEffectReservation->id==message_test::word(hooks[0].at(1).number()),"portable sound hook mismatch");vm.completeService();++count;
    }
    require(count==42,"SE portable projection inventory");int messages=0,waits=0;
    for(const auto& v:dialogData.at("document").at("vectors").array) {
        const auto& s=v.at("state");auto op=message_test::unhex(s.at("op").string());
        if(op[0]==0x78) {
            const auto& frame=v.at("expect").at("frame").array;
            const bool active=s.at("active").number()!=0;
            for(const bool parallel:{false,true}) {
                FieldBanks banks(0);FieldMachine vm({event(op)},10);
                require(vm.step(banks)==FieldOutcome::service,"portable WaitMessage decode");
                FieldMessage message;message.words[FieldMessage::mode]=active?3:4;
                FieldEventMode mode{0x20000,0x20000};
                vm.applyMessageWaitService(message,&mode,7,parallel);
                require(vm.location().block==1&&vm.waiting()==active,"WaitMessage advanced or waited at the wrong boundary");
                if(active) {
                    const auto kind=frame.at(12).integer,requested=frame.at(15).integer;
                    const bool changesMode=!parallel||frame.at(16).integer==1;
                    require(mode.next==(changesMode?requested:0x20000)&&mode.nextParameter==(changesMode?7:0),
                        "WaitMessage mode/root projection differs from ARM");
                    const int trigger=kind==8?9:0x22;
                    std::vector<FieldTrigger> queue{{kind==8?0x22:9,0}};
                    require(vm.messageWaitTrigger()==trigger&&vm.tickWait(nullptr,&queue),"Wrong trigger satisfied WaitMessage");
                    queue.push_back({trigger,0});
                    require(!vm.tickWait(nullptr,&queue),"Original trigger did not release WaitMessage");
                }else require(mode.next==0x20000,"Inactive message requested a scene change");
            }
            ++waits;continue;
        }
        if(op[0]!=0) continue;
        FieldBanks banks(0);FieldMachine vm({event(op)},10);require(vm.step(banks)==FieldOutcome::service,"portable message decode");
        const auto& hooks=v.at("expect").at("hooks").array;require(hooks.size()==1 && hooks[0].at(0).string()=="FieldClass::SetMessage","portable message hook");
        for(unsigned i=0;i<9;++i) require(vm.service()->arguments[i]==message_test::word(hooks[0].at(i+1).number()),"portable SetMessage argument mismatch");
        require(vm.service()->arguments[9]==int((op[6]&64)!=0),"portable message wait bit");++messages;
    }
    require(messages==30&&waits==12,"dialog message projection inventory");return count+messages+waits;
}
void waitTiming() {
    Bytes c{std::vector<std::uint8_t>(512)};c.data[0x6c]=2;c.data[0x6d]=12;c.data[0x70]=3;FieldSceneServices scene(c);scene.messageConstants=&c;scene.eventMode=FieldEventMode{0x20000,0x20000};
    FieldEventLoop unowned({event({0,0,50,0,0,0,0x72,0})});FieldBanks banks(0);require(unowned.tick(banks,{},scene).service.has_value(),"missing text provider acknowledged message");
    scene.messageLayout=[](int bank,int id,int width) {require(bank==0 && id==50 && width==396,"live message lookup operands");return FieldMessageContent{{"one line"},""};};
    FieldEventLoop loop({event({0,0,50,0,0,0,0x72,0})});require(!loop.tick(banks,{},scene).service && loop.rootWaiting(0),"SetMessage wait protocol");
    scene.finishFrame();require(scene.message.words[FieldMessage::timer]==1,"SetMessage same-frame message tail");
    scene.messageInput.key=true;require(loop.tick(banks,{},scene).outcome==FieldOutcome::waiting,"message root resumed before close");scene.finishFrame();
    require(scene.message.words[FieldMessage::mode]==3 && scene.message.words[FieldMessage::next]==0,"message key close scheduling");
    scene.messageInput.key=false;require(loop.tick(banks,{},scene).outcome==FieldOutcome::waiting,"message completion visible too early");scene.finishFrame();
    require(scene.nextFrameTriggers.size()==1 && scene.nextFrameTriggers[0].type==9,"message close producer");
    require(loop.tick(banks,{},scene).outcome==FieldOutcome::running && !loop.rootWaiting(0),"message wait did not resume next pass");
    FieldMessage m;const auto before=m;bool refused=false;try {m.set({"new"},"",0,0,17,6,true,true,0,c);} catch(const Unsupported&) {refused=true;}
    require(refused && m.words==before.words && m.lines==before.lines,"unverified append mutated message");
}
}
int main(int argc,char** argv) {
    int pass=0,fail=0;try {
        require(argc==6,"Expected message/flow/dialog transports and sound/setup ARM fixtures");
        pass+=message_test::replay(oracle::load(argv[1]).at("document"));pass+=projections(argv[2],argv[3]);
        pass+=soundArm(argv[4]);pass+=setup(argv[5]);waitTiming();++pass;
    } catch(const std::exception& e) {++fail;std::cout<<"FAIL "<<e.what()<<'\n';}
    std::cout<<pass<<" message/sound checks, "<<fail<<" failures (300 MoveMessage vectors; 84 operand/wait projections)\n";return fail?1:0;
}
