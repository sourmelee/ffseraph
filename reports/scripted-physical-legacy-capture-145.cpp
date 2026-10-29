#include "scripted-physical-legacy-145-src/battle_scripted_physical_live_helpers.h"
int main(int argc,char** argv){try{
 std::cout<<std::unitbuf;check(argc==4,"Expected assets/reports/output");const std::filesystem::path root=argv[1],reports=argv[2],out=argv[3];
 for(int mid:{158,159}){const auto dir=out/std::to_string(mid);std::filesystem::create_directories(dir);check(!std::filesystem::exists(dir/"mega-raise-latest-stop-144.ffs"),"Preserve original capture");
  Session old(readStoryCheckpoint(reports/"hp-magic-survey-before-actions-124.ffs"),root,dir);auto& s=*old.s;old.save("scripted-physical-source-144");bool stopped=false;
  try{for(unsigned i=0;i<2500;++i){unsigned key=0;const auto v=s.battle.view();const auto owner=menuActor(s);
   if(i%2==0&&v.u8(0x6e0d)&&v.i32(0x6e30)<=0){if(owner==std::optional<unsigned>(0)){if(v.u8(0x7c4c))key=targetKey(s,mid==159?-4:5);else if(v.i32(0x6e18)==1)key=commandKey(s,5);else if(v.i32(0x6e18)==2)key=toward(s.battleControls.rows.at(s.battle.actor(0).i32(0x478)+1),mid);}else if(owner)key=commandKey(s,3);}old.tick(key);}throw std::runtime_error("Scripted attack selection cap");}
  catch(const Unsupported& e){check(std::string(e.what()).find("Spell "+std::to_string(mid)+" execution requires its native family owner")!=std::string::npos,"Exact original family guard");stopped=true;std::cout<<"BOUNDARY "<<mid<<' '<<e.what()<<'\n';}
  check(stopped&&s.battle.actor(0).i32(0x38)==111,"Original scripted attack failure precedes payment");std::cout<<"FRAME "<<mid<<' '<<s.frame<<" MP "<<s.battle.actor(0).i32(0x38)<<'\n';
 }return 0;}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
