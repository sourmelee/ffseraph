#include "consumable-magic-legacy-133-src/battle_magic_live_helpers.h"
int main(int argc,char** argv){try{std::cout<<std::unitbuf;check(argc==4,"Expected assets/reports/output");const std::filesystem::path root=argv[1],reports=argv[2],out=argv[3];std::filesystem::create_directories(out);
    Session old(readStoryCheckpoint(reports/"shared-magic-comet-1-129-return.ffs"),root,out);auto& s=*old.s;int phoenix=0;
    for(const auto& [id,img]:s.battlePersistent.items){const auto item=img.view();if(item.u16(0x1c)&&item.u16(0x20)&4U){std::cout<<"ITEM "<<id<<" name="<<s.battleControls.items.at(id)[0]<<" magic="<<item.u16(0x1c)<<" type="<<unsigned(item.u8(0x10))<<" flags="<<item.u16(0x20)<<" equipflags="<<item.u16(0x26)<<'\n';if(s.battleControls.items.at(id)[0]=="Phoenix Down")phoenix=id;}}
    for(const auto& [id,img]:s.battlePersistent.magic)if(img.view().u8(0x10)==0){std::cout<<"RECORD "<<id<<' ';for(auto byte:img.view().bytes().data)std::cout<<std::hex<<unsigned(byte)<<',';std::cout<<std::dec<<'\n';}
    check(phoenix==426,"Actual retail Phoenix Down id");bool stopped=false;
    try{for(unsigned i=0;i<2500;++i){unsigned key=0;const auto v=s.battle.view();const auto owner=menuActor(s);if(i%2==0&&v.u8(0x6e0d)&&v.i32(0x6e30)<=0){if(owner==std::optional<unsigned>(0)){if(v.u8(0x7c4c))key=targetKey(s,1);else if(v.i32(0x6e18)==1)key=commandKey(s,2);else if(v.i32(0x6e18)==3)key=toward(s.battleControls.rows.at(s.battle.actor(0).i32(0x478)+1),phoenix);}else if(owner)key=commandKey(s,3);}old.tick(key);}}
    catch(const Unsupported& e){std::cout<<"BASELINE_BOUNDARY "<<e.what()<<'\n';stopped=true;}
    check(stopped,"Original132 Phoenix Down retains its execution boundary");std::cout<<"Captured original132 frame="<<s.frame<<" MP="<<s.battle.actor(0).i32(0x38)<<" stock="<<s.banks.inventory->counts.at(s.banks.inventory->activeBag).at(phoenix)<<'\n';return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
