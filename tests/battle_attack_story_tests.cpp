#include "field_story.h"
#include "battle_render.h"
#include <iostream>
#include <set>
using namespace seraph;
void require(bool ok,const char* reason) {if(!ok) throw std::runtime_error(reason);}
int main(int argc,char** argv) {
 try {
  if(argc!=2) throw std::runtime_error("Expected retail assets");
  FieldStoryRuntime s(argv[1]);const auto root=std::filesystem::path(argv[1]);
  const auto messages=storyMessages(Bytes::load(root/"msg0.msd"),1);
  s.scene.sentenceLayout=[&](int id,int w){return sentenceLines(fieldNameText(messages.records.at(id).text,s.names),w,[](const auto& t){return int(t.size())*10;});};
  s.scene.messageLayout=[&](int bank,int id,int w){if(bank) throw std::runtime_error("message bank");const auto& m=messages.records.at(id);return FieldMessageContent{sentenceLines(fieldNameText(m.text,s.names),w,[](const auto& t){return int(t.size())*10;}),fieldNameText(m.speaker,s.names)};};
  const std::set<unsigned> inputs{533,700,800,1360,2000,2200,3000,3200,3600,3800,4000,4200};
  unsigned swingFrames=0,draws=0;bool stopped=false;
  for(unsigned t=0;t<10000;++t) {
   try {const bool key=inputs.count(t)!=0;
    if(s.frame==4358) s.scene.soundEffectReservation=FieldSoundEffectReservation{77,2,true,false};
    s.tick(key?0x100000:0,key);
    if(s.frame>=4357 && s.frame<4370) {
     const auto words=s.battle.words;const auto rng=s.battlePersistent.random.used();
     const auto out=renderBattleStory(s,prepareBattleRenderAssets(s),BattleRenderMode::startupInspection);
     if(words!=s.battle.words || rng!=s.battlePersistent.random.used()) throw std::runtime_error("Drawing changed combat state");
     ++draws;
     if(s.frame>=4359 && s.frame<=4367) {
      ++swingFrames;require(s.scene.effects->active.size()==2 && s.scene.effects->animationPool.used.size()==2 && s.resources.effectReferenceCount(35)==1,"Actual swing controller/weapon reference ownership");
      require(s.battle.actor(0).i32(0x30)==71 && s.battle.actor(0).i32(0xc8)==-8 && s.battlePersistent.random.used()==5,"Animation changed pending damage or consumed combat RNG");
      require(s.battleModels[5].clock.sequence==(s.frame<4363?4:10),"Original sword wind-up/swing sequence");
     }
     std::cout<<"FRAME "<<s.frame<<" fx="<<s.scene.effects->active.size()<<" anm="<<s.scene.effects->animationPool.used.size()<<" weaponrefs="<<s.resources.effectReferenceCount(35)<<" enemypos="<<s.battleModels[5].placement.current[0]<<','<<s.battleModels[5].placement.current[1]<<" pose="<<s.battleModels[5].clock.sequence<<" clock="<<s.battleModels[5].clock.phase<<'\n';
    }
   }
   catch(const Unsupported& e) {require(std::string(e.what()).find("BattleScadule requires DamageActionExec")!=std::string::npos,"Unexpected live attack boundary");std::cout<<"BOUNDARY "<<s.frame<<" "<<e.what()<<'\n';stopped=true;break;}
  }
  auto v=s.battle.view();
  require(stopped && s.frame==4369 && s.mapId==300 && s.mapGeneration==9 && s.battleGame.current==4 && swingFrames==9 && draws==13,"Live opening did not complete the original swing corridor");
  require(s.battleEffects.played==2 && s.battleEffects.executed==20 && s.battleEffects.released==2 && s.battleEffects.bindings.empty() && s.scene.effects->active.empty() && s.scene.effects->animationPool.used.empty(),"Temporary effect/animation ownership leaked");
  require(s.battleEffects.history==std::vector<std::array<int,3>>{{2,4,255},{4,2,254}} && s.scene.effects->objectPool.used==std::vector<int>{31,30},"Original motion/impact resource or borrowed actor provenance");
  require(!s.resources.effectImage(35) && !s.resources.effectImage(36) && !s.resources.palette.controllers.texture(35).valid && !s.resources.palette.controllers.texture(36).valid && s.resources.palette.controllers.texture(14).valid && s.resources.palette.controllers.texture(19).valid,"Effect release damaged actor textures or leaked temporary images");
  require(v.u16(0x7db0)==0x101 && s.battle.actor(0).i32(0x30)==71 && s.battle.actor(0).i32(0xc8)==-8 && !s.battle.actor(0).i32(0xcc) && s.battle.actor(0).u64(0x4f0)==6 && s.battle.actor(0).i32(0x4f8)==1 && s.battle.actor(0).u32(0x1a4)==257,"Real attacker/command/pending hit must reach the deferred commit unchanged");
  require(s.battle.actor(5).i32(0x608)==0 && s.battle.actor(5).i32(0x508)==18 && s.battle.actor(5).i32(0x510)==1 && !s.battle.actor(5).i32(0x528) && v.u32(0x8130)==3 && s.battleScriptRuntime.instructions==38 && s.battleScriptRuntime.cursor==6827,"Nested action popped incorrectly or script resumed too early");
  const auto script=Bytes::load(root/"bsc.dat");
  require(script.u8(6827)==0x0b && script.u8(6828)==1 && script.u8(6829)==0 && script.u8(6830)==0 && script.u8(6831)==0,"Retained next packet is the actual SELECT party zero, not opcode52");
  require(s.scene.soundEffectReservation && s.scene.soundEffectReservation->id==77 && s.scene.secondarySoundEffectReservation && s.scene.secondarySoundEffectReservation->id==19 && s.scene.secondarySoundEffectReservation->pending,"Effect ReserveSE2 must preserve independent primary sound reservation");
  const auto retained=s.battle.words;const auto rng=s.battlePersistent.random.used();
  try{s.tick();throw std::runtime_error("Retained attack resumed");}catch(const Unsupported&){}
  require(retained==s.battle.words && rng==s.battlePersistent.random.used(),"Retained retry changed combat");
  for(unsigned slot:{0U,5U}) {const auto a=s.battle.actor(slot);std::cout<<"ACTOR "<<slot;
   for(unsigned p:{0x30U,0x38U,0xb4U,0xb8U,0xbcU,0xc8U,0xccU,0x17cU,0x1a4U,0x508U,0x510U,0x528U,0x530U,0x534U,0x608U}) std::cout<<" "<<std::hex<<p<<"="<<std::dec<<a.i32(p);
   std::cout<<" flip="<<s.battleModels[slot].presentation.flip<<" pcolor="<<s.battleModels[slot].presentation.color<<" exec="<<(slot==0?s.battleInit.playerBeforeModel->executions:s.battleEnemies.objects[0]->executions)<<" clock="<<s.battleModels[slot].clock.phase<<" pos="<<s.battleModels[slot].placement.current[0]<<','<<s.battleModels[slot].placement.current[1]<<'\n';}
  std::cout<<"RNG="<<s.battlePersistent.random.used()<<" main="<<s.battleMain.completedFrames<<" gates="<<s.battleMain.gateCalls<<" passes="<<s.battleSchedulerStart.passes<<" wait="<<v.u32(0x7df4)<<" seq="<<v.u32(0x8130)<<'\n';
  const auto item=s.battlePersistent.items.at(20).view();for(unsigned p:{0x4eU,0x50U,0x56U,0x58U,0x5aU}) std::cout<<"ITEM20 "<<std::hex<<p<<"="<<std::dec<<item.i16(p)<<'\n';
  std::cout<<"1 real New Game attack corridor, 0 failures; 13 read-only battle renders; 9 displayed swing frames\n";
  return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
