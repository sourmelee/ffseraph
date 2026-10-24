#include "story_save.h"
#include "field_story_render.h"
#include <fstream>
#include <iostream>
using namespace seraph;
namespace {
using A=FieldActor;
void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
void configure(FieldStoryRuntime& s,const std::filesystem::path& root){const auto messages=std::make_shared<StoryMessages>(storyMessages(Bytes::load(root/"msg0.msd"),1));const auto width=[](const std::string& t){return int(t.size())*10;};s.fieldStringWidth=width;
 s.scene.sentenceLayout=[&s,messages,width](int id,int w){return sentenceLines(fieldNameText(messages->records.at(id).text,s.names),w,width);};
 s.scene.messageLayout=[&s,messages,width](int bank,int id,int w){check(bank==0,"Original message bank");const auto& m=messages->records.at(id);return FieldMessageContent{sentenceLines(fieldNameText(m.text,s.names),w,width),fieldNameText(m.speaker,s.names)};};}
void sameOwners(const FieldStoryRuntime& a,const FieldStoryRuntime& b){
 check(storyStateFingerprint(a)==storyStateFingerprint(b),"Saved story fingerprint differs");
 for(unsigned i=0;i<64;i++){const auto& x=a.resources.characters()[i];const auto& y=b.resources.characters()[i];check(x.image==y.image&&x.palette==y.palette&&x.owners==y.owners&&bool(x.asset)==bool(y.asset),"Replayed registry/image owner differs");
 const auto& p=a.characterAnimations[i];const auto& q=b.characterAnimations[i];check(bool(p.data)==bool(q.data)&&p.textures==q.textures&&p.clock.sequence==q.clock.sequence&&p.clock.phase==q.clock.phase&&p.clock.rate==q.clock.rate&&p.clock.enabled==q.clock.enabled,"Replayed animation binding/clock differs");}
}
}
int main(int argc,char** argv){try{
 check(argc==3||argc==4,"Expected assets, reports and optional output folder");const std::filesystem::path root=argv[1],reports=argv[2],out=argc==4?argv[3]:"";const auto assets=storyAssetFingerprint(root);const auto constants=Bytes::load(root/"field_constant.dat");
 const auto old=readStoryCheckpoint(reports/"actor-appearance-stop-116.ffs"),prefix=readStoryCheckpoint(reports/"actor-appearance-before-116.ffs");check(old.runtime=="0.1.116"&&old.state==13836778143356707684ULL&&prefix.state==8352684290243191836ULL&&old.seed==1397051970,"Independent116 appearance captures");
 auto restore=[&](const StoryCheckpoint& c){StoryReplay load(c,assets,10,root,[&](auto& s){configure(s,root);});while(!load.step()){}return load.take();};
 auto s=restore(old);check(s->frame==5634&&s->mapId==400&&s->mapGeneration==13&&storyStateFingerprint(*s)==prefix.state&&!s->retainedBoundary,"Old complete failed tick must validate before rebuilding successful prefix");auto copy=restore(prefix);sameOwners(*s,*copy);
 auto bad=old;bad.state^=1;bool rejected=false;try{restore(bad);}catch(const std::exception&){rejected=true;}check(rejected,"Altered historical appearance partial must reject");
 StoryJournal journal=prefix.journal;auto cp=[&]{StoryCheckpoint c;c.seed=prefix.seed;c.assets=assets;c.layout=10;c.frame=s->frame;c.map=s->mapId;c.generation=s->mapGeneration;c.state=storyStateFingerprint(*s);c.journal=journal;c.boundary=s->retainedBoundary.value_or("");return c;};
 unsigned changes=0;const auto owner=s->scene.actorAppearance;
 s->scene.actorAppearance=[&](const FieldService& service){const int id=service.arguments.at(2);check(id==10||id==11,"Real gate appearance actor");const unsigned slot=unsigned(*s->actors->find(id));const auto before=s->actors->at(slot);const auto images=s->resources.characters();check(before[A::header40]==9&&before[A::anime]==1,"Original guard appearance before command");owner(service);const auto& a=s->actors->at(slot);const auto& animation=s->characterAnimations[slot];
 check(a[A::header40]==9&&a[A::anime]==2&&a[A::animeBase]==1&&a[A::look]==1&&a[A::previousLook]==1,"Actual guard must receive selected animation metadata");check(animation.data&&animation.data->sequences.size()==4&&animation.clock.sequence==2&&animation.clock.phase==0&&animation.clock.rate==float(constants.u8(0x4a+std::size_t(a.words[11])))/16,"Actual animation data/rate/reset ownership");
 check(animation.textures==std::vector<int>{44+a[A::image]}&&a[A::image]==before[A::image],"Animation-only packet must keep its texture");for(unsigned i=0;i<64;i++)check(images[i].image==s->resources.characters()[i].image&&images[i].owners==s->resources.characters()[i].owners,"Animation-only change must retain registry owners");
 ++changes;std::cout<<"APPEARANCE frame="<<s->frame<<" actor="<<id<<" slot="<<slot<<" sequence="<<animation.clock.sequence<<" texture="<<animation.textures[0]<<'\n';};
 auto tick=[&](unsigned keys=0){StoryInput a;a.keys=keys;a.confirm=keys==0x100000;journal.append(a);check(!applyStoryInput(*s,a).service,"Appearance continuation reached an unhandled service");};
 tick();check(changes==2&&s->frame==5635,"Both consecutive original appearance packets must complete");auto replay=restore(cp());sameOwners(*s,*replay);if(!out.empty())writeStoryCheckpoint(out/"actor-appearance-active-117.ffs",cp());
 const auto guard=*s->actors->find(10);const auto phase=s->characterAnimations[guard].clock.phase;check(!(s->actors->at(guard)[A::flags]&2),"Original guard selects a held pose");for(unsigned i=0;i<8;i++)tick();check(s->characterAnimations[guard].clock.phase==phase&&s->characterAnimations[guard].clock.sequence==2,"Held guard pose must retain its selected sequence and phase");
 replay=restore(cp());sameOwners(*s,*replay);bool name=false,ready=false;std::string boundary;
 for(unsigned i=0;i<2000&&boundary.empty();i++){
  if(s->canOpenFieldMenu()){ready=true;break;}
  if(!name&&s->scene.nameInput.active){name=true;replay=restore(cp());sameOwners(*s,*replay);if(!out.empty())writeStoryCheckpoint(out/"actor-appearance-name-117.ffs",cp());}
  const bool dialog=s->scene.message.active()||s->scene.nameInput.active||s->scene.helpInput.active||s->scene.sentences.awaitingInput()||s->loop->awaitingKey();
  try{tick(dialog&&s->frame%30==0?0x100000:0);}catch(const Unsupported& e){boundary=e.what();}
 }
 std::cout<<"CASTLE_CONTINUATION frame="<<s->frame<<" map="<<s->mapId<<" generation="<<s->mapGeneration<<" changes="<<changes<<" name="<<name<<" ready="<<ready<<" boundary="<<boundary<<" player="<<s->actors->at(0)[A::x]<<','<<s->actors->at(0)[A::y]<<'\n';
 check(changes==2&&name&&!ready&&s->frame==6202&&s->mapId==400&&s->mapGeneration==13&&boundary=="Jump destination needs native moving/turning queue evaluation","Real castle scene must reach its exact next owned-command boundary");
 const auto& last=s->loop->trace().back();std::cout<<"LAST_PACKET event="<<last.event<<" block="<<last.block<<" payload="<<last.sourceOffset<<'\n';
 for(unsigned i=0;i<64;i++)if(s->actors->at(i)[A::state]==4){const auto& a=s->actors->at(i);std::cout<<"ACTOR_QUEUE slot="<<i<<" id="<<a[A::id]<<" index="<<a[A::commandIndex]<<" count="<<a[A::commandCount]<<" action="<<a[A::action]<<" words=";for(int command:s->actors->commands(i))std::cout<<command<<',';std::cout<<'\n';}
 std::cout<<"NEXT frame="<<s->frame<<" map="<<s->mapId<<" generation="<<s->mapGeneration<<" boundary="<<boundary<<'\n';
 const auto final=cp();replay=restore(final);sameOwners(*s,*replay);if(!boundary.empty()){const auto state=storyStateFingerprint(*s);bool stopped=false;try{s->tick();}catch(const Unsupported& e){stopped=e.what()==boundary;}check(stopped&&storyStateFingerprint(*s)==state,"Retry must retain the next exact boundary");}
 const auto before=storyStateFingerprint(*s);renderFieldView(*s,constants);check(storyStateFingerprint(*s)==before,"Drawing actor appearance must remain read-only");
 if(!out.empty())writeStoryCheckpoint(out/"actor-appearance-next-117.ffs",final);return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
