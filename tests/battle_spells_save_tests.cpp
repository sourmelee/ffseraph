#include "field_story.h"
#include "story_save.h"
#include "battle_render.h"
#include "battle_message.h"
#include <iostream>
#include <set>
using namespace seraph;
namespace {
void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
void configure(FieldStoryRuntime& s,const std::filesystem::path& root){
    const auto messages=std::make_shared<StoryMessages>(storyMessages(Bytes::load(root/"msg0.msd"),1));
    const auto width=[](const std::string& t){return int(t.size())*10;};s.fieldStringWidth=width;
    s.scene.sentenceLayout=[&s,messages,width](int id,int w){return sentenceLines(fieldNameText(messages->records.at(id).text,s.names),w,width);};
    s.scene.messageLayout=[&s,messages,width](int bank,int id,int w){check(bank==0,"Original message bank");const auto& m=messages->records.at(id);return FieldMessageContent{sentenceLines(fieldNameText(m.text,s.names),w,width),fieldNameText(m.speaker,s.names)};};
}
void tick(FieldStoryRuntime& s,StoryJournal& j,unsigned key=0){StoryInput input;input.keys=key;input.confirm=key==0x100000;j.append(input);check(!applyStoryInput(s,input).service,"Unhandled service");}
StoryCheckpoint checkpoint(const FieldStoryRuntime& s,const StoryJournal& j,std::uint64_t assets){StoryCheckpoint c;c.assets=assets;c.layout=10;c.state=storyStateFingerprint(s);c.frame=s.frame;c.map=s.mapId;c.generation=s.mapGeneration;c.journal=j;return c;}
void replay(const FieldStoryRuntime& s,const StoryJournal& j,std::uint64_t assets,const std::filesystem::path& root){
    auto c=checkpoint(s,j,assets);StoryReplay restore(c,assets,10,root,[&](auto& r){configure(r,root);});while(!restore.step()){}auto copy=restore.take();
    check(storyStateFingerprint(*copy)==c.state,"Active command save must reconstruct all live owners");
}
unsigned commandInput(const FieldStoryRuntime& s,const std::string& desired){
    const auto v=s.battle.view();if(v.u8(0x7c4c))return s.frame%2==0?0x100000:0;
    if(!v.u8(0x6e0d)||v.i32(0x6e18)!=1||s.frame%2)return 0;
    const auto& rows=s.battleControls.rows[0];if(rows.values.empty())return 0;
    int target=-1;for(unsigned i=0;i<rows.values.size();++i)if(s.battleControls.commands.at(rows.values[i])[0]==desired)target=int(i);
    check(target>=0,"Requested original command missing");
    if(rows.cursor!=target)return rows.cursor<target?0x80000:0x20000;
    const int id=rows.values.at(target);return v.u8(0x6f84+unsigned(id))?0x100000:0;
}
}
int main(int argc,char** argv){try{
    check(argc==3,"Expected retail assets and archived spell reports");const std::filesystem::path root=argv[1],reports=argv[2];const auto assets=storyAssetFingerprint(root);
    auto old=readStoryCheckpoint(reports/"battle-spells-stop-113.ffs");const auto prefix=readStoryCheckpoint(reports/"battle-spells-before-113.ffs");
    check(old.state==9866144438831722742ULL&&prefix.state==14458346686501124476ULL,"Independently captured original 113 images");
    StoryReplay load(old,assets,10,root,[&](auto& r){configure(r,root);});while(!load.step()){}check(load.checkpoint().runtime==checkpointRuntime&&load.checkpoint().boundary.empty(),"113 spell boundary migration");auto s=load.take();auto journal=load.checkpoint().journal;
    check(storyStateFingerprint(*s)==prefix.state&&s->frame==prefix.frame,"Failed tick must validate, then rebuild original successful prefix");
    auto bad=old;bad.state^=1;bool rejected=false;try{StoryReplay wrong(bad,assets,10,root,[&](auto& r){configure(r,root);});while(!wrong.step()){}}catch(const std::exception&){rejected=true;}check(rejected,"Altered partial state must reject");
    const int mp=s->battle.actor(1).i32(0x38);tick(*s,journal,0x100000);tick(*s,journal);check(s->battle.view().i32(0x6e18)==2,"Migrated real White Magic selection");
    tick(*s,journal,0x400000);tick(*s,journal);check(s->battle.view().i32(0x6e18)==1&&!s->battle.actor(1).i32(0x4d0)&&s->battle.actor(1).i32(0x38)==mp,"Spell cancellation returns to commands without paying MP");
    replay(*s,journal,assets,root);std::cout<<"113 failed and prefix spell captures: exact partial validated, prefix rebuilt; tampered state rejected; real menu Back returns at "<<s->frame<<" with MP "<<mp<<"; cancelled save replay matched\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
