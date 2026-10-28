#include "support-legacy-142-src/battle_support_live_helpers.h"
int main(int argc,char** argv){try{
 std::cout<<std::unitbuf;check(argc==4,"Expected assets/reports/output");const std::filesystem::path root=argv[1],reports=argv[2],out=argv[3];
 for(int spell:{166,167,179,182,190,191}){const auto dir=out/std::to_string(spell);std::filesystem::create_directories(dir);check(!std::filesystem::exists(dir/"blue-magic-latest-stop-141.ffs"),"Preserve existing original capture");Session old(readStoryCheckpoint(reports/"hp-magic-survey-before-actions-124.ffs"),root,dir);auto& s=*old.s;bool stopped=false;
  try{for(unsigned tick=0;tick<2500;++tick){unsigned key=0;const auto v=s.battle.view();const auto owner=menuActor(s);
   if(tick%2==0&&v.u8(0x6e0d)&&v.i32(0x6e30)<=0){if(owner==std::optional<unsigned>(0)){
    if(v.u8(0x7c4c))key=targetKey(s,spell==166?-6:spell==167?1:spell==191?-4:-2);else if(v.i32(0x6e18)==1)key=commandKey(s,5);else if(v.i32(0x6e18)==2)key=toward(s.battleControls.rows.at(s.battle.actor(0).i32(0x478)+1),spell);
   }else if(owner)key=commandKey(s,3);}
   old.tick(key);
  }throw std::runtime_error("Original support selection timed out");}
  catch(const Unsupported& e){std::cout<<"BOUNDARY "<<spell<<' '<<e.what()<<'\n';stopped=true;}
  check(stopped,"Original141 support boundary");check(s.battle.actor(0).i32(0x38)==111,"Original boundary precedes payment");std::cout<<"FRAME "<<spell<<' '<<s.frame<<" MP "<<s.battle.actor(0).i32(0x38)<<'\n';}
 return 0;}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
