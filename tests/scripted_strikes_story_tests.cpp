#include "battle_scripted_strikes_live_helpers.h"
namespace {
unsigned renderedFrames=0;
void renderFrame(const FieldStoryRuntime& s,const BattleRenderAssets& assets){if(s.battleGame.current!=4)return;const auto drawn=renderBattleStory(s,assets,BattleRenderMode::startupInspection);check(drawn.pixels.width==640&&drawn.pixels.height==384,"Actual battle frame renders without field fallback");++renderedFrames;}
struct ScriptCast {
 int spell=0,cost=0,paid=0,charges=0,mpBefore=0,mpAfter=0,power=0;unsigned begin=0,frame=0,instructions=0,impacts=0;
 bool child=false,palette=false,override=false,orderRaised=false,orderRestored=false;std::set<int> targets,actions;std::set<unsigned> opcodes;std::array<int,13> hpBefore{},hpAfter{},pending{};
};
ScriptCast scripted(Session& session,int mid,const std::string& stem,bool resumed){auto& s=*session.s;const auto assets=prepareBattleRenderAssets(s);auto a=s.battle.actor(0);ScriptCast r;r.spell=mid;r.begin=s.frame;r.mpBefore=a.i32(0x38);r.cost=battleMagicCost(s.battlePersistent,a,s.battlePersistent.magic.at(mid).view());int previous=r.mpBefore;
 for(unsigned k=0;k<13;++k)r.hpBefore[k]=s.battle.actor(k).i32(0x30);bool submitted=resumed,parent=false,confirmed=false,returned=false,magicSaved=false,childSaved=false,effectSaved=false,paletteSaved=false,orderSaved=false;
 unsigned effectFrame=0;std::size_t trace=s.battleScriptRuntime.trace.size(),history=s.battleEffects.history.size();session.save(stem+"-before");
 for(unsigned i=0;i<3000;++i){unsigned key=0;const auto v=s.battle.view();const auto owner=menuActor(s);
  if(i%2==0&&v.u8(0x6e0d)&&v.i32(0x6e30)<=0){if(owner==std::optional<unsigned>(0)&&!submitted){if(v.u8(0x7c4c))key=targetKey(s,5);else if(v.i32(0x6e18)==1)key=commandKey(s,5);else if(v.i32(0x6e18)==2)key=toward(s.battleControls.rows.at(a.i32(0x478)+1),mid);}else if(owner&&*owner!=0)key=commandKey(s,3);}
  confirmed|=key==confirm&&owner==std::optional<unsigned>(0)&&(v.u8(0x7c4c)||v.i32(0x6e18)==2);session.tick(key);
  renderFrame(s,assets);submitted|=confirmed&&a.i32(0x474)==5&&a.i32(0x4d0)==1&&a.i32(0x47c)==mid&&!s.battle.view().u8(0x6e0d);parent|=submitted&&a.u8(0x504)&&a.i32(0x508)==10&&a.i32(0x46c)==mid;
  if(parent){for(int d=0;d<=a.i32(0x608);++d){const int action=a.i32(0x508+32*unsigned(d));r.actions.insert(action);if(action==1)r.child=true;}
   for(unsigned k=0;k<13;++k){const auto t=s.battle.actor(k);if(t.i32(0xc8)){r.pending[k]=t.i32(0xc8);r.targets.insert(int(k));}r.palette|=t.u8(0x62a)!=0;}
   r.override|=s.battle.view().u8(0x81a8)&&s.battle.view().i32(0x81ac)==1&&s.battle.view().i32(0x81b0)==31;
  }
  while(trace<s.battleScriptRuntime.trace.size()){const auto& t=s.battleScriptRuntime.trace[trace++];const bool own=t.pc>=(mid==161?121867U:122133U)&&t.pc<(mid==161?121903U:122163U);if(!own)continue;check(t.completed,"Every original attack-script packet completes");++r.instructions;r.opcodes.insert(t.opcode);
   if(mid==161&&t.opcode==0x6e&&!magicSaved){session.save(stem+"-magic");magicSaved=true;}}
  r.orderRaised|=mid==161&&s.battleModels[0].objectPriority==7;if(r.orderRaised&&!orderSaved){session.save(stem+"-order");orderSaved=true;}
  if(mid==164&&r.opcodes.count(0xd2))r.palette=true;
  if(r.child&&!childSaved){session.save(stem+"-weapon-child");childSaved=true;}
  while(history<s.battleEffects.history.size()){const auto e=s.battleEffects.history[history++];if(parent&&e[0]==1&&e[1]==(mid==161?42:31)){++r.impacts;if(!effectFrame)effectFrame=s.frame;}}
  if(effectFrame&&!effectSaved&&s.frame>=effectFrame+5){session.save(stem+"-effect");effectSaved=true;}
  if(r.palette&&!paletteSaved){session.save(stem+"-palette");paletteSaved=true;}
  if(a.i32(0x38)<previous){++r.charges;r.paid+=previous-a.i32(0x38);}previous=a.i32(0x38);returned=parent&&!a.u8(0x504)&&a.i32(0x608)==-1;if(returned)break;check(s.battleGame.current==4,"Attack script retains battle through native return");
 }
 r.frame=s.frame;r.mpAfter=a.i32(0x38);r.power=s.battle.view().i32(0x87cc);for(unsigned k=0;k<13;++k)r.hpAfter[k]=s.battle.actor(k).i32(0x30);
 check(submitted&&parent&&returned&&r.instructions&&r.actions.count(2)&&r.impacts&&r.palette&&effectSaved,"Actual F-Ability cast, script, effect, palette and complete return");
 check(r.cost==(mid==161?18:10)&&r.paid==r.cost&&r.charges==1&&r.mpBefore-r.mpAfter==r.cost,"One original F-Ability MP payment; direct/nested attacks are free");
 check(!s.battleScriptRuntime.retainedBoundary&&s.battle.view().i32(0x81c0)==-1,"Original attack script frame retires");check(!r.targets.empty(),"Original attack queues real damage");for(int k:r.targets)if(k>=5)check(r.hpAfter[k]<r.hpBefore[k],"Target HP actually falls");
 if(mid==164){check(r.child&&r.override&&r.opcodes.count(0x64)&&r.opcodes.count(0x66)&&r.opcodes.count(0x67)&&r.opcodes.count(0xd2),"Smash original weapon child/override/fade packets");check(!s.battle.view().u8(0x81a8)&&a.i32(0xa8)==100,"Smash override/power cleanup");}
 else {r.orderRestored=s.battleModels[0].objectPriority==2;check(!r.child&&r.orderRaised&&r.orderRestored&&r.opcodes.count(0xe6)&&r.opcodes.count(0x6e),"Piercing direct attack raises/restores actor order");}

 session.save(stem+"-return");std::cout<<"SCRIPT "<<mid<<" frame="<<r.frame<<" MP="<<r.mpBefore<<"->"<<r.mpAfter<<" targets="<<r.targets.size()<<" power="<<r.power<<" instructions="<<r.instructions<<'\n';return r;
}
std::array<unsigned,2> victory(Session& session){auto& s=*session.s;const auto assets=prepareBattleRenderAssets(s);bool results=false;unsigned handoff=0;
 for(unsigned i=0;i<4000;++i){unsigned key=0;if(i%2==0){const auto owner=menuActor(s);const auto v=s.battle.view();if(v.u8(0x7c4c)){int target=5;while(target<13&&(!s.battle.actor(target).u8(0)||(s.battle.actor(target).u32(0xb4)&0xc0U)))++target;check(target<13,"Actual remaining enemy target");key=targetKey(s,target);}else if(owner)key=commandKey(s,1);else key=confirm;}
  session.tick(key);renderFrame(s,assets);if(!results&&s.battleGame.current==4&&s.battle.view().u8(0x38)){results=true;session.save("scripted-strikes-results-146");}
  if(s.battleGame.current!=4){check(results&&s.battleEnd.completed,"Original attack route completes results");handoff=s.frame;session.save("scripted-strikes-field-handoff-146");break;}}
 check(handoff,"Scripted attack victory cap");unsigned ticks=0;while(s.fieldSceneReleased||!s.canOpenFieldMenu()){check(ticks++<120,"Field restoration cap");session.tick();}session.save("scripted-strikes-field-ready-146");return {handoff,s.frame};
}
void reportCast(std::ostream& out,const ScriptCast& r){out<<"{\"spell\":"<<r.spell<<",\"begin\":"<<r.begin<<",\"return_frame\":"<<r.frame<<",\"cost\":"<<r.cost<<",\"paid\":"<<r.paid<<",\"charges\":"<<r.charges<<",\"mp_before\":"<<r.mpBefore<<",\"mp_after\":"<<r.mpAfter<<",\"power_variable\":"<<r.power<<",\"instructions\":"<<r.instructions<<",\"impact_plays\":"<<r.impacts<<",\"weapon_child\":"<<r.child<<",\"palette\":"<<r.palette<<",\"impact_override\":"<<r.override<<",\"order_raised\":"<<r.orderRaised<<",\"order_restored\":"<<r.orderRestored<<",\"targets\":[";bool comma=false;for(int k:r.targets){if(comma)out<<',';comma=true;out<<k;}out<<"],\"opcodes\":[";comma=false;for(unsigned op:r.opcodes){if(comma)out<<',';comma=true;out<<op;}out<<"],\"actors\":[";for(unsigned k=0;k<13;++k){if(k)out<<',';out<<"{\"slot\":"<<k<<",\"hp_before\":"<<r.hpBefore[k]<<",\"hp_after\":"<<r.hpAfter[k]<<",\"pending\":"<<r.pending[k]<<'}';}out<<"]}";}
}
int main(int argc,char** argv){try{
 std::cout<<std::unitbuf;check(argc==4||argc==5,"Expected assets/reports/output and optional smoke");const bool smoke=argc==5;const std::filesystem::path root=argv[1],reports=argv[2],out=argv[3];std::filesystem::create_directories(out);
 std::vector<ScriptCast> casts;std::vector<std::array<unsigned,2>> returns;unsigned files=0,replays=0;std::set<std::vector<std::uint8_t>> images;
 for(int mid:{161,164}){const auto dir=out/std::to_string(mid);std::filesystem::create_directories(dir);const auto prefix="scripted-strikes-original-"+std::to_string(mid);
  const auto stopped=readStoryCheckpoint(reports/(prefix+"-stop-146.ffs")),before=readStoryCheckpoint(reports/(prefix+"-before-146.ffs"));check(stopped.runtime=="0.1.145"&&stopped.boundary.find("Spell "+std::to_string(mid)+" execution requires its native family owner")!=std::string::npos,"Independent original145 failure");Session session(stopped,root,dir);auto& s=*session.s;
  check(session.source.boundary.empty()&&storyStateFingerprint(s)==before.state,"Whole original failure verifies before prefix reconstruction");auto bad=stopped;bad.state^=1;bool rejected=false;try{Session invalid(bad,root,dir);}catch(const std::exception&){rejected=true;}check(rejected,"Altered original failure rejects");
  casts.push_back(scripted(session,mid,"scripted-strikes-resumed-146",true));check(casts.back().targets.size()==1,"Actual single-target strike");
  returns.push_back(victory(session));files+=unsigned(session.saved.size());if(!smoke)replays+=session.verify(images);
 }
 std::ofstream report(out/(smoke?"scripted-strikes-smoke-146.json":"scripted-strikes-live-146.json"));report<<std::boolalpha<<"{\"runtime\":\""<<checkpointRuntime<<"\",\"smoke_only\":"<<smoke<<",\"original_partial_verified\":true,\"tampered_old_state_rejected\":true,\"saved_checkpoint_files\":"<<files<<",\"rendered_battle_frames\":"<<renderedFrames<<",\"full_checkpoint_replays\":"<<replays<<",\"returns\":[";for(unsigned i=0;i<returns.size();++i){if(i)report<<',';report<<"{\"spell\":"<<(i?164:161)<<",\"handoff_frame\":"<<returns[i][0]<<",\"field_ready_frame\":"<<returns[i][1]<<'}';}report<<"],\"casts\":[";for(unsigned i=0;i<casts.size();++i){if(i)report<<',';reportCast(report,casts[i]);}report<<"]}\n";check(bool(report),"Scripted attack evidence write");std::cout<<"SCRIPTED_STRIKES files="<<files<<" full_replays="<<replays<<" returns="<<returns.size()<<'\n';return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
