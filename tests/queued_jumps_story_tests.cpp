#include "story_save.h"
#include "field_story_render.h"
#include <iostream>
using namespace seraph;
namespace {
using A=FieldActor;
void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
void configure(FieldStoryRuntime& s,const std::filesystem::path& root){const auto messages=std::make_shared<StoryMessages>(storyMessages(Bytes::load(root/"msg0.msd"),1));const auto width=[](const std::string& t){return int(t.size())*10;};s.fieldStringWidth=width;
 s.scene.sentenceLayout=[&s,messages,width](int id,int w){return sentenceLines(fieldNameText(messages->records.at(id).text,s.names),w,width);};
 s.scene.messageLayout=[&s,messages,width](int bank,int id,int w){check(bank==0,"Original message bank");const auto& m=messages->records.at(id);return FieldMessageContent{sentenceLines(fieldNameText(m.text,s.names),w,width),fieldNameText(m.speaker,s.names)};};}
void owners(const FieldStoryRuntime& a,const FieldStoryRuntime& b){check(storyStateFingerprint(a)==storyStateFingerprint(b),"Replayed story differs");for(unsigned i=0;i<64;i++){const auto& x=a.characterAnimations[i];const auto& y=b.characterAnimations[i];check(x.textures==y.textures&&bool(x.data)==bool(y.data)&&x.clock.sequence==y.clock.sequence&&x.clock.phase==y.clock.phase&&x.clock.rate==y.clock.rate&&x.clock.enabled==y.clock.enabled,"Replayed animation/controller differs");check(a.actors->commands(i)==b.actors->commands(i),"Replayed command storage differs");const auto& p=a.resources.characters()[i];const auto& q=b.resources.characters()[i];check(p.image==q.image&&p.palette==q.palette&&p.owners==q.owners&&bool(p.asset)==bool(q.asset),"Replayed image registry differs");}}
}
int main(int argc,char** argv){try{
 std::cout<<std::unitbuf;
 check(argc==3||argc==4,"Expected assets, reports and optional output folder");const std::filesystem::path root=argv[1],reports=argv[2],out=argc==4?argv[3]:"";const auto assets=storyAssetFingerprint(root);const auto constants=Bytes::load(root/"field_constant.dat");
 const auto old=readStoryCheckpoint(reports/"queued-jumps-stop-117.ffs"),prefix=readStoryCheckpoint(reports/"queued-jumps-before-117.ffs");check(old.runtime=="0.1.117"&&old.state==5693095737714462394ULL&&prefix.state==5601633260736400377ULL,"Independent117 failed/prefix witnesses");
 StoryJournal upgraded;auto restore=[&](const StoryCheckpoint& c){StoryReplay load(c,assets,10,root,[&](auto& s){configure(s,root);});while(!load.step()){}upgraded=load.checkpoint().journal;return load.take();};
 auto s=restore(old);check(s->frame==6202&&s->mapId==400&&s->mapGeneration==13&&storyStateFingerprint(*s)==prefix.state&&!s->retainedBoundary,"Old complete partial must validate before rebuilding its successful prefix");auto replay=restore(prefix);owners(*s,*replay);
 auto bad=old;bad.state^=1;bool rejected=false;try{restore(bad);}catch(const std::exception&){rejected=true;}check(rejected,"Changed historical partial must reject");
 StoryJournal journal=upgraded;auto cp=[&]{StoryCheckpoint c;c.assets=assets;c.layout=10;c.seed=prefix.seed;c.frame=s->frame;c.map=s->mapId;c.generation=s->mapGeneration;c.state=storyStateFingerprint(*s);c.journal=journal;c.boundary=s->retainedBoundary.value_or("");return c;};auto tick=[&](unsigned keys=0){StoryInput a;a.keys=keys;a.confirm=keys==0x100000;journal.append(a);check(!applyStoryInput(*s,a).service,"Story reached an unhandled service");};
 const auto slot=*s->actors->find(4);tick();const auto& actor=s->actors->at(slot);std::cout<<"JUMP_START frame="<<s->frame<<" slot="<<slot<<" owner="<<actor[A::eventOwner]<<" cursor="<<actor[A::commandIndex]<<" count="<<actor[A::commandCount]<<" z="<<actor[A::z]<<" height="<<actor.words[9]<<" duration="<<actor[A::duration]<<'\n';
 check(actor[A::state]==4&&actor[A::action]==4&&actor[A::commandIndex]==1&&actor[A::commandCount]==2&&actor.words[8]==0&&actor.words[35]==0&&actor.words[36]==0&&actor.words[37]==0,"Bare repeated jump must own its actual stationary queue");
 replay=restore(cp());owners(*s,*replay);if(!out.empty())writeStoryCheckpoint(out/"queued-jumps-active-118.ffs",cp());
 unsigned landings=0;int previousZ=actor[A::z];bool released=false,ready=false;std::string boundary;
 for(unsigned i=0;i<2500&&boundary.empty();i++){
  if(s->canOpenFieldMenu()){ready=true;break;}
  const bool dialog=s->scene.message.active()||s->scene.nameInput.active||s->scene.helpInput.active||s->scene.sentences.awaitingInput()||s->loop->awaitingKey();
  try{tick(dialog&&s->frame%30==0?0x100000:0);}catch(const Unsupported& e){boundary=e.what();break;}
  if(s->mapId!=400||s->mapGeneration!=13)continue;
  const auto& a=s->actors->at(slot);if(previousZ>0&&a[A::z]==0)++landings;previousZ=a[A::z];
  if(!released&&a[A::eventOwner]==-1){released=true;check(landings==1&&a[A::commandIndex]==0&&a[A::commandCount]==0&&a[A::state]==2,"Repeated start must complete exactly one jump and release its original event owner");replay=restore(cp());owners(*s,*replay);std::cout<<"JUMP_RELEASE frame="<<s->frame<<" landings="<<landings<<'\n';if(!out.empty())writeStoryCheckpoint(out/"queued-jumps-released-118.ffs",cp());}
 }
 std::cout<<"CONTINUATION frame="<<s->frame<<" map="<<s->mapId<<" generation="<<s->mapGeneration<<" released="<<released<<" ready="<<ready<<" boundary="<<boundary<<'\n';check(released,"Original jump owner must release before further story work");
 if(s->loop&&!s->loop->trace().empty()){const auto& last=s->loop->trace().back();std::cout<<"LAST_PACKET event="<<last.event<<" block="<<last.block<<" payload="<<last.sourceOffset<<'\n';}
 check(released&&landings==1&&ready&&boundary.empty()&&s->frame==7209&&s->mapId==1&&s->mapGeneration==14,"Actual castle sequence must return to the original controllable world map");const auto final=cp();replay=restore(final);owners(*s,*replay);
 if(!boundary.empty()){const auto state=storyStateFingerprint(*s);bool stopped=false;try{s->tick();}catch(const Unsupported& e){stopped=e.what()==boundary;}check(stopped&&storyStateFingerprint(*s)==state,"Next boundary must remain stable on retry");}
 const auto before=storyStateFingerprint(*s);renderFieldView(*s,constants);check(before==storyStateFingerprint(*s),"Rendering must not advance jump or story ownership");if(!out.empty())writeStoryCheckpoint(out/"queued-jumps-next-118.ffs",final);
 const auto x=s->actors->at(0)[A::pixelX],y=s->actors->at(0)[A::pixelY];for(unsigned i=0;i<10&&s->actors->at(0)[A::pixelX]==x&&s->actors->at(0)[A::pixelY]==y;i++)tick(0x80000);
 const auto& player=s->actors->at(0);check(!s->retainedBoundary&&s->battleGame.current==3&&player[A::action]==2&&(player[A::pixelX]!=x||player[A::pixelY]!=y)&&player[A::elapsed]<player[A::duration],"Normal input must begin an actual field step after the scene");replay=restore(cp());owners(*s,*replay);std::cout<<"WALKING frame="<<s->frame<<" pixel="<<player[A::pixelX]<<','<<player[A::pixelY]<<" state="<<storyStateFingerprint(*s)<<'\n';if(!out.empty())writeStoryCheckpoint(out/"queued-jumps-walking-118.ffs",cp());return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
