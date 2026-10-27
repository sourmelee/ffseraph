#include "battle_petrify_live_helpers.h"

int main(int argc,char** argv){try{
    check(argc==3||argc==4,"Expected assets/reports and optional --expect-cleanup-boundary");
    const std::filesystem::path root=argv[1],reports=argv[2];
    const auto c=readStoryCheckpoint(reports/"hp-magic-survey-before-actions-124.ffs");
    StoryReplay load(c,storyAssetFingerprint(root),10,root,[&](auto& s){configure(s,root);});
    while(!load.step()){}auto s=load.take();
    // Isolated adapter setup, never a live input route or a saved replay.
    // Native AddSlowlyStone/interval fixtures establish count19 -> Stone and
    // original dead-status/guard/command cleanup. Exercise the runtime wiring.
    auto a=s->battle.actor(1);check(a.u8(0)&&a.i32(0x14)==0&&!(a.u32(0xb4)&0xc0U),"Original live party context");
    const int hp=a.i32(0x30);a.put32(0xb4,0x100);a.put32(0x1f8,19);a.put32(0x1f4,0);
    a.put32(0xb8,a.u32(0xb8)|0x10800000U);a.put32(0xc0,a.u32(0xc0)|0x100U);
    s->battleSchedulerMain.stage=14;s->battleSchedulerMain.held=false;
    try{for(unsigned i=0;i<90&&!(a.u32(0xb4)&0x40U);++i)check(!s->tick().service,"Isolated interval requires no unowned field service");}
    catch(const Unsupported& e){if(argc==4&&std::string(e.what()).find("Death requires native ClsChrGuard")!=std::string::npos){std::cout<<"Reproduced missing runtime cleanup callback before correction\n";return 0;}throw;}
    check(argc==3,"Expected pre-correction cleanup boundary was not reproduced");
    check((a.u32(0xb4)&0x140U)==0x40U&&a.i32(0x30)==hp,"Original party petrification retains HP");
    check(!a.i32(0x1f8)&&!(a.u32(0xb8)&0x10800000U)&&!(a.u32(0xc0)&0x100U),"Actual runtime invokes original counter/guard cleanup");
    check(!a.i32(0x638)&&!a.i32(0x420)&&a.u32(0xa8)==100,"Actual runtime invokes original command cleanup");
    std::cout<<"Isolated runtime party gradual-Stone completion, HP, counter/guard/command cleanup passed; no checkpoint written\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
