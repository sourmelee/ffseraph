#include "utility-legacy-138-src/battle_utility_live_helpers.h"
int main(int argc,char** argv){try{
 std::cout<<std::unitbuf;check(argc==4,"Expected assets/reports/output");const std::filesystem::path root=argv[1],reports=argv[2],out=argv[3];
 for(int spell:{14,21,22}){const auto dir=out/std::to_string(spell);std::filesystem::create_directories(dir);Session old(readStoryCheckpoint(reports/"hp-magic-survey-before-actions-124.ffs"),root,dir);
  bool stopped=false;try{cast(old,spell,1,"utility-magic-original-"+std::to_string(spell)+"-138");}catch(const Unsupported& e){std::cout<<"BOUNDARY "<<spell<<' '<<e.what()<<'\n';stopped=true;}
  check(stopped,"Original137 utility spell boundary");std::cout<<"FRAME "<<spell<<' '<<old.s->frame<<" MP "<<old.s->battle.actor(0).i32(0x38)<<'\n';}
 return 0;}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
