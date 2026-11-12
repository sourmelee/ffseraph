#include "story_save.h"
#include "field_story_render.h"
#include <algorithm>
#include <iostream>
using namespace seraph;
namespace {
void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
void configure(FieldStoryRuntime& s,const std::filesystem::path& root){const auto messages=std::make_shared<StoryMessages>(storyMessages(Bytes::load(root/"msg0.msd"),1));const auto width=[](const std::string& t){return int(t.size())*10;};s.fieldStringWidth=width;
 s.scene.sentenceLayout=[&s,messages,width](int id,int w){return sentenceLines(fieldNameText(messages->records.at(id).text,s.names),w,width);};
 s.scene.messageLayout=[&s,messages,width](int bank,int id,int w){check(bank==0,"Original message bank");const auto& m=messages->records.at(id);return FieldMessageContent{sentenceLines(fieldNameText(m.text,s.names),w,width),fieldNameText(m.speaker,s.names)};};}
unsigned poisonEvents(const FieldStoryRuntime& s){return unsigned(std::count_if(s.lifecycle.begin(),s.lifecycle.end(),[](const auto& e){return e.phase=="MovePlayer.DamagedPoison";}));}
}
int main(int argc,char** argv){try{
 check(argc==3||argc==4,"Expected assets, reports and optional output folder");const std::filesystem::path root=argv[1],reports=argv[2],out=argc==4?argv[3]:"";const auto assets=storyAssetFingerprint(root);
 const auto old=readStoryCheckpoint(reports/"walking-poison-stop-115.ffs"),prefix=readStoryCheckpoint(reports/"walking-poison-before-115.ffs");check(old.state==14337237468567845894ULL&&prefix.state==3717699080344846890ULL,"Original115 Poison failed/prefix images");
 StoryJournal upgraded;auto restore=[&](const StoryCheckpoint& c){StoryReplay load(c,assets,10,root,[&](auto& s){configure(s,root);});while(!load.step()){}upgraded=load.checkpoint().journal;return load.take();};
 auto s=restore(old);check(s->frame==9147&&storyStateFingerprint(*s)==prefix.state&&!s->retainedBoundary,"Exact failed tick validated before prefix rebuild");
 auto bad=old;bad.state^=1;bool rejected=false;try{restore(bad);}catch(const std::exception&){rejected=true;}check(rejected,"Altered historical Poison partial must reject");
 StoryJournal journal=upgraded;auto tick=[&](unsigned key=0){StoryInput a;a.keys=key;a.confirm=key==0x100000;journal.append(a);check(!applyStoryInput(*s,a).service,"Poison continuation reached an unhandled service");};
 auto cp=[&]{StoryCheckpoint c;c.seed=prefix.seed;c.assets=assets;c.layout=10;c.frame=s->frame;c.map=s->mapId;c.generation=s->mapGeneration;c.state=storyStateFingerprint(*s);c.journal=journal;c.boundary=s->retainedBoundary.value_or("");return c;};
 const auto members=s->battlePersistent.members;const auto rng=s->randomDraws;const auto constants=Bytes::load(root/"field_constant.dat");const int divisor=constants.u8(0x83);tick(0x40000);
 check(s->frame==9148&&s->mapId==1&&s->mapGeneration==13&&poisonEvents(*s)==1,"Actual poisoned step must complete once");unsigned affected=0;
 for(const auto& [id,m]:members){const auto before=m.view();const auto after=s->battlePersistent.members.at(id).view();const bool poison=(before.u32(0x120)&0xc1U)==1;
  const int expected=poison?std::min(std::max(before.i32(0x118)-std::max(divisor?before.i32(0x1f0)/divisor:0,1),1),before.i32(0x1f0)):before.i32(0x118);
  check(after.i32(0x118)==expected&&after.u32(0x120)==before.u32(0x120)&&after.i32(0x11c)==before.i32(0x11c),"Real HP loss must preserve MP/status and ineligible members");if(poison){++affected;std::cout<<"POISON member="<<id<<" HP="<<before.i32(0x118)<<"->"<<expected<<" max="<<before.i32(0x1f0)<<'\n';}}
 check(affected>0&&s->randomDraws==rng&&s->scene.soundEffectReservation&&s->scene.soundEffectReservation->id==12&&s->scene.soundEffectReservation->kind==2&&s->scene.soundEffectReservation->pending&&!s->scene.soundEffectReservation->reused,"Poison sound uses the existing native reservation; no extra RNG");
 auto replay=restore(cp());check(storyStateFingerprint(*replay)==storyStateFingerprint(*s),"Post-damage save must reconstruct exact HP and party ownership");
 if(!out.empty())writeStoryCheckpoint(out/"walking-poison-first-116.ffs",cp());
 const auto hp=s->battlePersistent.members;for(unsigned i=0;i<30;i++)tick();check(poisonEvents(*s)==1,"Idle frames must not repeat a completed-step Poison tick");for(const auto& [id,m]:hp)check(m.words==s->battlePersistent.members.at(id).words,"Idle frames changed persistent members");
 const int originX=s->actors->at(0)[FieldActor::x];bool left=true;unsigned walked=0;
 for(;walked<120&&poisonEvents(*s)<2;walked++){
  const auto& player=s->actors->at(0);if(player[FieldActor::elapsed]>=player[FieldActor::duration]){if(player[FieldActor::x]==originX-1)left=false;else if(player[FieldActor::x]==originX)left=true;}
  tick(left?0x10000:0x40000);
 }
 if(poisonEvents(*s)!=2)std::cerr<<"AT frame="<<s->frame<<" game="<<s->battleGame.current<<" cell="<<s->actors->at(0)[FieldActor::x]<<','<<s->actors->at(0)[FieldActor::y]<<" steps="<<s->banks.variable(0,constants.u8(0x2f))<<" period="<<int(constants.u8(0x85))<<'\n';
 check(poisonEvents(*s)==2&&!s->retainedBoundary,"Normal walking must reach a second Poison interval");
 replay=restore(cp());check(storyStateFingerprint(*replay)==storyStateFingerprint(*s),"Second interval checkpoint replay");const auto before=storyStateFingerprint(*s);renderFieldView(*s,constants);check(storyStateFingerprint(*s)==before,"Poison field drawing must be read-only");
 std::cout<<"WALKING_POISON frame="<<s->frame<<" map="<<s->mapId<<" generation="<<s->mapGeneration<<" period="<<int(constants.u8(0x85))<<" walking_ticks="<<walked<<" damage_events="<<poisonEvents(*s)<<" old partial validated;tamper rejected;two interval saves replayed\n";
 if(!out.empty())writeStoryCheckpoint(out/"walking-poison-second-116.ffs",cp());return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
