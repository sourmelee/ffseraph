#include "shape-magic-legacy-135-src/battle_shape_magic_live_helpers.h"
int main(int argc,char** argv){try{
 std::cout<<std::unitbuf;check(argc==4,"Expected assets/reports/output");const std::filesystem::path root=argv[1],reports=argv[2],out=argv[3];std::filesystem::create_directories(out);
 Session old(readStoryCheckpoint(reports/"hp-magic-survey-before-actions-124.ffs"),root,out);
 for(const auto& [id,img]:old.s->battlePersistent.magic){const auto m=img.view();if((m.u16(0x40)&0x170U)&&!m.u16(0x22)&&!m.u16(0x24))std::cout<<"MAGIC "<<id<<" category="<<unsigned(m.u8(0x10))<<" formula="<<m.i16(0x28)<<" mode="<<unsigned(m.u8(0x3e))<<" mask="<<m.u16(0x40)<<" effect="<<m.i16(0x46)<<'\n';}
 for(int id:{427,428,429}){const auto m=old.s->battlePersistent.items.at(id).view();std::cout<<"ITEM "<<id<<" magic="<<m.u16(0x1c)<<" name="<<old.s->battleControls.items.at(id)[0]<<'\n';}
 bool stopped=false;try{cast(old,6,1,"shape-magic-original-mini-135");}catch(const Unsupported& e){std::cout<<"BOUNDARY "<<e.what()<<'\n';stopped=true;}
 check(stopped,"Baseline 134 Mini boundary");std::cout<<"FRAME "<<old.s->frame<<" MP "<<old.s->battle.actor(0).i32(0x38)<<'\n';return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
