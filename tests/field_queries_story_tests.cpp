#include "story_save.h"
#include "field_story_render.h"
#include <fstream>
#include <iostream>
using namespace seraph;
namespace {
void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
void configure(FieldStoryRuntime& s,const std::filesystem::path& root){
    const auto messages=std::make_shared<StoryMessages>(storyMessages(Bytes::load(root/"msg0.msd"),1));const auto width=[](const std::string& text){return int(text.size())*10;};s.fieldStringWidth=width;
    s.scene.sentenceLayout=[&s,messages,width](int id,int w){return sentenceLines(fieldNameText(messages->records.at(id).text,s.names),w,width);};
    s.scene.messageLayout=[&s,messages,width](int bank,int id,int w){check(bank==0,"Original message bank");const auto& m=messages->records.at(id);return FieldMessageContent{sentenceLines(fieldNameText(m.text,s.names),w,width),fieldNameText(m.speaker,s.names)};};
}
}
int main(int argc,char** argv){try{
    check(argc==3||argc==4,"Expected retail assets, archived captures and optional output folder");const std::filesystem::path root=argv[1],reports=argv[2],out=argc==4?argv[3]:"";
    const auto assets=storyAssetFingerprint(root);const auto old=readStoryCheckpoint(reports/"field-queries-stop-114.ffs"),prefix=readStoryCheckpoint(reports/"field-queries-before-114.ffs");
    check(old.runtime=="0.1.114"&&old.state==8284556021904492326ULL&&prefix.state==9607971858667836683ULL&&old.seed==1397051970,"Independent114 gate captures");
    auto restore=[&](const StoryCheckpoint& c){StoryReplay replay(c,assets,10,root,[&](auto& s){configure(s,root);});while(!replay.step()){}return replay.take();};
    auto s=restore(old);check(storyStateFingerprint(*s)==prefix.state&&s->frame==5423&&s->mapId==400&&s->mapGeneration==13,"Failed tick must validate, then rebuild original successful prefix");
    auto copy=restore(prefix);check(storyStateFingerprint(*copy)==prefix.state,"Independent successful-prefix replay");
    auto wrong=old;wrong.state^=1;bool rejected=false;try{restore(wrong);}catch(const std::exception&){rejected=true;}check(rejected,"Altered partial state must reject");
    StoryJournal journal=prefix.journal;const auto event=std::find_if(s->local.begin(),s->local.end(),[](const auto& e){return e.id()==3;});check(event!=s->local.end()&&event->commands.at(11).sourceOffset==8700,"Reported castle packet owner");
    std::cout<<"CASTLE_PACKET ";for(auto b:event->commands.at(11).bytes)std::cout<<std::hex<<int(b)<<' ';std::cout<<std::dec<<'\n';
    unsigned queries=0;bool gate=false;const auto provider=s->banks.eventReference;
    s->banks.eventReference=[&](const FieldBanks& read,int id,int type,int index){const auto before=storyStateFingerprint(*s);const int value=provider(read,id,type,index);check(storyStateFingerprint(*s)==before,"Live event query mutated its owners");++queries;
        if(id==3&&type==1&&index==2&&!gate){check(s->frame==5423&&value==22&&s->loop->trace().back().event==3&&s->loop->trace().back().block==11,"Original gate query must use the current actor's Y coordinate");gate=true;std::cout<<"GATE_QUERY frame="<<s->frame<<" Y="<<value<<'\n';}return value;};
    auto checkpoint=[&]{StoryCheckpoint c;c.seed=old.seed;c.assets=assets;c.layout=10;c.frame=s->frame;c.map=s->mapId;c.generation=s->mapGeneration;c.state=storyStateFingerprint(*s);c.journal=journal;c.boundary=s->retainedBoundary.value_or("");return c;};
    bool activeSaved=false;std::string boundary;
    for(unsigned i=0;i<1800&&boundary.empty();i++){
        StoryInput a;unsigned keys=0;if(i && s->scene.message.active()&&s->frame%30==0)keys=0x100000;
        a.keys=keys;a.confirm=keys==0x100000;journal.append(a);
        try{check(!applyStoryInput(*s,a).service,"Gate continuation reached an unhandled service");}catch(const Unsupported& e){boundary=e.what();break;}
        if(gate&&!activeSaved&&s->scene.message.active()){
            const auto c=checkpoint();auto replay=restore(c);check(storyStateFingerprint(*replay)==c.state,"Active castle event save must replay all owners");activeSaved=true;
            if(!out.empty()){writeStoryCheckpoint(out/"field-queries-gate-115.ffs",c);const auto before=storyStateFingerprint(*s);const auto pixels=renderFieldView(*s,Bytes::load(root/"field_constant.dat")).pixels;check(before==storyStateFingerprint(*s),"Castle drawing must remain read-only");std::ofstream raw(out/"field-queries-gate.rgba",std::ios::binary);raw.write(reinterpret_cast<const char*>(pixels.rgba.data()),std::streamsize(pixels.rgba.size()));}
        }
    }
    check(gate,"Must execute the screenshot's actual gate query");
    check(activeSaved&&queries==1&&s->frame==5634&&s->mapId==400&&s->mapGeneration==13&&boundary=="Unimplemented field opcode 90 at event 3 block 55 at event 3 block 55 offset 9053","Castle continuation must reach its exact next unsupported packet");
    const auto retained=storyStateFingerprint(*s);bool stopped=false;try{s->tick();}catch(const Unsupported& e){stopped=boundary==e.what();}check(stopped&&storyStateFingerprint(*s)==retained,"Retry must retain the exact next boundary");
    const auto final=checkpoint();auto finalReplay=restore(final);check(storyStateFingerprint(*finalReplay)==final.state,"New retained boundary save must replay exactly");
    std::cout<<"CONTINUATION frame="<<s->frame<<" map="<<s->mapId<<" generation="<<s->mapGeneration<<" queries="<<queries<<" activeSave="<<activeSaved<<" roots="<<s->loop->rootCount()<<" boundary="<<boundary<<'\n';
    const auto& next=event->commands.at(55);check(next.sourceOffset==9053,"Next packet offset");std::cout<<"NEXT_PACKET ";for(auto b:next.bytes)std::cout<<std::hex<<int(b)<<' ';std::cout<<std::dec<<'\n';
    if(!out.empty())writeStoryCheckpoint(out/"field-queries-next-115.ffs",checkpoint());
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
