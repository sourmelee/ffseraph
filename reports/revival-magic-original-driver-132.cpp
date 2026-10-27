#include "revival-magic-legacy-132-src/battle_magic_live_helpers.h"
int main(int argc,char** argv){try{std::cout<<std::unitbuf;check(argc==4,"Expected assets/reports/output");const std::filesystem::path root=argv[1],reports=argv[2],out=argv[3];std::filesystem::create_directories(out);
    const auto prefix=readStoryCheckpoint(reports/"shared-magic-comet-1-129-return.ffs");Session old(prefix,root,out);
    for(const auto& [id,img]:old.s->battlePersistent.magic){const auto m=img.view();if(m.u8(0x3e)){std::cout<<"RECORD "<<id<<' ';for(auto byte:m.bytes().data)std::cout<<std::hex<<unsigned(byte)<<',';std::cout<<std::dec<<'\n';}}
    for(const auto& [id,img]:old.s->battlePersistent.items)if(old.s->battleControls.items.at(id)[0].find("Phoenix")!=std::string::npos)std::cout<<"PHOENIX item="<<id<<" magic="<<img.view().u16(0x22)<<" action="<<unsigned(old.s->battlePersistent.commands.at(2).view().u8(0x26))<<'\n';
    bool stopped=false;try{cast(old,9,1,"revival-magic-legacy-raise-132");}catch(const Unsupported& e){check(std::string(e.what())=="BattleScene retained Spell 9 execution requires its native family owner: formation 1 from Map 1","Exact old131 Raise boundary");stopped=true;}
    check(stopped,"Baseline131 retains Raise boundary");std::cout<<"Actual baseline131 Raise stop frame="<<old.s->frame<<" MP="<<old.s->battle.actor(0).i32(0x38)<<'\n';return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
