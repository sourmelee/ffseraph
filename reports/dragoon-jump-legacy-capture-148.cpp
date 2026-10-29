#include "battle_dragoon_jump_live_helpers.h"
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
 StoryInput loadout;loadout.kind=StoryInput::Kind::debugDragoonLoadout;session.journal.append(loadout);applyStoryInput(s,loadout);
 check(s.debugProfile==2&&s.battlePersistent.members.at(0).view().u8(0x34)==9,"Separate mastered Dragoon loadout");
 check(s.banks.inventory->counts==bag&&s.battlePersistent.members.at(4).words==nacht&&s.randomDraws==rng,"Loadout preserves inventory, Nacht and RNG");session.save("dragoon-jump-prepared-148");
 auto press=[&](unsigned k){session.tick(k);session.tick();};StoryInput open;open.kind=StoryInput::Kind::fieldMenuEquipmentAuto;session.journal.append(open);applyStoryInput(s,open);
 for(unsigned i=0;i<30&&(!s.fieldMenu.active()||s.fieldMenu.state.view().i32(4)!=1);++i)session.tick();
 press(down);press(down);press(confirm);press(confirm);check(s.fieldMenu.state.view().i32(0x10)==5,"Original equipment screen");press(0x800);check(s.fieldMenu.notice=="Equipment removed.","Remove gear through real field input");
 press(confirm);const auto& candidates=s.fieldMenu.equipment.ids;const auto it=std::find(candidates.begin(),candidates.end(),115);check(it!=candidates.end(),"Original Spear is a legal Dragoon candidate");const int desired=int(it-candidates.begin());
 while(s.fieldMenu.equipment.cursor<desired)press(down);while(s.fieldMenu.equipment.cursor>desired)press(up);press(confirm);check(s.battlePersistent.members.at(0).view().i16(0x4e)==115,"Equip the ordinary Spear from actual stock");
 press(0x200);check(s.fieldMenu.state.view().i32(0x38)==1,"Select Nacht's real equipment");press(0x800);check(s.fieldMenu.notice=="Equipment removed.","Remove Nacht's automatic-status gear through real input");
 press(0x400000);press(0x400000);for(unsigned i=0;i<25;++i)session.tick();check(s.canOpenFieldMenu(),"Return to controllable field");session.save("dragoon-jump-equipped-148");
 std::optional<unsigned> pending,last;for(unsigned i=0;i<3000&&s.battleGame.current!=4;++i){unsigned key=0;
  if(s.canOpenFieldMenu()&&!moving(s.actors->at(0))){if(!pending){const auto preference=last?std::array<unsigned,4>{*last^1U,3,1,0}:std::array<unsigned,4>{3,1,2,0};for(unsigned d:preference)if(safeDirection(s,d)){pending=d;break;}check(bool(pending),"Collision-safe adjacent field tile");}constexpr unsigned keys[]{up,down,left,right};key=keys[*pending];}
  session.tick(key);if(pending&&moving(s.actors->at(0))){last=pending;pending.reset();}}
 check(s.battleGame.current==4,"Ordinary walking enters encounter");session.save("dragoon-jump-encounter-148");
 bool stopped=false,menuSaved=false;try{for(unsigned i=0;i<3000;++i){unsigned key=0;const auto v=s.battle.view();const auto owner=menuActor(s);
  if(!menuSaved&&owner==std::optional<unsigned>(0)&&v.u8(0x6e0d)&&v.i32(0x6e18)==1&&v.i32(0x6e30)<=0){session.save("dragoon-jump-menu-148");menuSaved=true;}
  if(i%2==0&&v.u8(0x6e0d)&&v.i32(0x6e30)<=0){if(owner==std::optional<unsigned>(0)){if(v.u8(0x7c4c))key=targetKey(s,5);else key=commandKey(s,22);}else if(owner)key=commandKey(s,3);}session.tick(key);
 }throw std::runtime_error("Original Jump selection cap");}catch(const Unsupported& e){std::cout<<"ORIGINAL frame="<<s.frame<<" boundary="<<e.what()<<'\n';check(std::string(e.what()).find("opcode=104")!=std::string::npos,"Original command-transfer boundary");stopped=true;}
 check(stopped,"Captured original takeoff stop");return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
