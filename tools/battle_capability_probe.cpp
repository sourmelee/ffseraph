// Read-only census companion to battle_execution_sweep.cpp. Constructed leaf
// and BSC entry contexts are diagnostics, never live execution/conformance.
#include "story_save.h"
#include "battle_effects.h"
#include "battle_equipment.h"
#include "battle_spells.h"
#include "battle_script_physical.h"
#include "battle_script_revival.h"
#include <fstream>
#include <iomanip>
#include <iostream>
#include <set>
#include <sstream>
using namespace seraph;
namespace {
std::vector<int> replayWidths;
std::string quote(const std::string& s){std::ostringstream o;o<<'"';for(unsigned char c:s){if(c=='"'||c=='\\')o<<'\\'<<c;else if(c<32)o<<"\\u"<<std::hex<<std::setw(4)<<std::setfill('0')<<unsigned(c)<<std::dec;else o<<c;}return o.str()+'"';}
struct Service:std::exception{std::string name;explicit Service(std::string n):name(std::move(n)){}const char* what()const noexcept override{return name.c_str();}};
void configure(FieldStoryRuntime& s,const std::filesystem::path& root){
 auto messages=std::make_shared<StoryMessages>(storyMessages(Bytes::load(root/"msg0.msd"),1));
 const auto width=[](const std::string& t){if(replayWidths.empty())return int(t.size())*10;int n=0;for(unsigned char c:t)if(c!='\n')n+=replayWidths.at(c);return n;};s.fieldStringWidth=width;
 s.scene.sentenceLayout=[&s,messages,width](int id,int w){return sentenceLines(fieldNameText(messages->records.at(id).text,s.names),w,width);};
 s.scene.messageLayout=[&s,messages,width](int bank,int id,int w){if(bank!=0)throw std::runtime_error("message bank");const auto& m=messages->records.at(id);return FieldMessageContent{sentenceLines(fieldNameText(m.text,s.names),w,width),fieldNameText(m.speaker,s.names)};};
}
void weaponStatusEffects(FieldStoryRuntime& s,const std::filesystem::path& root,const std::filesystem::path& output){
 std::ofstream out(output);
 out<<"{\"scope\":\"Isolated retail target effects\",\"cases\":[";
 unsigned cases=0;
 auto& effects=*s.scene.effects;
 for(const auto& [spell,record]:s.battlePersistent.magic){
  const auto magic=record.view();
  if(!battleWeaponStatusMagicFamily(magic))continue;
  const std::array<std::size_t,3> before{effects.objectPool.used.size(),effects.animationPool.used.size(),effects.controllerPool.used.size()};
  const int entry=magic.i16(0x46)-1;
  const int id=s.battleEffects.play(root,effects,s.resources,s.battle,s.battlePersistent,s.battleModels,
      4,entry,5,1,magic.u8(0x4e),7,s.battle.actor(5).i32(0x17c));
  if(id<0)throw std::runtime_error("Weapon status effect allocation failed");
  const int duration=effects.controllers[id].duration;
  unsigned frames=0,pixels=0;
  while(!s.battleEffects.bindings.empty()&&frames<1000){
   s.battleEffects.exec(effects,s.resources,s.battle,s.battleModels,[](int){});
   if(s.battleEffects.bindings.count(id)&&(frames==0||int(frames)==duration/2||int(frames)==duration-2)){
    ImagePixels image{640,384,std::vector<std::uint8_t>(640*384*4)};
    s.battleEffects.draw(id,image,effects,s.resources);
    for(std::size_t at=3;at<image.rgba.size();at+=4)pixels+=image.rgba[at]!=0;
   }
   ++frames;
  }
  const std::array<std::size_t,3> after{effects.objectPool.used.size(),effects.animationPool.used.size(),effects.controllerPool.used.size()};
  if(!s.battleEffects.bindings.empty()||!pixels||before!=after)throw std::runtime_error("Weapon status effect draw or cleanup failed");
  if(cases++)out<<',';
  out<<"{\"spell\":"<<spell<<",\"entry\":"<<entry<<",\"executed_frames\":"<<frames<<",\"nontransparent_sample_pixels\":"<<pixels<<",\"owners_restored\":true}";
 }
 out<<"]}\n";
 if(!out||cases!=15)throw std::runtime_error("Incomplete retail weapon status asset proof");
 std::cout<<cases<<" retail weapon status effects drew and released their owners\n";
}
}
int main(int argc,char** argv){try{
 if(argc!=5&&argc!=7&&argc!=8)throw std::runtime_error("Expected assets, menu checkpoint, requests, JSONL output; optional story checkpoint, metrics and probe mode");
 if(argc==5&&std::string(argv[1])=="weapon-status-effects"){
  const std::filesystem::path root=argv[2];
  const auto c=readStoryCheckpoint(argv[3]);
  if(storyAssetFingerprint(root)!=c.assets)throw std::runtime_error("complete retail asset fingerprint mismatch");
  StoryReplay replay(c,c.assets,10,root,[&](auto& s){configure(s,root);});
  while(!replay.step()){}
  weaponStatusEffects(*replay.take(),root,argv[4]);
  return 0;
 }
 const std::string probeMode=argc==8?argv[7]:"";
 const bool sharedAction=probeMode=="shared-action";
 const bool genericEscape=sharedAction||probeMode=="generic-escape";
 const bool genericFormula=genericEscape||probeMode=="generic-formula";
 const bool genericPartyAttack=genericFormula||probeMode=="generic-party-attack";
 const bool genericSteal=genericPartyAttack||probeMode=="generic-steal";
 const bool genericPresentation=genericSteal||probeMode=="generic-presentation";
 const bool genericTargets=genericPresentation||probeMode=="generic-targets";
 if(argc==8&&!genericTargets)throw std::runtime_error("Unknown battle probe mode");
 const std::filesystem::path root=argv[1];const auto c=readStoryCheckpoint(argv[2]);
 const auto localized=genericPresentation?Bytes::load(root/"system_message.msd"):Bytes{};
 const auto messages=genericPresentation?battleScriptMessages(localized,1):std::vector<std::string>{};
 const auto items=genericSteal?battleLocalizedSection(localized,0x1c,2,1):std::vector<std::vector<std::string>>{};
 if(storyAssetFingerprint(root)!=c.assets)throw std::runtime_error("complete retail asset fingerprint mismatch");
 StoryReplay replay(c,c.assets,c.layout,root,[&](auto& s){configure(s,root);});while(!replay.step()){}auto source=replay.take();
 if(storyStateFingerprint(*source)!=c.state)throw std::runtime_error("source replay mismatch");
 const auto sourceFingerprint=storyStateFingerprint(*source);
 std::ifstream requests(argv[3]);std::ofstream out(argv[4]);if(!requests||!out)throw std::runtime_error("census file open");
 std::string kind;int bank,id,mode,profile;unsigned cases=0;
 while(requests>>kind>>bank>>id>>mode>>profile){
  BattleState b=static_cast<const BattleState&>(source->battle);auto g=source->battlePersistent;
  std::string status,reason;unsigned rng=0;std::size_t pc=0;int opcode=-1;unsigned completed=0;
  std::optional<FieldSoundEffectReservation> secondarySound;
  bool unchanged=false;g.random.source([&]()->std::uint32_t{++rng;if(kind=="spell")throw Service("RNG boundary");return 0x12345678U;});
  if(kind=="spell"){
   auto a=b.actor(0);a.put32(0x608,0);a.put32(0x508,2);a.put32(0x510,0);a.put32(0x46c,id);a.put32(0x468,mode);
   const auto before=b.words;const auto members=g.members;
   BattleActionServices action;action.flashPalette=[](unsigned){throw Service("StartFlushPalette");};action.restoreStatusPalette=[](unsigned){throw Service("SetStatusPal");};action.setAnimation=[](unsigned,int){throw Service("SetAnimeID");};
   BattleSpellServices effects;effects.message=[](const std::string&,int,int){throw Service("spell message");};
   try{execBattleSpellAction(b,g,5,0,action,effects);status="leaf-returned";}
   catch(const Service& e){status="entered-family-service";reason=e.what();}
   catch(const Unsupported& e){status="unsupported";reason=e.what();}
   catch(const std::exception& e){status="context-error";reason=e.what();}
   unchanged=before==b.words&&rng==0;for(const auto& [n,m]:members)unchanged&=m.words==g.members.at(n).words;
  }else if(kind=="command"){
   // Isolate ChrActionStart's dispatch phase; menu/Fusion/payment are separate
   // surfaces. Never skip a scheduler wait to claim a completed command.
   auto a=b.actor(0);a.put8(0x504,1);a.put32(0x608,0);a.put32(0x508,10);a.put32(0x50c,0);a.put32(0x510,3);a.put32(0x418,id);
   auto image=b.view();image.put32(0x8130,0);image.put32(0x8134,1);image.put32(0x8138,0);image.put32(0x6ce8,0);image.put32(0x7df4,0);
   for(unsigned i=1;i<13;++i)image.put32(0x8138+4*i,UINT32_MAX);
   BattleActionServices services;services.startScript=[](unsigned,unsigned,unsigned,int n){throw Service("bank1 script handoff "+std::to_string(n));};
   services.hideStatus=[](unsigned){throw Service("scene hide status");};
   try{execBattleCharacterActions(b,g,5,services);status="command-child-dispatched";}
   catch(const Service& e){status="scene-dependency";reason=e.what();}
   catch(const Unsupported& e){status="unsupported";reason=e.what();}
   catch(const std::exception& e){status="context-error";reason=e.what();}
  }else if(kind=="script"){
   // Synthetic entry setup, using copied real actors/tables. No live state,
   // callbacks, saves or journal are modified. Profiles exercise HP/KO branches.
   b.view().put32(0x81c0,UINT32_MAX);b.view().put32(0x8134,0);b.view().put32(0x7df4,0);
   const unsigned owner=bank==0?5:0;auto a=b.actor(owner);a.put32(0x41c,0);a.put32(0x434,bank==0?0:4);a.put64(0x448,battleActorHandle(bank==0?0:5));
   if(profile==1){a.put32(0x30,1);a.put32(0x19c,5);b.actor(1).put32(0xb4,b.actor(1).u32(0xb4)|0x80U);b.actor(1).put32(0x30,0);}
   if(profile==2){a.put32(0x19c,20);a.put32(0x1a4,0x182);a.put32(0xb4,a.u32(0xb4)|0x400U);}
   auto money=source->scene.money;
   std::optional<FieldItemInventory> bag;
   BattleScriptRuntimeWork work;BattleScriptVisualServices v;v.actorFields=true;v.genericTargets=genericTargets;v.partyAttack=genericPartyAttack;
   v.formulaAttack=genericFormula;v.retainScalarBoundary=!genericFormula;
   if(money)v.money=&*money;
   if(genericSteal){
    v.steal=true;
    if(source->banks.inventory){
     bag=*source->banks.inventory;
     v.addItem=[&](int item,int count){addEquipmentInventoryItem(*bag,g,item,count);};
    }
   }
   if(genericPresentation){
    v.shake=true;
    v.topMessageText=[&](int message){
     if(message<0||std::size_t(message)>=messages.size())throw Unsupported("BSC top-message ID outside the localized table");
     BattleResultTextReferences result;
     if(genericSteal){
      result.scriptValue=[&](int key){return battleScriptOtherValue(b,5,v.money,key);};
      result.item=[&](int id){
       if(id<0||std::size_t(id)>=items.size())throw Unsupported("BSC result item ID outside the localized table");
       return items[std::size_t(id)][0];
      };
     }
     return fieldBattleText(messages[std::size_t(message)],source->names,[&](int id){return battleScriptVariable(b,id);},result);
    };
    v.secondarySound=[&](unsigned sound){secondarySound=FieldSoundEffectReservation{int(sound),2,true,false};};
   }
   v.cursorEnemyTarget=[&]()->std::optional<unsigned>{const auto ids=battleTargetIDs(b,5,4,4,source->battleModels);return !ids.empty()&&ids.front()>=0?std::optional<unsigned>(unsigned(ids.front())):std::nullopt;};
   // Bind the same exact frame predicates as field_story.cpp. Scene services
   // stop explicitly at the first dependency; they are never silently mocked.
   try{
    if(!startNativeBattleScript(b,source->battleScene.script,unsigned(bank),owner,mode,id)){status="absent-hook";}
    else{
     v.scriptedRevival=isMegaRaiseScriptFrame(b,source->battleScene.script);v.scriptedPhysical=battlePhysicalScriptFrame(b,source->battleScene.script);v.scriptedStrikes=battleStrikeScriptFrame(b,source->battleScene.script);v.boostJump=battleBoostJumpScriptFrame(b,source->battleScene.script);v.dragoonJump=battleDragoonJumpScriptFrame(b,source->battleScene.script);
     v.formulaRecovery=genericFormula&&battleScriptRecoveryFrame(b,source->battleScene.script);
     v.scriptEscape=genericEscape&&battleScriptEscapeFrame(b,source->battleScene.script);
     v.sharedAction=sharedAction&&battleSharedActionScriptFrame(b,source->battleScene.script);
     v.animation=[](int,unsigned,bool){throw Service("scene animation");};v.paletteFade=[](int,unsigned,unsigned,unsigned,unsigned,bool){throw Service("scene palette fade");};v.paletteNormal=[](int,unsigned){throw Service("scene palette restore");};
     v.effect=[](int,int,unsigned,bool,unsigned,int,unsigned,unsigned){throw Service("scene effect");};v.paletteEffect=[](int,unsigned,unsigned,unsigned){throw Service("scene palette effect");};v.actorOrder=[](int,unsigned){throw Service("scene actor order");};v.commandChange=[](int,unsigned)->bool{throw Service("scene command handoff");};v.waitAnimation=[](unsigned){throw Service("scene wait animation");};
     execNativeBattleScript(work,b,source->battleScene.script,g,5,[&](const char*){if(work.trace.size()>4096)throw Service("instruction budget");},[]{throw Service("enemy position update");},[](unsigned){throw Service("ATB wait initialization");},v);
     status=b.view().i32(0x81c0)<0?"returned-in-context":"yielded-needs-scene";
    }
   }catch(const Service& e){status="scene-dependency";reason=e.what();}
   catch(const Unsupported& e){status="unsupported";reason=e.what();}
   catch(const std::exception& e){status="context-error";reason=e.what();}
   completed=work.instructions;pc=work.cursor;if(!work.trace.empty())opcode=int(work.trace.back().opcode);
  }else throw std::runtime_error("Unknown census request");
  out<<"{\"kind\":"<<quote(kind)<<",\"bank\":"<<bank<<",\"id\":"<<id<<",\"mode\":"<<mode<<",\"profile\":"<<profile<<",\"status\":"<<quote(status)<<",\"reason\":"<<quote(reason)<<",\"pc\":"<<pc<<",\"opcode\":"<<opcode<<",\"completed_packets\":"<<completed<<",\"rng_draws\":"<<rng<<",\"unchanged\":"<<(unchanged?"true":"false");
  if(secondarySound)out<<",\"secondary_sound\":"<<secondarySound->id;
  out<<"}\n";++cases;
 }
 if(!requests.eof()||!out)throw std::runtime_error("census request/output error");
 if(storyStateFingerprint(*source)!=sourceFingerprint)throw std::runtime_error("isolated probes changed source");
 if(argc>=7){
  std::ifstream metrics(argv[6]);std::uint64_t layout;metrics>>layout;replayWidths.resize(256);for(auto& w:replayWidths)metrics>>w;
  const auto story=readStoryCheckpoint(argv[5]);if(!metrics||layout!=story.layout)throw std::runtime_error("story replay metrics");
  FieldStoryRuntime* current=nullptr;StoryReplay route(story,story.assets,story.layout,root,[&](auto& s){configure(s,root);current=&s;});
  std::set<int> maps,formations,commands,magic;unsigned samples=0;
  auto sample=[&]{if(!current)return;++samples;maps.insert(current->mapId);if(current->battleGame.current==4){formations.insert(current->battle.view().i32(0x7dc4));for(unsigned k=0;k<13;++k){auto a=current->battle.actor(k);if(a.u8(0)&&a.u8(0x504)){commands.insert(a.i32(0x418));if(a.i32(0x468)==1)magic.insert(a.i32(0x46c));}}}};
  while(!route.step(1))sample();sample();auto end=route.take();
  if(storyStateFingerprint(*end)!=story.state)throw std::runtime_error("story fingerprint mismatch");
  auto array=[](std::ostream& o,const std::set<int>& values){o<<'[';bool comma=false;for(int n:values){if(comma)o<<',';comma=true;o<<n;}o<<']';};
  std::ofstream summary(std::filesystem::path(argv[4]).parent_path()/"story-metrics.json");
  summary<<"{\"frame\":"<<end->frame<<",\"map\":"<<end->mapId<<",\"generation\":"<<end->mapGeneration<<",\"samples\":"<<samples<<",\"field_maps\":";array(summary,maps);
  summary<<",\"battle_formations\":";array(summary,formations);summary<<",\"observed_active_command_ids\":";array(summary,commands);summary<<",\"observed_active_magic_ids\":";array(summary,magic);
  summary<<",\"field_menu_available_at_exact_frame\":"<<(end->canOpenFieldMenu()?"true":"false")<<",\"player_motion_action\":"<<end->actors->at(0)[FieldActor::action]<<",\"retained_boundary\":"<<quote(end->retainedBoundary.value_or(""))<<",\"journal_input_kinds\":[";std::set<int> kinds;for(const auto& i:story.journal.inputs)kinds.insert(int(i.kind));bool comma=false;for(int k:kinds){if(comma)summary<<',';comma=true;summary<<k;}summary<<"]}\n";
  if(!summary)throw std::runtime_error("story metrics write");
 }
 std::cout<<cases<<" isolated census probes; source replay verified and unchanged\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
