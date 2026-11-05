#include "field_dialog_control.h"
#include "field_runtime.h"
#include "field_story.h"
#include <fstream>
#include <iostream>
using namespace seraph;
void check(bool v,const char* why){if(!v)throw std::runtime_error(why);}
FieldEvent event(std::vector<std::uint8_t> bytes){FieldEvent e{};e.header[1]=7;e.header[7]=1;e.header[8]=4;e.commands={{100,std::move(bytes)},{200,{0x57}}};return e;}
std::string hex(const std::string& s){std::string out;const char* digits="0123456789abcdef";for(unsigned char c:s){out+=digits[c>>4];out+=digits[c&15];}return out.empty()?"-":out;}
int main(int argc,char** argv){try{
    check(argc==2,"Expected pinned-model fixture");std::ifstream in(argv[1]);std::string head;std::getline(in,head);check(head=="SERAPH_DIALOG_CONTROL_MODEL_V1","Fixture version");
    Bytes c{std::vector<std::uint8_t>(256)};c.data[0x6c]=2;c.data[0x6d]=12;c.data[0x70]=3;
    char type;unsigned original=0,lifecycle=0,presentation=0;
    while(in>>type){
        if(type=='O'){
            int op,arg,oldMode,oldShown,modeExpected,shownExpected,close;in>>op>>arg>>oldMode>>oldShown>>modeExpected>>shownExpected>>close;
            FieldBanks banks(0);auto bytes=std::vector<std::uint8_t>{std::uint8_t(op)};if(op==0x30)bytes.push_back(std::uint8_t(arg));FieldMachine machine({event(bytes)},7);
            FieldInitWork work;work.messageSkipMode=oldMode!=0;work.mapNameEnabled=oldShown!=0;work.mapNameId=99;work.headerMapNameEnabled=true;
            auto& mode=work.messageSkipMode;auto& shown=work.mapNameEnabled;
            FieldSceneServices scene(c);scene.message.words.fill(7);scene.message.lines={"kept"};scene.message.speaker="kept";scene.message.nameShown=2;
            auto before=scene.message.words;check(machine.step(banks)==FieldOutcome::service&&!scene.apply(*machine.service()),"Unowned service cannot acknowledge or advance");
            scene.dialogueControl=[&](unsigned opcode,int operand){if(opcode==0x30)fieldSetMessageSkipMode(mode,unsigned(operand));else fieldResetMessageMode(mode,shown,scene.message);};
            check(scene.apply(*machine.service()),"Shared owner binding");machine.completeService();
            if(close)before[FieldMessage::next]=0;
            check(mode==bool(modeExpected)&&shown==bool(shownExpected)&&scene.message.words==before,"Opcode stores and deferred next-mode hook match original vectors");
            check(work.mapNameId==99&&work.headerMapNameEnabled&&scene.message.lines==std::vector<std::string>{"kept"}&&scene.message.speaker=="kept"&&scene.message.windowPosition()==2,"Reset preserves unrelated data");
            check(machine.location().block==1&&machine.step(banks)==FieldOutcome::finished,"VM advances only after ownership");
            FieldMachine legacy({event(bytes)},7);bool rejected=false;try{legacy.step(banks,false,true);}catch(const Unsupported&){rejected=true;}
            check(rejected&&!legacy.service()&&legacy.location().block==0,"Archived failure before side effects");++original;
        }else if(type=='L'){
            FieldMessage message;for(auto& w:message.words)in>>w;message.lines.assign(8,"line");auto before=message.words;int size;in>>size;
            std::array<std::int32_t,10> expected;for(auto& w:expected)in>>w;int queueSize;in>>queueSize;
            bool mode=true,shown=true;std::vector<FieldTrigger> queue(std::size_t(size),{6,7});fieldResetMessageMode(mode,shown,message);before[FieldMessage::next]=0;
            check(message.words==before&&queue.size()==std::size_t(size)&&!mode&&!shown,"Reset does not advance lifecycle or emit a trigger");
            FieldMessageInput input;message.advance(c,input,queue);check(message.words==expected&&queue.size()==std::size_t(queueSize),"Existing message lifecycle matches pinned model including paging/wrap/capacity");
            for(std::size_t i=0;i<std::size_t(size);++i)check(queue[i].type==6&&queue[i].parameter==7,"Queue prefix preserved");
            if(queueSize>size)check(queue.back().type==9&&queue.back().parameter==0,"message_end payload");++lifecycle;
        }else if(type=='P'){
            int skip,pos,mode,money,speaker,y,visible;std::array<int,4> window;int alpha,x,textY,flags;std::string text;
            in>>skip>>pos>>mode>>money>>speaker>>y>>visible;for(auto& v:window)in>>v;in>>alpha>>x>>textY>>flags>>text;
            FieldMessage message;message.words[FieldMessage::mode]=mode;message.nameShown=pos;message.speaker="synthetic";
            check(fieldMessageSpeakerVisible(skip!=0,message)==bool(speaker)&&fieldMessageWindowY(message)==y,"Message position/speaker gates from text model");
            unsigned reads=0;auto plan=fieldMessageMoneyPresentation(skip!=0,pos,money,[&](int id){check(id==0xcb,"Localized currency ID");++reads;return "TOK";});
            check(bool(plan)==bool(visible)&&reads==unsigned(visible),"Money gate independent of message activity");
            if(plan)check(plan->window==window&&plan->alpha==alpha&&plan->x==x&&plan->y==textY&&plan->flags==flags&&hex(plan->text)==text,"Money signed format/alignment/window match named Oracle hooks");++presentation;
        }else throw std::runtime_error("Unknown fixture row");
        check(bool(in),"Complete fixture row");
    }
    check(original==20&&lifecycle==108&&presentation==96,"Complete conformance inventory");
    // Actual event-loop tail timing: reset schedules closure; next frame delivers completion.
    FieldSceneServices scene(c);scene.messageConstants=&c;scene.eventMode=FieldEventMode{0x20000,0x20000};
    bool skip=true,shown=true;scene.message.words[FieldMessage::mode]=3;scene.message.words[FieldMessage::next]=3;
    scene.dialogueControl=[&](unsigned,int){fieldResetMessageMode(skip,shown,scene.message);};FieldBanks banks(0);FieldEventLoop loop({event({0x31})});
    check(!loop.tick(banks,{},scene).service&&scene.message.active()&&scene.nextFrameTriggers.empty(),"VM does not close message synchronously");scene.finishFrame();
    check(!scene.message.active()&&scene.nextFrameTriggers.size()==1&&scene.nextFrameTriggers[0].type==9,"End trigger produced by frame tail");
    check(!loop.tick(banks,{},scene).service&&scene.nextFrameTriggers.empty(),"Next-pass delivery consumes completion");
    std::cout<<original<<" original opcode / "<<lifecycle<<" reset lifecycle / "<<presentation<<" text projection cases; event-loop timing and archived boundaries pass\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
