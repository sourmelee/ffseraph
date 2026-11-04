// Ordinary input from the verified Castle Lux save; no state/setup injection.
#include "story_save.h"
#include "field_collision.h"
#include <fstream>
#include <iostream>
using namespace seraph;
namespace {
std::array<int,256> widths{};
void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
void configure(FieldStoryRuntime& s,const std::filesystem::path& root){
 auto messages=std::make_shared<StoryMessages>(storyMessages(Bytes::load(root/"msg0.msd"),1));
 const auto width=[](const std::string& text){int n=0;for(unsigned char c:text)if(c!='\n')n+=widths[c];return n;};s.fieldStringWidth=width;
 s.scene.sentenceLayout=[&s,messages,width](int id,int w){return sentenceLines(fieldNameText(messages->records.at(id).text,s.names),w,width);};
 s.scene.messageLayout=[&s,messages,width](int bank,int id,int w){check(bank==0,"message bank");const auto& m=messages->records.at(id);return FieldMessageContent{sentenceLines(fieldNameText(m.text,s.names),w,width),fieldNameText(m.speaker,s.names)};};
}
std::unique_ptr<FieldStoryRuntime> replay(const StoryCheckpoint& c,const std::filesystem::path& root){
 StoryReplay load(c,c.assets,c.layout,root,[&](auto& s){configure(s,root);});while(!load.step()){}auto state=load.take();check(storyStateFingerprint(*state)==c.state,"complete checkpoint fingerprint");return state;
}
bool moving(const FieldActor& a){return a[FieldActor::action]>=0&&a[FieldActor::action]<9&&((1U<<a[FieldActor::action])&0x196U)&&a[FieldActor::elapsed]<a[FieldActor::duration];}
}
int main(int argc,char** argv){try{
 check(argc==5,"Expected assets/source checkpoint/width metrics/output");const std::filesystem::path root=argv[1],out=argv[4];std::filesystem::create_directories(out);
 auto source=readStoryCheckpoint(argv[2]);std::ifstream metrics(argv[3]);std::uint64_t layout;metrics>>layout;for(auto& w:widths)metrics>>w;
 check(bool(metrics)&&layout==source.layout,"original text-layout pin");check(storyAssetFingerprint(root)==source.assets,"complete original asset fingerprint");
 auto s=replay(source,root);auto journal=source.journal;
 const auto checkpoint=[&]{auto c=source;c.runtime=checkpointRuntime;c.savedAt=0;c.frame=s->frame;c.map=s->mapId;c.generation=s->mapGeneration;c.state=storyStateFingerprint(*s);c.journal=journal;c.boundary=s->retainedBoundary.value_or("");return c;};
 unsigned inputs=0,steps=0;bool stopped=false;std::string boundary;StoryCheckpoint before,failed;
 for(unsigned i=0;i<3000;++i){unsigned key=0;
  if(s->canOpenFieldMenu()&&!moving(s->actors->at(0))){
   const auto collision=s->actors->collision(s->map,s->chipAttributes);const auto eventAt=[&](FieldCell cell){return fieldAppearingEventAt(s->local,collision,cell,[&](const auto& e){return fieldEventAppears(e,s->banks);});};
   check(fieldMovePass(s->map,s->chipAttributes,collision,0,0,0,eventAt)==FieldPass::open,"northbound retail collision");key=0x20000;
  }
  before=checkpoint();StoryInput input;input.keys=key;journal.append(input);++inputs;
  try{check(!applyStoryInput(*s,input).service,"unowned field service");}
  catch(const Unsupported& e){boundary=e.what();failed=checkpoint();stopped=true;break;}
  steps+=s->playerControl.moveEnded;
 }
 check(stopped&&boundary=="Automatic actor movement needs its pass-flag/RNG service","expected new live story boundary");
 check(failed.frame==13440&&failed.map==600&&failed.generation==20,"exact story boundary");
 check(s->actors->at(0)[FieldActor::x]==23&&s->actors->at(0)[FieldActor::y]==56,"actual player tile");
 writeStoryCheckpoint(out/"castle-lux-before-151.ffs",before);writeStoryCheckpoint(out/"castle-lux-stop-151.ffs",failed);
 auto beforeState=replay(readStoryCheckpoint(out/"castle-lux-before-151.ffs"),root);
 auto failedState=replay(readStoryCheckpoint(out/"castle-lux-stop-151.ffs"),root);
 auto altered=failed;altered.state^=1;bool rejected=false;try{auto wrong=replay(altered,root);}catch(const std::exception&){rejected=true;}check(rejected,"tampered failed checkpoint must reject");
 auto& originalActor=failedState->actors->at(0);int automaticActor=-1,pattern=-1;
 const auto constants=Bytes::load(root/"field_constant.dat");
 for(unsigned i=0;i<64;++i){const auto& a=failedState->actors->at(i);const bool step=a[FieldActor::action]>=0&&a[FieldActor::action]<9&&((1U<<a[FieldActor::action])&0x196U);
  if((a[FieldActor::flags]&0x800)&&a[FieldActor::state]==2&&!failedState->loop->eventActive(a[FieldActor::id])&&(a[FieldActor::pattern]&~1)==2&&a[FieldActor::elapsed]>=a[FieldActor::duration]&&(!step||a[FieldActor::frequency]==int(constants.u8(0x40))-1)){automaticActor=int(i);pattern=a[FieldActor::pattern];break;}}
 check(automaticActor==4,"exact automatic actor service owner");
 std::ofstream json(out/"castle-lux-story-boundary-151.json");json<<"{\"runtime\":\""<<checkpointRuntime<<"\",\"source_frame\":"<<source.frame<<",\"before_frame\":"<<before.frame<<",\"failed_frame\":"<<failed.frame<<",\"map\":600,\"generation\":20,\"player_x\":"<<originalActor[FieldActor::x]<<",\"player_y\":"<<originalActor[FieldActor::y]<<",\"inputs\":"<<inputs<<",\"successful_step_ends\":"<<steps<<",\"automatic_actor\":"<<automaticActor<<",\"pattern\":"<<pattern<<",\"reason\":\"Automatic actor movement needs its pass-flag/RNG service\",\"complete_checkpoint_replays\":3,\"tampered_failed_state_rejected\":true,\"state_injection\":false,\"player_save_writes\":false}\n";check(bool(json),"story boundary metadata");
 std::cout<<"Castle Lux: "<<source.frame<<" -> "<<failed.frame<<", automatic actor "<<automaticActor<<", pattern "<<pattern<<"; complete source/before/failure replay, altered state rejected\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
