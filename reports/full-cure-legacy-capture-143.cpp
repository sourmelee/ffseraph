#include "full-cure-legacy-143-src/battle_full_cure_live_helpers.h"
#include "full-cure-legacy-143-src/field_collision.h"
bool moving(const FieldActor& a){return a[FieldActor::action]>=0&&a[FieldActor::action]<9&&((1U<<a[FieldActor::action])&0x196U)&&a[FieldActor::elapsed]<a[FieldActor::duration];}
bool safeDirection(const FieldStoryRuntime& s,unsigned direction){
 const auto collision=s.actors->collision(s.map,s.chipAttributes);const auto events=[&](FieldCell cell){return fieldAppearingEventAt(s.local,collision,cell,[&](const auto& e){return fieldEventAppears(e,s.banks);});};
 if(fieldMovePass(s.map,s.chipAttributes,collision,0,0,direction,events)!=FieldPass::open)return false;
 constexpr int dx[]{0,0,-1,1},dy[]{-1,1,0,0};const auto& a=s.actors->at(0);const int x=a[FieldActor::x]+dx[direction],y=a[FieldActor::y]+dy[direction];
 if(!fieldRangeTriggers(s.local,s.banks,a[FieldActor::layer],x,y,true,false).empty())return false;
 return !(fieldCellCollision(s.map,s.chipAttributes,unsigned(a[FieldActor::layer]),x,y).effects&0x10U);
}
void prepare(Session& session){auto& s=*session.s;const auto press=[&](unsigned key){session.tick(key);session.tick();};
 check(s.canOpenFieldMenu()&&s.debugProfile==1,"Separate level30 lab source");
 const auto before=s.banks.inventory->counts.at(s.banks.inventory->activeBag);const auto rng=s.randomDraws;
 StoryInput open;open.kind=StoryInput::Kind::fieldMenuEquipment;session.journal.append(open);applyStoryInput(s,open);
 for(unsigned i=0;i<30&&(!s.fieldMenu.active()||s.fieldMenu.state.view().i32(4)!=1);++i)session.tick();
 press(down);press(down);press(confirm);press(confirm);auto v=s.fieldMenu.state.view();
 check(v.i32(0x10)==5&&v.i32(0x40)==1&&v.i32(0x38)==0,"Sol real Equipment screen");
 for(unsigned i=0;i<4;++i)press(down);check(v.i32(0x2c)==4,"Accessory slot");press(confirm);
 const auto& ids=s.fieldMenu.equipment.ids;const auto found=std::find(ids.begin(),ids.end(),639);check(found!=ids.end(),"Existing retail debug accessory owned and permitted");const int at=int(found-ids.begin());
 for(unsigned i=0;s.fieldMenu.equipment.cursor!=at;++i){check(i<650,"Accessory navigation cap");press(s.fieldMenu.equipment.cursor<at?down:up);}
 press(confirm);check(s.battlePersistent.members.at(0).view().i16(0x56)==639&&s.banks.inventory->counts.at(s.banks.inventory->activeBag)[639]==before[639]-1,"Exactly one actual accessory equipped");
 press(0x400000);press(0x400000);for(unsigned i=0;i<25;++i)session.tick();check(s.canOpenFieldMenu(),"Equipment returns to field");session.save("full-cure-equipped-142");
 open.kind=StoryInput::Kind::fieldMenuItems;session.journal.append(open);applyStoryInput(s,open);for(unsigned i=0;i<30&&(!s.fieldMenu.active()||s.fieldMenu.state.view().i32(4)!=1);++i)session.tick();press(confirm);
 const auto& bagSlots=s.banks.inventory->slots.at(s.banks.inventory->activeBag);const auto foundItem=std::find(bagSlots.begin(),bagSlots.end(),425);check(foundItem!=bagSlots.end(),"Existing Elixir bag slot");const int elixirAt=int(foundItem-bagSlots.begin());
 for(unsigned i=0;;++i){check(i<650,"Elixir list cap");const int cursor=s.fieldMenu.state.view().i32(0x28);if(cursor==elixirAt)break;press(cursor/2!=elixirAt/2?(cursor<elixirAt?down:up):(cursor<elixirAt?right:left));}
 press(confirm);check(s.fieldMenu.state.view().i32(0x40)==5,"Elixir target menu");press(confirm);
 check(s.battlePersistent.members.at(0).view().i32(0x11c)>=150&&s.banks.inventory->counts.at(s.banks.inventory->activeBag)[425]==before[425]-1,"Real Elixir restores MP and consumes one item");
 for(unsigned i=0;i<100&&s.fieldMenu.state.view().i32(0x40)==10;++i)session.tick();
 press(0x400000);press(0x400000);press(0x400000);for(unsigned i=0;i<25;++i)session.tick();check(s.canOpenFieldMenu()&&s.randomDraws==rng,"Prepared lab keeps field RNG");session.save("full-cure-restored-142");
 std::cout<<"PREPARED MP="<<s.battlePersistent.members.at(0).view().i32(0x11c)<<'/'<<s.battlePersistent.members.at(0).view().i32(0x1f4)<<" gear639="<<s.banks.inventory->counts.at(s.banks.inventory->activeBag)[639]<<" elixir425="<<s.banks.inventory->counts.at(s.banks.inventory->activeBag)[425]<<'\n';
}
void enter(Session& session){auto& s=*session.s;std::optional<unsigned> pending,last;const auto generation=s.mapGeneration;const auto map=s.mapId;
 for(unsigned i=0;i<3000&&s.battleGame.current!=4;++i){unsigned key=0;
  if(s.canOpenFieldMenu()&&!moving(s.actors->at(0))){if(!pending){const std::array<unsigned,4> preference=last?std::array<unsigned,4>{*last^1U,3,1,0}:std::array<unsigned,4>{3,1,2,0};for(unsigned direction:preference)if(safeDirection(s,direction)){pending=direction;break;}check(bool(pending),"Safe adjacent walking tile");}constexpr unsigned keys[]{up,down,left,right};key=keys[*pending];}
  session.tick(key);if(pending&&moving(s.actors->at(0))){last=pending;pending.reset();}check(s.mapId==map&&s.mapGeneration==generation,"Encounter source map unchanged");}
 check(s.battleGame.current==4,"Actual walking encounter");session.save("full-cure-encounter-142");
 for(unsigned i=0;i<3000;++i){if(menuActor(s)==std::optional<unsigned>(0)&&commandKey(s,1)){session.save("full-cure-before-actions-142");return;}unsigned key=0;if(i%2==0&&menuActor(s)&&*menuActor(s)!=0)key=commandKey(s,3);session.tick(key);check(s.battleGame.current==4,"Encounter remains active");}throw std::runtime_error("Command menu cap");
}
int main(int argc,char** argv){try{
 std::cout<<std::unitbuf;check(argc==4,"Expected assets/reports/output");const std::filesystem::path root=argv[1],reports=argv[2],out=argv[3];std::filesystem::create_directories(out);
 check(!std::filesystem::exists(out/"support-magic-latest-stop-142.ffs"),"Preserve original capture");
 Session old(readStoryCheckpoint(reports/"debug-party-prepared-122.ffs"),root,out);prepare(old);enter(old);auto& s=*old.s;const int mp=s.battle.actor(0).i32(0x38);check(mp>=150,"Sufficient actual MP before Full Cure");
 bool stopped=false;try{for(unsigned i=0;i<2500;++i){unsigned key=0;const auto v=s.battle.view();const auto owner=menuActor(s);
  if(i%2==0&&v.u8(0x6e0d)&&v.i32(0x6e30)<=0){if(owner==std::optional<unsigned>(0)){if(v.u8(0x7c4c))key=targetKey(s,-2);else if(v.i32(0x6e18)==1)key=commandKey(s,5);else if(v.i32(0x6e18)==2)key=toward(s.battleControls.rows.at(s.battle.actor(0).i32(0x478)+1),201);}else if(owner)key=commandKey(s,3);}old.tick(key);}throw std::runtime_error("Full Cure selection cap");}
 catch(const Unsupported& e){check(std::string(e.what()).find("Spell 201 execution requires its native family owner")!=std::string::npos,"Exact original Full Cure guard");stopped=true;std::cout<<"BOUNDARY "<<e.what()<<'\n';}
 check(stopped&&s.battle.actor(0).i32(0x38)==mp,"Original full failure precedes payment");std::cout<<"FRAME "<<s.frame<<" MP "<<mp<<" cost="<<battleMagicCost(s.battlePersistent,s.battle.actor(0),s.battlePersistent.magic.at(201).view())<<'\n';return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
