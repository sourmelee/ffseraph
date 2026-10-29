#include "battle_dragoon_jump_live_helpers.h"
#include "debug_profile.h"
namespace {
unsigned rendered=0;
void draw(const FieldStoryRuntime& s,const BattleRenderAssets& assets){if(s.battleGame.current==4){const auto image=renderBattleStory(s,assets,BattleRenderMode::startupInspection);check(image.pixels.width==640&&image.pixels.height==384,"Every ordinary Jump battle frame renders");++rendered;}}
struct Jump {int target=0,mpBefore=0,mpAfter=0,hpBefore=0,hpAfter=0,pending=0,charge=0;unsigned begin=0,queued=0,landing=0,end=0,takeoffPackets=0,landingPackets=0,airborne=0,takeoffEffects=0,landingEffects=0;bool standing=false;};
Jump jump(Session& session,int target,const std::string& name,bool resumed){
 auto& s=*session.s;auto a=s.battle.actor(0);const auto assets=prepareBattleRenderAssets(s);Jump r;r.target=target;r.begin=s.frame;r.mpBefore=a.i32(0x38);r.hpBefore=s.battle.actor(target).i32(0x30);
 bool submitted=resumed,confirmed=false,queued=false,ended=false,returned=false,chargeSaved=false,takeoffSaved=resumed,landingSaved=false;std::optional<int> airborneHP;
 std::size_t trace=s.battleScriptRuntime.trace.size(),history=s.battleEffects.history.size();unsigned takeoffEffect=0,landingEffect=0;session.save(name+"-before");
 for(unsigned i=0;i<6000;++i){unsigned key=0;const auto v=s.battle.view();const auto owner=menuActor(s);
  if(i%2==0&&v.u8(0x6e0d)&&v.i32(0x6e30)<=0){if(owner==std::optional<unsigned>(0)&&!submitted){if(v.u8(0x7c4c))key=targetKey(s,target);else key=commandKey(s,22);}else if(owner&&*owner!=0)key=commandKey(s,3);}
  confirmed|=key==confirm&&owner==std::optional<unsigned>(0);session.tick(key);draw(s,assets);submitted|=confirmed&&(a.i32(0x474)==22||a.i32(0x474)==23);
  while(trace<s.battleScriptRuntime.trace.size()){const auto t=s.battleScriptRuntime.trace[trace++];const bool takeoff=t.pc>=142848&&t.pc<142865,land=t.pc>=142873&&t.pc<142902;if(!takeoff&&!land)continue;
   check(t.completed,"Every original Dragoon packet completes");if(takeoff)++r.takeoffPackets;else{++r.landingPackets;if(!r.landing)r.landing=s.frame;}
   if(takeoff&&t.opcode==0x68){check(a.i32(0x474)==23&&!a.u8(0x504)&&a.i32(0x608)==-1,"Original command23 transfer flushes its parent actions");check((a.u32(0xbc)&0x300000U)==0x100000U&&(a.u32(0xb8)&0x400U),"Original forced charge and airborne flags");queued=true;r.queued=s.frame;r.charge=a.i32(0x414);session.save(name+"-queued");}
   if(land&&t.opcode==0x6e){r.pending=s.battle.actor(target).i32(0xc8);check(r.pending<0,"Original 200-percent landing queues damage");session.save(name+"-damage");}
   if(land&&t.opcode==0xff)ended=true;
  }
  if(a.u32(0xb8)&0x400U){++r.airborne;if(!airborneHP)airborneHP=a.i32(0x30);check(a.i32(0x30)==*airborneHP,"Airborne Dragoon is protected from ordinary enemy attacks");}
  if(queued&&!r.landing&&!chargeSaved&&a.i32(0x410)>0&&r.airborne>=8){check(!a.u8(0x504),"Landing waits through the actual ATB queue");session.save(name+"-charging");chargeSaved=true;}
  while(history<s.battleEffects.history.size()){const auto e=s.battleEffects.history[history++];if(e[0]!=1)continue;if(e[1]==2){++r.takeoffEffects;takeoffEffect=s.frame;}if(e[1]==3){++r.landingEffects;landingEffect=s.frame;}}
  if(takeoffEffect&&!takeoffSaved&&s.frame>=takeoffEffect+5){session.save(name+"-takeoff");takeoffSaved=true;}
  if(landingEffect&&!landingSaved&&s.frame>=landingEffect+5){session.save(name+"-landing");landingSaved=true;}
  returned=ended&&s.battle.view().i32(0x81c0)==-1&&!a.u8(0x504)&&a.i32(0x608)==-1&&!(a.u32(0xb8)&0x400U);if(returned)break;check(s.battleGame.current==4,"Jump remains in battle through landing");
 }
 r.end=s.frame;r.mpAfter=a.i32(0x38);r.hpAfter=s.battle.actor(target).i32(0x30);r.standing=s.battleModels[0].visible&&s.battleModels[0].clock.sequence==0;
 check(submitted&&queued&&returned&&chargeSaved&&takeoffSaved&&landingSaved,"Real Jump selection, airborne charge and complete return");
 std::cout<<"PACKETS resumed="<<resumed<<" takeoff="<<r.takeoffPackets<<" landing="<<r.landingPackets<<'\n';
 check(r.mpBefore==r.mpAfter,"Ordinary Jump and landing consume no MP");check(r.takeoffPackets==(resumed?2U:4U)&&r.landingPackets==7,"Exact executed ordinary Jump packets; trailing takeoff END is retired");
 check(r.takeoffEffects==(resumed?0U:1U)&&r.landingEffects==1,"Original ordinary Jump effects, without Boost effects");
 check(r.charge>0&&r.airborne>8&&r.hpAfter<r.hpBefore&&r.standing,"Native charge, airborne protection, damage and standing return");check(!s.battleScriptRuntime.retainedBoundary,"No retained Dragoon boundary");session.save(name+"-return");
 std::cout<<"JUMP target="<<target<<" frames="<<r.begin<<"->"<<r.end<<" MP="<<r.mpBefore<<"->"<<r.mpAfter<<" charge="<<r.charge<<" airborne="<<r.airborne<<'\n';return r;
}
std::array<unsigned,2> victory(Session& session){auto& s=*session.s;const auto assets=prepareBattleRenderAssets(s);bool results=false;unsigned handoff=0;
 for(unsigned i=0;i<6000;++i){unsigned key=0;if(i%2==0){const auto owner=menuActor(s);const auto v=s.battle.view();if(v.u8(0x7c4c)){int target=5;while(target<13&&(!s.battle.actor(target).u8(0)||(s.battle.actor(target).u32(0xb4)&0xc0U)))++target;check(target<13,"Remaining actual enemy");key=targetKey(s,target);}else if(owner)key=commandKey(s,1);else key=confirm;}
  session.tick(key);draw(s,assets);if(!results&&s.battleGame.current==4&&s.battle.view().u8(0x38)){results=true;session.save("dragoon-results-148");}if(s.battleGame.current!=4){check(results&&s.battleEnd.completed,"Jump route completes actual rewards");handoff=s.frame;session.save("dragoon-field-handoff-148");break;}}
 check(handoff,"Jump victory cap");unsigned ticks=0;while(s.fieldSceneReleased||!s.canOpenFieldMenu()){check(ticks++<120,"Dragoon field restoration cap");session.tick();}session.save("dragoon-field-ready-148");return {handoff,s.frame};
}
void describe(std::ostream& out,const Jump& c){out<<"{\"target\":"<<c.target<<",\"begin\":"<<c.begin<<",\"queued_frame\":"<<c.queued<<",\"landing_frame\":"<<c.landing<<",\"return_frame\":"<<c.end<<",\"mp_before\":"<<c.mpBefore<<",\"mp_after\":"<<c.mpAfter<<",\"hp_before\":"<<c.hpBefore<<",\"hp_after\":"<<c.hpAfter<<",\"pending\":"<<c.pending<<",\"charge_total\":"<<c.charge<<",\"airborne_frames\":"<<c.airborne<<",\"takeoff_packets\":"<<c.takeoffPackets<<",\"landing_packets\":"<<c.landingPackets<<",\"takeoff_effects\":"<<c.takeoffEffects<<",\"landing_effects\":"<<c.landingEffects<<",\"standing\":"<<c.standing<<'}';}
}
int main(int argc,char** argv){try{
 std::cout<<std::unitbuf;check(argc==4||argc==5,"Expected assets/reports/output and optional smoke");const bool smoke=argc==5;const std::filesystem::path root=argv[1],reports=argv[2],out=argv[3];std::filesystem::create_directories(out/"resumed");std::filesystem::create_directories(out/"complete");
 const auto stopped=readStoryCheckpoint(reports/"dragoon-jump-original-stop-148.ffs"),before=readStoryCheckpoint(reports/"dragoon-jump-original-before-148.ffs");check(stopped.runtime=="0.1.147"&&stopped.boundary.find("pc=142862 opcode=104 ")!=std::string::npos,"Independent original command-transfer failure");
 for(const char* name:{"dragoon-jump-prepared-148.ffs","dragoon-jump-equipped-148.ffs","dragoon-jump-encounter-148.ffs","dragoon-jump-original-before-148.ffs"}){const auto c=readStoryCheckpoint(reports/name);Session verified(c,root,out);check(storyStateFingerprint(*verified.s)==c.state,"Complete original setup checkpoint replay");}
 Session resumed(stopped,root,out/"resumed");check(resumed.source.boundary.empty()&&storyStateFingerprint(*resumed.s)==before.state,"Full original failed state verifies before prefix reconstruction");auto altered=stopped;altered.state^=1;bool refused=false;try{Session invalid(altered,root,out);}catch(const std::exception&){refused=true;}check(refused,"Altered original failed state rejects");
 const auto first=jump(resumed,5,"dragoon-resumed-148",true);const auto resumedFrames=victory(resumed);
 Session complete(readStoryCheckpoint(reports/"dragoon-jump-menu-148.ffs"),root,out/"complete");check(complete.s->debugProfile==2&&complete.s->battlePersistent.members.at(0).view().u8(0x34)==9,"Recorded separate Dragoon job loadout");
 const auto second=jump(complete,5,"dragoon-first-148",false),third=jump(complete,6,"dragoon-repeat-148",false);const auto completeFrames=victory(complete);
 const auto preserved=storyStateFingerprint(*complete.s);refused=false;try{applyDragoonDebugLoadout(*complete.s);}catch(const Unsupported&){refused=true;}check(refused&&storyStateFingerprint(*complete.s)==preserved,"Repeated Dragoon preparation rejects before mutation");
 std::set<std::vector<std::uint8_t>> images;const unsigned replayed=smoke?0:resumed.verify(images)+complete.verify(images);
 std::ofstream report(out/(smoke?"dragoon-jump-smoke-148.json":"dragoon-jump-live-148.json"));report<<std::boolalpha<<"{\"runtime\":\""<<checkpointRuntime<<"\",\"smoke_only\":"<<smoke<<",\"original_partial_verified\":true,\"tampered_old_state_rejected\":true,\"saved_checkpoint_files\":"<<resumed.saved.size()+complete.saved.size()<<",\"full_checkpoint_replays\":"<<replayed<<",\"rendered_battle_frames\":"<<rendered<<",\"returns\":[["<<resumedFrames[0]<<','<<resumedFrames[1]<<"],["<<completeFrames[0]<<','<<completeFrames[1]<<"]],\"jumps\":[";describe(report,first);report<<',';describe(report,second);report<<',';describe(report,third);report<<"]}\n";check(bool(report),"Dragoon evidence write");std::cout<<"DRAGOON files="<<resumed.saved.size()+complete.saved.size()<<" full_replays="<<replayed<<'\n';return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
