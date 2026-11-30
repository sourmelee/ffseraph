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
    int count=0,jingles=0;for(const auto& v:flowData.at("document").at("vectors").array) {
        const auto& s=v.at("state");auto op=message_test::unhex(s.at("op").string());if(op[0]!=0x36 && op[0]!=0x38 && op[0]!=0x75) continue;
        FieldBanks banks(0);const auto& bank=s.at("bank2").array;for(std::size_t i=0;i<bank.size();++i) banks.setVariable(2,int(i),message_test::word(bank[i].number()));
        FieldMachine vm({event(op)},10);require(vm.step(banks)==FieldOutcome::service,"portable SE decode");Bytes c{std::vector<std::uint8_t>(512)};FieldSceneServices scene(c);require(scene.apply(*vm.service()),"portable SE ownership");
        const auto& hooks=v.at("expect").at("hooks").array;require(hooks.size()==1,"portable sound hook count");
        const auto id=message_test::word(hooks[0].at(1).number());
        if(op[0]==0x75) {
            require(hooks[0].at(0).string()=="SoundCtrlClass::ReserveJINGLE"&&scene.soundReservation&&
                scene.soundReservation->id==id&&scene.soundReservation->mode==1&&scene.soundReservation->pending,"portable jingle reservation");++jingles;
        }else {
            require(hooks[0].at(0).string()=="SoundCtrlClass::ReserveSE"&&scene.soundEffectReservation->id==id,"portable sound hook mismatch");++count;
        }
        vm.completeService();
    }
    require(count==42&&jingles==17,"sound portable projection inventory");int messages=0,waits=0,choices=0,multiple=0;
    for(const auto& v:dialogData.at("document").at("vectors").array) {
        const auto& s=v.at("state");auto op=message_test::unhex(s.at("op").string());
        if(op[0]==0x3b) {
            const auto& expectation=v.at("expect");const auto& hooks=expectation.at("hooks").array;
            const auto& frame=expectation.at("frame").array;
            require(frame.at(12).integer==4&&frame.at(15).integer==0x20101&&frame.at(16).integer==1,"portable yes/no wait shape");
            FieldBanks banks(0);FieldMachine vm({event(op)},10);
            require(vm.step(banks)==FieldOutcome::service,"portable yes/no decode");
            const auto& call=hooks.at(0).array;const auto& info=hooks.at(1).array;
            FieldMessage message;FieldYesNo choice;Bytes constants{std::vector<std::uint8_t>(512)};constants.data[0x70]=3;
            int lookups=0;
            vm.applyYesNoService(message,choice,constants,[](const std::string& text){return int(text.size())*10;},
                [&](int bank,int id,int width) {
                    if(lookups++==0)require(bank==call.at(1).integer&&id==call.at(2).integer&&width==396,"portable yes/no prompt lookup");
                    else require(bank==1&&id==lookups-1&&width==-1,"localized yes/no label lookup");
                    return FieldMessageContent{{"Test"},{}};
                });
            require(lookups==3&&message.windowPosition()==call.at(3).integer&&message.alignment==0x11&&message.words[FieldMessage::flags]==14,
                "portable yes/no message setup");
            require(choice.active&&choice.cursor==info.at(2).integer&&choice.allowCancel==bool(info.at(4).integer)&&vm.waiting()&&
                vm.choiceNoBlock()==hooks.at(3).at(3).integer&&vm.choiceNoBlock()==hooks.at(4).at(3).integer,"portable yes/no branch setup");
            ++choices;continue;
        }
        if(op[0]==0x3c) {
            const auto& expectation=v.at("expect");const auto& hooks=expectation.at("hooks").array;
            const auto& frame=expectation.at("frame").array;
            FieldBanks banks(0);FieldMachine vm({event(op)},10);
            require(vm.step(banks)==FieldOutcome::service,"portable multi-choice decode");
            const auto& args=vm.service()->arguments;
            const auto rows=hooks.at(1).at(3).integer;
            require(frame.at(12).integer==5&&frame.at(15).integer==0x20101&&frame.at(16).integer==1&&
                args.size()==1+2*std::size_t(rows)&&(args[0]&1)==hooks.at(0).at(1).integer&&
                ((args[0]>>1)&1)==hooks.at(1).at(4).integer,"portable multi-choice wait/setup");
            for(std::int64_t i=0;i<rows;++i)
                require(args.at(1+2*i)==hooks.at(2+i).at(2).integer&&args.at(2+2*i)==hooks.at(2+i).at(3).integer,
                    "portable multi-choice label and branch operands");
            ++multiple;continue;
        }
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
    require(messages==30&&waits==12&&choices==22&&multiple>0,"dialog message projection inventory");
    return count+jingles+messages+waits+choices+multiple;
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
    FieldMessage m;m.set({"old"},"",0,0,17,6,true,false,0,c);
    m.set({"new"},"",0,0,17,6,true,true,0,c);
    require(m.words[FieldMessage::mode]==2&&m.words[FieldMessage::shown]==3&&
        m.lines==std::vector<std::string>{"old","","","new"},"Append must hold a padded previous page");
    FieldMessageInput input;std::vector<FieldTrigger> triggers;
    for(unsigned i=0;i<12;++i)m.advance(c,input,triggers);
    require(m.words[FieldMessage::mode]==2&&m.words[FieldMessage::next]==3&&triggers.empty(),"Wait for the original page-turn interval");
    m.advance(c,input,triggers);
    require(m.words[FieldMessage::page]==1&&m.words[FieldMessage::shown]==1,"The appended page must reveal its actual line count");
}
int appendArm(const char* path) {
    std::ifstream fixture(path);std::string header;fixture>>header;
    require(header=="SERAPH_MESSAGE_APPEND_ARM_V1","Original append fixture identity");
    int cases=0,caseId,pageSize,page,oldCount,newCount;
    while(fixture>>caseId>>pageSize>>page>>oldCount>>newCount) {
        require(caseId==cases&&oldCount>=0&&oldCount<=12&&newCount>=0&&newCount<=12,
            "Original append fixture shape");
        Bytes c{std::vector<std::uint8_t>(512)};c.data[0x70]=std::uint8_t(pageSize);c.data[0x6e]=std::uint8_t(7*(caseId%2));
        FieldMessage message;std::vector<std::string> text;
        for(int i=0;i<oldCount;++i)message.lines.push_back(std::to_string(i));
        for(int i=0;i<newCount;++i)text.push_back(std::to_string(100+i));
        message.words[FieldMessage::page]=page;message.words[FieldMessage::count]=oldCount;
        message.set(std::move(text),"next speaker",12,3,0x11,6,caseId%2!=0,true,1,c);
        for(const int actual:message.words) {
            int expected=0;require(bool(fixture>>expected)&&actual==expected,"Append message word differs from ARM");
        }
        for(const auto& line:message.lines) {
            int label=0;require(bool(fixture>>label)&&line==(label<0?"":std::to_string(label)),
                "Retained or appended line differs from ARM");
        }
        require(message.speaker=="next speaker"&&message.alignment==0x11&&message.windowPosition()==1,
            "Append needs the new message's speaker and layout");
        ++cases;
    }
    require(cases==12&&fixture.eof(),"Complete original append fixture");
    return cases;
}
void choiceTiming() {
    for(int answer:{0,1,2}) {
        Bytes c{std::vector<std::uint8_t>(512)};c.data[0x70]=3;FieldSceneServices scene(c);scene.messageConstants=&c;
        scene.eventMode=FieldEventMode{0x20000,0x20000};scene.choiceMeasure=[](const std::string&){return 30;};
        scene.messageLayout=[](int,int,int){return FieldMessageContent{{"Test"},{}};};
        auto e=event({0x3b,0,0,std::uint8_t(answer==2?8:0),0,2});
        e.commands.insert(e.commands.begin()+1,{150,{0x07,0,0,0,0,7}});scene.money=FieldMoney{};
        FieldBanks banks(0);FieldEventLoop loop({e});
        require(!loop.tick(banks,{},scene).service&&scene.eventMode->next==0x20101&&loop.rootWaiting(0),"Yes/no did not enter main_select");
        scene.finishFrame();
        require(scene.yesNo.rect==std::array<int,4>{510,92,94,100},"Yes/no widget rectangle");
        if(answer!=2)require(!scene.yesNo.advance(0x400000,false,scene.message,scene.nextFrameTriggers),"Disabled cancel resolved");
        if(answer==1)require(!scene.yesNo.advance(0x80000,false,scene.message,scene.nextFrameTriggers),"Cursor movement resolved");
        require(scene.yesNo.advance(answer==2?0x400000:0,answer!=2,scene.message,scene.nextFrameTriggers)&&
            scene.yesNo.result==answer&&scene.message.words[FieldMessage::next]==0,"Choice result or message close differs");
        require(scene.money->wallets[0]==0,"Choice resumed before the trigger pass");
        require(!loop.tick(banks,{},scene).service&&!loop.rootWaiting(0)&&scene.money->wallets[0]==(answer==0?7:0),"Choice branched to the wrong block");
    }
}
void multiChoiceTiming() {
    auto e=event({0x3c,3,8});
    for(std::uint8_t i=0;i<8;++i) {
        auto& packet=e.commands[0].bytes;
        packet.insert(packet.end(),{0,std::uint8_t(i+12),0,std::uint8_t(2+i*2)});
        e.commands.push_back({0,{0x07,0,0,0,0,std::uint8_t(i+1)}});
        e.commands.push_back({0,{0x57}});
    }
    for(const bool cancel:{false,true}) {
        Bytes c{std::vector<std::uint8_t>(512)};FieldSceneServices scene(c);FieldNames names;
        scene.names=&names;scene.nameText=[](int id,const FieldNames&){return "Choice "+std::to_string(id);};
        scene.eventMode=FieldEventMode{0x20000,0x20000};scene.choiceMeasure=[](const std::string&){return 90;};
        scene.message.lines={"Prompt"};scene.money=FieldMoney{};
        FieldBanks banks(0);FieldEventLoop loop({e});
        require(!loop.tick(banks,{},scene).service&&loop.rootWaiting(0)&&scene.eventMode->next==0x20101,
            "Multi-choice did not enter main_select");
        auto& choice=scene.yesNo;
        require(choice.multiple&&choice.labels.size()==8&&choice.labels.back()=="Choice 19"&&choice.allowCancel&&
            choice.rect==std::array<int,4>{450,4,154,288}&&scene.message.lines==std::vector<std::string>{"Prompt"},
            "Multi-choice did not retain the prompt and build the original widget");
        require(!choice.advance(0x20000U,false,scene.message,scene.nextFrameTriggers)&&choice.cursor==7&&choice.first==2,
            "Multi-choice cursor did not scroll to the last row");
        require(choice.advance(cancel?0x400000U:0,!cancel,scene.message,scene.nextFrameTriggers)&&
            scene.money->wallets[0]==0,"Multi-choice resumed before the trigger pass");
        require(!loop.tick(banks,{},scene).service&&!loop.rootWaiting(0)&&scene.money->wallets[0]==(cancel?0:8),
            "Multi-choice selected the wrong authored or cancel block");
    }
}
}
int main(int argc,char** argv) {
    int pass=0,fail=0;try {
        require(argc==7,"Expected message/flow/dialog transports and sound/setup/append ARM fixtures");
        pass+=message_test::replay(oracle::load(argv[1]).at("document"));pass+=projections(argv[2],argv[3]);
        pass+=soundArm(argv[4]);pass+=setup(argv[5]);pass+=appendArm(argv[6]);waitTiming();choiceTiming();multiChoiceTiming();pass+=3;
    } catch(const std::exception& e) {++fail;std::cout<<"FAIL "<<e.what()<<'\n';}
    std::cout<<pass<<" message/sound checks, "<<fail<<" failures (300 MoveMessage vectors and field operand/wait projections)\n";return fail?1:0;
}
