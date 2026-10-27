#include "auto-command-legacy-136-src/battle_auto_command_live_helpers.h"
int main(int argc,char** argv){try{
 std::cout<<std::unitbuf;check(argc==4,"Expected assets/reports/output");const std::filesystem::path root=argv[1],reports=argv[2],out=argv[3];std::filesystem::create_directories(out);
 for(int spell:{11,16}){const auto dir=out/std::to_string(spell);std::filesystem::create_directories(dir);Session old(readStoryCheckpoint(reports/"hp-magic-survey-before-actions-124.ffs"),root,dir);const auto m=old.s->battlePersistent.magic.at(spell).view();std::cout<<"MAGIC "<<spell<<" mask="<<m.u16(0x40)<<" cost="<<unsigned(m.u8(0x19))<<" effect="<<m.i16(0x46)<<'\n';
 bool stopped=false;try{cast(old,spell,1,"auto-command-original-"+std::to_string(spell)+"-136");}catch(const Unsupported& e){std::cout<<"BOUNDARY "<<spell<<' '<<e.what()<<'\n';stopped=true;}check(stopped,"Baseline135 status spell boundary");std::cout<<"FRAME "<<spell<<' '<<old.s->frame<<" MP "<<old.s->battle.actor(0).i32(0x38)<<'\n';}
 return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
