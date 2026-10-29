#include "battle_memorandom_live_helpers.h"
#include "debug_profile.h"
#include "field_collision.h"
bool moving(const FieldActor& a){return a[FieldActor::action]>=0&&a[FieldActor::action]<9&&((1U<<a[FieldActor::action])&0x196U)&&a[FieldActor::elapsed]<a[FieldActor::duration];}
bool safeDirection(const FieldStoryRuntime& s,unsigned direction){
 const auto collision=s.actors->collision(s.map,s.chipAttributes);const auto events=[&](FieldCell cell){return fieldAppearingEventAt(s.local,collision,cell,[&](const auto& e){return fieldEventAppears(e,s.banks);});};
 if(fieldMovePass(s.map,s.chipAttributes,collision,0,0,direction,events)!=FieldPass::open)return false;
 constexpr int dx[]{0,0,-1,1},dy[]{-1,1,0,0};const auto& a=s.actors->at(0);const int x=a[FieldActor::x]+dx[direction],y=a[FieldActor::y]+dy[direction];
 return fieldRangeTriggers(s.local,s.banks,a[FieldActor::layer],x,y,true,false).empty()&&!(fieldCellCollision(s.map,s.chipAttributes,unsigned(a[FieldActor::layer]),x,y).effects&0x10U);
}
int main(int argc,char** argv){try{
 std::cout<<std::unitbuf;check(argc==4,"Expected assets/reports/output");const std::filesystem::path root=argv[1],reports=argv[2],out=argv[3];std::filesystem::create_directories(out);
 Session session(readStoryCheckpoint(reports/"debug-party-return-122.ffs"),root,out);auto& s=*session.s;
 const auto bag=s.banks.inventory->counts;const auto nacht=s.battlePersistent.members.at(4).words;const auto rng=s.randomDraws;
 StoryInput setup;setup.kind=StoryInput::Kind::debugMemorandomLoadout;session.journal.append(setup);applyStoryInput(s,setup);
 check(s.debugProfile==3&&s.battlePersistent.members.at(0).view().u8(0x34)==13&&s.battlePersistent.configCommandMemory==1,"Separate original Memorist and remembered-cursor setup");
 check(s.banks.inventory->counts==bag&&s.battlePersistent.members.at(4).words==nacht&&s.randomDraws==rng,"Preparation preserves inventory, Nacht and RNG");session.save("memorandom-prepared-149");
 auto press=[&](unsigned key){session.tick(key);session.tick();};StoryInput open;open.kind=StoryInput::Kind::fieldMenuEquipmentAuto;session.journal.append(open);applyStoryInput(s,open);
 for(unsigned i=0;i<30&&(!s.fieldMenu.active()||s.fieldMenu.state.view().i32(4)!=1);++i)session.tick();
 press(down);press(down);press(confirm);press(confirm);check(s.fieldMenu.state.view().i32(0x10)==5,"Actual equipment screen");press(0x800);check(s.fieldMenu.notice=="Equipment removed.","Remove Sol's automatic-status gear");press(0x200);check(s.fieldMenu.state.view().i32(0x38)==1,"Select Nacht");press(0x800);check(s.fieldMenu.notice=="Equipment removed.","Remove Nacht's automatic-status gear");
 press(0x400000);press(0x400000);for(unsigned i=0;i<25;++i)session.tick();check(s.canOpenFieldMenu(),"Controllable field");session.save("memorandom-equipped-149");
 std::optional<unsigned> pending,last;for(unsigned i=0;i<3000&&s.battleGame.current!=4;++i){unsigned key=0;
  if(s.canOpenFieldMenu()&&!moving(s.actors->at(0))){if(!pending){const auto pref=last?std::array<unsigned,4>{*last^1U,3,1,0}:std::array<unsigned,4>{3,1,2,0};for(unsigned d:pref)if(safeDirection(s,d)){pending=d;break;}check(bool(pending),"Collision-safe adjacent tile");}constexpr unsigned keys[]{up,down,left,right};key=keys[*pending];}
  session.tick(key);if(pending&&moving(s.actors->at(0))){last=pending;pending.reset();}}
 check(s.battleGame.current==4,"Walking enters real encounter");session.save("memorandom-encounter-149");
 bool ordinary=false,memo=false,stopped=false,menuSaved=false;try{for(unsigned i=0;i<6000;++i){unsigned key=0;const auto v=s.battle.view();const auto owner=menuActor(s);
  if(i%2==0&&owner&&v.u8(0x6e0d)&&v.i32(0x6e18)==1&&v.i32(0x6e30)<=0){
   if(v.u8(0x7c4c))key=targetKey(s,int(*owner));
   else if(*owner==0){if(!menuSaved){session.save("memorandom-menu-149");menuSaved=true;}
    if(s.battle.actor(0).u32(0xc0)&0x40000000U){if(!memo){memo=true;session.save("memorandom-random-menu-149");}key=commandKey(s,4);}else key=commandKey(s,ordinary?34:3);
   }else key=commandKey(s,s.battlePersistent.members.at(4).view().i16(0x494)==3?4:3);}
  session.tick(key);if(!ordinary&&s.battlePersistent.members.at(0).view().i16(0x494)==3){ordinary=true;session.save("memorandom-ordinary-memory-149");}
 }throw std::runtime_error("Memorandom capture cap");}catch(const Unsupported& e){std::cout<<"ORIGINAL frame="<<s.frame<<" boundary="<<e.what()<<'\n';check(std::string(e.what())=="EndBattleMenu Memorandom memory source/model discrepancy","Exact original discrepancy");stopped=true;}
 check(stopped&&ordinary&&memo&&s.battlePersistent.members.at(0).view().i16(0x494)==3,"Original stop preserves the previous ordinary command");std::cout<<"MEMORY command="<<s.battlePersistent.members.at(0).view().i16(0x494)<<" flags="<<s.battle.actor(0).u32(0xc0)<<" RNG="<<s.battlePersistent.random.used()<<'\n';return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
