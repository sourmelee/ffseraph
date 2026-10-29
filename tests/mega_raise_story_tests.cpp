#include "battle_mega_raise_live_helpers.h"
namespace {
struct Mega {
 int scenario=0,mpBefore=0,mpAfter=0,cost=0,charges=0,paid=0,hpBefore=0,hpAfter=0,maxHP=0;
 unsigned begin=0,frame=0,revived=0,half=0,effects=0,instructions=0;
 std::set<unsigned> opcodes;std::set<int> actions;
};
Mega mega(Session& session,int scenario,bool resumed,const std::string& stem){
 auto& s=*session.s;auto a=s.battle.actor(0);auto n=s.battle.actor(1);Mega r;r.scenario=scenario;r.begin=s.frame;r.mpBefore=a.i32(0x38);r.hpBefore=n.i32(0x30);r.maxHP=n.i32(0x2c);
 r.cost=battleMagicCost(s.battlePersistent,a,s.battlePersistent.magic.at(202).view());int previous=r.mpBefore;bool submitted=resumed,parent=false,confirmed=false,returned=false,effectSaved=false,scriptSaved=false;
 std::size_t history=s.battleEffects.history.size(),trace=s.battleScriptRuntime.trace.size();session.save(stem+"-before");
 for(unsigned i=0;i<3000;++i){unsigned key=0;const auto v=s.battle.view();const auto owner=menuActor(s);
  if(i%2==0&&v.u8(0x6e0d)&&v.i32(0x6e30)<=0){if(owner==std::optional<unsigned>(0)&&!submitted){if(v.u8(0x7c4c))key=targetKey(s,-2);else if(v.i32(0x6e18)==1)key=commandKey(s,5);else if(v.i32(0x6e18)==2)key=toward(s.battleControls.rows.at(a.i32(0x478)+1),202);}else if(owner&&*owner!=0)key=commandKey(s,3);}
  confirmed|=key==confirm&&owner==std::optional<unsigned>(0)&&(v.u8(0x7c4c)||v.i32(0x6e18)==2);session.tick(key);
  submitted|=confirmed&&a.i32(0x474)==5&&a.i32(0x4d0)==1&&a.i32(0x47c)==202&&!s.battle.view().u8(0x6e0d);
  parent|=submitted&&a.u8(0x504)&&a.i32(0x508)==10&&a.i32(0x46c)==202;
  if(parent){for(int d=0;d<=a.i32(0x608);++d)r.actions.insert(a.i32(0x508+32*unsigned(d)));}
  while(trace<s.battleScriptRuntime.trace.size()){const auto& t=s.battleScriptRuntime.trace[trace++];if(t.pc>=126452&&t.pc<126622){check(t.completed,"Every Mega Raise instruction completes");r.opcodes.insert(t.opcode);++r.instructions;if(!scriptSaved){session.save(stem+"-script");scriptSaved=true;}}}
  while(history<s.battleEffects.history.size()){const auto e=s.battleEffects.history[history++];if(parent&&e[0]==4&&e[1]==170){++r.effects;if(!effectSaved){session.save(stem+"-effect");effectSaved=true;}}}
  if(!r.hpBefore&&!r.revived&&n.i32(0x30)>0&&!(n.u32(0xb4)&0x80U)){r.revived=s.frame;session.save(stem+"-revived");}
  if(!r.hpBefore&&!r.half&&n.i32(0x30)==r.maxHP/2){r.half=s.frame;session.save(stem+"-half-hp");}
  if(a.i32(0x38)<previous){++r.charges;r.paid+=previous-a.i32(0x38);}previous=a.i32(0x38);
  returned=parent&&!a.u8(0x504)&&a.i32(0x608)==-1;if(returned)break;check(s.battleGame.current==4,"Mega Raise retains the actual battle");
 }
 r.frame=s.frame;r.mpAfter=a.i32(0x38);r.hpAfter=n.i32(0x30);
 check(parent&&submitted&&returned&&r.actions.count(2)&&r.instructions&&r.effects==1,"Actual cast/script/effect and parent return");
 check(r.cost==99&&r.charges==1&&r.paid==99&&r.mpBefore-r.mpAfter==99,"Mega Raise pays99MP once; nested Raise is free");
 check(!s.battleScriptRuntime.retainedBoundary&&s.battle.view().i32(0x81c0)==-1,"Script202 frame retires without a boundary");
 for(unsigned op:{0x0aU,0x47U,0x48U,0x71U,0x72U,0xf5U,0xf6U,0xffU})check(r.opcodes.count(op),"Original Mega Raise packet coverage");
 if(!r.hpBefore){check(r.revived&&r.half&&r.hpAfter==r.maxHP/2&&!(n.u32(0xb4)&0x80U),"Real KO clears and returns half maxHP");
  const auto appearance=battlePlayerAppearance(s.battlePersistent.members.at(n.i32(0x10)),s.memberTables,n.u32(0xb4));const auto& model=s.battleModels[1];
  check(n.u32(0x20)==unsigned(appearance.image)&&n.u32(0x24)==unsigned(appearance.palette)&&n.u32(0x1c)==unsigned(appearance.animation)&&model.data&&model.visible,"Revived Nacht restores his actual job model and animation");}
 else check(r.hpAfter==r.hpBefore&&!r.revived&&!r.half,"Living target does not manufacture a revival");
 session.save(stem+"-return");std::cout<<"MEGA scenario="<<scenario<<" frame="<<r.frame<<" MP="<<r.mpBefore<<"->"<<r.mpAfter<<" HP="<<r.hpBefore<<"->"<<r.hpAfter<<" instructions="<<r.instructions<<'\n';return r;
}
std::array<unsigned,3> victory(Session& session,const std::string& stem){auto& s=*session.s;bool results=false,attacked=false;unsigned handoff=0;session.save(stem+"-victory-before");
 for(unsigned i=0;i<5000;++i){unsigned key=0;if(i%2==0){const auto owner=menuActor(s);const auto v=s.battle.view();
  if(v.u8(0x7c4c)&&v.i32(0x7c54)==9){check(bool(owner),"Self-target owner");key=targetKey(s,int(*owner));}
  else if(v.u8(0x7c4c)){int target=5;while(target<13&&(!s.battle.actor(target).u8(0)||(s.battle.actor(target).u32(0xb4)&0xc0U)))++target;check(target<13,"Actual enemy target");key=targetKey(s,target);}
  else if(owner)key=commandKey(s,*owner==0&&!attacked?3:1);else key=confirm;}
  session.tick(key);const auto n=s.battle.actor(1);for(int d=0;d<=n.i32(0x608);++d)attacked|=n.i32(0x508+32*unsigned(d))==1;
  if(!results&&s.battleGame.current==4&&s.battle.view().u8(0x38)){results=true;session.save(stem+"-results");}
  if(s.battleGame.current!=4){check(results&&s.battleEnd.completed,"Mega Raise route completes results");session.save(stem+"-field-handoff");handoff=s.frame;break;}}
 check(handoff&&attacked,"Recovered Nacht executes a real Attack before victory");unsigned ticks=0;while(s.fieldSceneReleased||!s.canOpenFieldMenu()){check(ticks++<120,"Field restoration cap");session.tick();}session.save(stem+"-field-ready");return {handoff,s.frame,attacked};
}
void reportMega(std::ostream& out,const Mega& r){out<<"{\"scenario\":"<<r.scenario<<",\"begin\":"<<r.begin<<",\"return_frame\":"<<r.frame<<",\"mp_before\":"<<r.mpBefore<<",\"mp_after\":"<<r.mpAfter<<",\"cost\":"<<r.cost<<",\"charges\":"<<r.charges<<",\"paid\":"<<r.paid<<",\"hp_before\":"<<r.hpBefore<<",\"hp_after\":"<<r.hpAfter<<",\"max_hp\":"<<r.maxHP<<",\"revival_frame\":"<<r.revived<<",\"half_hp_frame\":"<<r.half<<",\"shared_effect_plays\":"<<r.effects<<",\"instructions\":"<<r.instructions<<",\"opcodes\":[";bool comma=false;for(unsigned op:r.opcodes){if(comma)out<<',';comma=true;out<<op;}out<<"]}";}
}
int main(int argc,char** argv){try{
 std::cout<<std::unitbuf;check(argc==4||argc==5,"Expected assets/reports/output and optional smoke");const bool smoke=argc==5;const std::filesystem::path root=argv[1],reports=argv[2],out=argv[3];std::filesystem::create_directories(out);
 std::vector<Mega> casts;std::vector<std::array<unsigned,3>> returns;unsigned files=0,replays=0;std::set<std::vector<std::uint8_t>> images;
 for(int scenario:{0,1}){const auto dir=out/std::to_string(scenario);std::filesystem::create_directories(dir);const auto prefix="mega-raise-original-"+std::to_string(scenario);
  const auto stopped=readStoryCheckpoint(reports/(prefix+"-stop-144.ffs")),before=readStoryCheckpoint(reports/(prefix+"-before-144.ffs"));
  check(stopped.runtime=="0.1.143"&&stopped.boundary.find("Spell 202 execution requires its native family owner")!=std::string::npos,"Independent original143 Mega Raise stop");Session session(stopped,root,dir);auto& s=*session.s;
  check(session.source.boundary.empty()&&storyStateFingerprint(s)==before.state,"Whole original failure verifies before successful prefix reconstruction");
  auto bad=stopped;bad.state^=1;bool rejected=false;try{Session invalid(bad,root,dir);}catch(const std::exception&){rejected=true;}check(rejected,"Altered original state rejects");
  casts.push_back(mega(session,scenario,true,"mega-raise-resumed-144"));returns.push_back(victory(session,"mega-raise-144"));files+=unsigned(session.saved.size());if(!smoke)replays+=session.verify(images);
 }
 std::ofstream report(out/(smoke?"mega-raise-smoke-144.json":"mega-raise-live-144.json"));report<<std::boolalpha<<"{\"runtime\":\""<<checkpointRuntime<<"\",\"smoke_only\":"<<smoke<<",\"original_partial_verified\":true,\"tampered_old_state_rejected\":true,\"saved_checkpoint_files\":"<<files<<",\"full_checkpoint_replays\":"<<replays<<",\"returns\":[";
 for(unsigned i=0;i<returns.size();++i){if(i)report<<',';report<<"{\"scenario\":"<<i<<",\"handoff_frame\":"<<returns[i][0]<<",\"field_ready_frame\":"<<returns[i][1]<<",\"nacht_attacks\":"<<bool(returns[i][2])<<'}';}report<<"],\"casts\":[";for(unsigned i=0;i<casts.size();++i){if(i)report<<',';reportMega(report,casts[i]);}report<<"]}\n";check(bool(report),"Mega Raise evidence write");std::cout<<"MEGA_RAISE files="<<files<<" full_replays="<<replays<<" returns="<<returns.size()<<'\n';return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
