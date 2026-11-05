// Replay the player's retained Android stop using ordinary ticks/confirmation.
#include "story_save.h"
#include <fstream>
#include <iostream>
using namespace seraph;
namespace {
std::array<int,256> widths{};
void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
void configure(FieldStoryRuntime& s,const std::filesystem::path& root){
 auto messages=std::make_shared<StoryMessages>(storyMessages(Bytes::load(root/"msg0.msd"),1));
 const auto measure=[](const std::string& text){int n=0;for(unsigned char c:text)if(c!='\n')n+=widths[c];return n;};s.fieldStringWidth=measure;
 s.scene.sentenceLayout=[&s,messages,measure](int id,int w){return sentenceLines(fieldNameText(messages->records.at(id).text,s.names),w,measure);};
 s.scene.messageLayout=[&s,messages,measure](int bank,int id,int w){check(bank==0,"Message bank");const auto& m=messages->records.at(id);return FieldMessageContent{sentenceLines(fieldNameText(m.text,s.names),w,measure),fieldNameText(m.speaker,s.names)};};
}
std::unique_ptr<FieldStoryRuntime> replay(StoryCheckpoint c,const std::filesystem::path& root,StoryCheckpoint* verified=nullptr){
 StoryReplay r(c,storyAssetFingerprint(root),c.layout,root,[&](auto& s){configure(s,root);});while(!r.step()){}if(verified)*verified=r.checkpoint();return r.take();
}
}
int main(int argc,char** argv){try{
 check(argc==7,"Expected baseline/run assets/full-stop/before-stop/metrics/output");
 const std::filesystem::path root=argv[2],out=argv[6];const auto original=readStoryCheckpoint(argv[3]),before=readStoryCheckpoint(argv[4]);
 std::ifstream metrics(argv[5]);std::uint64_t layout;metrics>>layout;for(auto& w:widths)metrics>>w;check(bool(metrics)&&layout==original.layout,"Archived desktop widths");
 StoryCheckpoint c;auto s=replay(original,root,&c);std::filesystem::create_directories(out);
 if(std::string(argv[1])=="baseline"){
  check(c.boundary==original.boundary&&c.frame==original.frame&&s->retainedBoundary==original.boundary,"Frozen core must reproduce the complete original failure");
  std::ofstream result(out/"baseline.json");result<<"{\"frame\":"<<s->frame<<",\"map\":"<<s->mapId<<",\"generation\":"<<s->mapGeneration<<",\"state\":"<<storyStateFingerprint(*s)<<",\"retained_original_stop\":true}\n";return 0;
 }
 check(std::string(argv[1])=="run"&&c.boundary.empty()&&c.journal.ticks+1==original.journal.ticks,"Upgrade must verify full failure then rebuild only its successful prefix");
 auto prefix=replay(before,root);check(storyStateFingerprint(*s)==storyStateFingerprint(*prefix),"Independent before checkpoint differs from upgraded prefix");prefix.reset();
 auto altered=original;altered.state^=1;bool rejected=false;try{auto bad=replay(altered,root);}catch(const std::exception&){rejected=true;}check(rejected,"Tampered original failure bypassed verification");
 StoryJournal journal=c.journal;
 const auto save=[&]{auto a=c;a.runtime=checkpointRuntime;a.savedAt=0;a.frame=s->frame;a.map=s->mapId;a.generation=s->mapGeneration;a.state=storyStateFingerprint(*s);a.journal=journal;a.boundary=s->retainedBoundary.value_or("");return a;};
 unsigned replayProofs=0;const auto capture=[&](const std::string& name){const auto a=save();writeStoryCheckpoint(out/(name+".ffs"),a);auto again=replay(a,root);check(storyStateFingerprint(*again)==a.state,"Result checkpoint replay");auto bad=a;bad.state^=1;bool no=false;try{auto wrong=replay(bad,root);}catch(const std::exception&){no=true;}check(no,"Result tamper accepted");++replayProofs;};
 const auto tick=[&](bool confirm=false){StoryInput a;a.confirm=confirm;a.keys=confirm?0x100000U:0;journal.append(a);check(!applyStoryInput(*s,a).service,"Unexpected field service");};
 capture("before");const auto oldBag=*s->banks.inventory;const auto rng=s->battlePersistent.random.used();
 tick();check(s->battle.view().i32(0x6dec)==3&&s->battle.view().i32(0x6de8)==2,"Victory must request item scene");
 check(s->banks.inventory->counts==oldBag.counts,"Drops granted before result entry");
 tick();check(s->battle.view().i32(0x6de8)==3&&s->battle.view().i32(0x6df4)==2&&s->battle.view().i32(0x40)==6,"Original result entry");capture("entry");
 const auto granted=*s->banks.inventory;const auto scheduler=s->battleMain.gateCalls;const auto screen=s->battle.view().u32(0xa8);const auto duration=s->battle.view().i32(0xbc);
 check(granted.counts!=oldBag.counts,"Retained fight did not grant its drops");
 for(int i=0;i<6;++i){tick();check(s->banks.inventory->counts==granted.counts&&s->banks.inventory->slots==granted.slots&&s->battleMain.gateCalls==scheduler&&s->battle.view().i32(0x6df8)==0&&s->battle.view().u32(0xa8)==screen&&s->battle.view().i32(0xbc)==duration,"Result wait changed scheduler/screen/bag ownership");}
 tick(true);check(s->battle.view().i32(0x6df8)==24&&!s->battle.view().u8(0x38),"Confirmation must begin same-frame fade");capture("dismissed");
 for(int i=0;i<80&&!s->canOpenFieldMenu();++i)tick();
 check(s->canOpenFieldMenu()&&s->battleGame.current==3&&s->mapId==before.map&&s->mapGeneration==before.generation+1,"Victory did not return to the same field");
 check(s->banks.inventory->counts==granted.counts&&s->banks.inventory->slots==granted.slots,"EndBattle granted twice or lost inventory");
 capture("returned");
 std::ofstream result(out/"result.json");result<<"{\n  \"runtime\":\""<<checkpointRuntime<<"\",\n  \"source_frame\":"<<original.frame<<",\n  \"source_map\":"<<before.map<<",\n  \"source_generation\":"<<before.generation<<",\n  \"returned_frame\":"<<s->frame<<",\n  \"returned_generation\":"<<s->mapGeneration<<",\n  \"replay_and_tamper_proofs\":"<<replayProofs<<",\n  \"full_archived_failure_verified\":true,\n  \"independent_prefix_equal\":true,\n  \"archived_tamper_rejected\":true,\n  \"result_wait_omits_battle_main\":true,\n  \"field_control_restored\":true,\n  \"state_injection\":false,\n  \"player_save_writes\":false,\n  \"story_advancement\":false,\n  \"entry_rng_draws\":"<<rng<<",\n  \"returned_rng_draws\":"<<s->battlePersistent.random.used()<<",\n  \"drops\":[";
 bool first=true;for(unsigned k=0;k<10;++k){const int id=s->battle.view().i32(0x7e30+4*k),n=s->battle.view().i32(0x7e58+4*k);if(id<=0||n<=0)continue;if(!first)result<<',';first=false;result<<"{\"slot\":"<<k<<",\"id\":"<<id<<",\"count\":"<<n<<",\"before\":"<<oldBag.counts[oldBag.activeBag][id]<<",\"after\":"<<granted.counts[granted.activeBag][id]<<'}';}result<<"]\n}\n";
 std::cout<<"Retained item stop recovered to field "<<s->frame<<"/map"<<s->mapId<<"/gen"<<s->mapGeneration<<" with four deterministic checkpoints\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
