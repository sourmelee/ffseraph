#include "mega-raise-legacy-144-src/battle_mega_raise_live_helpers.h"
int main(int argc,char** argv){try{
 std::cout<<std::unitbuf;check(argc==4,"Expected assets/reports/output");const std::filesystem::path root=argv[1],reports=argv[2],out=argv[3];
 for(int scenario:{0,1}){const auto dir=out/std::to_string(scenario);std::filesystem::create_directories(dir);check(!std::filesystem::exists(dir/"full-cure-latest-stop-143.ffs"),"Preserve original capture");
  Session old(readStoryCheckpoint(reports/(scenario?"shared-magic-comet-1-129-return.ffs":"hp-magic-survey-before-actions-124.ffs")),root,dir);auto& s=*old.s;
  if(scenario){check(s.battle.actor(1).i32(0x30)==0&&(s.battle.actor(1).u32(0xb4)&0x80U),"Real Comet KO source");useItem(old,424,0,"mega-raise-original-dry-ether-143");}
  check(s.battle.actor(0).i32(0x38)==111,"Original caster MP before Mega Raise");old.save("mega-raise-source-143");bool stopped=false;
  try{for(unsigned i=0;i<2500;++i){unsigned key=0;const auto v=s.battle.view();const auto owner=menuActor(s);
   if(i%2==0&&v.u8(0x6e0d)&&v.i32(0x6e30)<=0){if(owner==std::optional<unsigned>(0)){if(v.u8(0x7c4c))key=targetKey(s,-2);else if(v.i32(0x6e18)==1)key=commandKey(s,5);else if(v.i32(0x6e18)==2)key=toward(s.battleControls.rows.at(s.battle.actor(0).i32(0x478)+1),202);}else if(owner)key=commandKey(s,3);}old.tick(key);}throw std::runtime_error("Mega Raise selection cap");}
  catch(const Unsupported& e){check(std::string(e.what()).find("Spell 202 execution requires its native family owner")!=std::string::npos,"Exact original Mega Raise family guard");stopped=true;std::cout<<"BOUNDARY "<<scenario<<' '<<e.what()<<'\n';}
  check(stopped&&s.battle.actor(0).i32(0x38)==111,"Original Mega Raise failure precedes payment");std::cout<<"FRAME "<<scenario<<' '<<s.frame<<" MP "<<s.battle.actor(0).i32(0x38)<<" NachtHP "<<s.battle.actor(1).i32(0x30)<<'\n';
 }return 0;}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
