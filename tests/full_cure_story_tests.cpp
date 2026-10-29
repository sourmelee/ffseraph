#include "battle_full_cure_live_helpers.h"
namespace {
unsigned victory(Session& session){auto& s=*session.s;bool results=false;session.save("full-cure-victory-before-143");
    for(unsigned i=0;i<5000;++i){unsigned key=0;if(i%2==0){const auto owner=menuActor(s);const auto v=s.battle.view();
        if(v.u8(0x7c4c)&&v.i32(0x7c54)==9){check(bool(owner),"Self-target owner");key=targetKey(s,int(*owner));}
        else if(v.u8(0x7c4c)){int target=5;while(target<13&&(!s.battle.actor(target).u8(0)||(s.battle.actor(target).u32(0xb4)&0xc0U)))++target;check(target<13,"Actual enemy target");key=targetKey(s,target);}
        else if(owner)key=commandKey(s,1);else key=confirm;}
        session.tick(key);results|=s.battleGame.current==4&&s.battle.view().u8(0x38);
        if(s.battleGame.current!=4){check(results&&s.battleEnd.completed,"Full Cure route completes results");session.save("full-cure-field-handoff-143");break;}}
    check(s.battleGame.current!=4,"Full Cure victory timed out");const unsigned handoff=s.frame;
    unsigned ticks=0;while(s.fieldSceneReleased||!s.canOpenFieldMenu()){check(ticks++<120,"Field restoration timed out");session.tick();}session.save("full-cure-field-ready-143");return handoff;
}
}
int main(int argc,char** argv){try{
    std::cout<<std::unitbuf;check(argc==4||argc==5,"Expected assets/reports/output and optional --smoke");const bool smoke=argc==5;
    const std::filesystem::path root=argv[1],reports=argv[2],out=argv[3];std::filesystem::create_directories(out);
    const auto stopped=readStoryCheckpoint(reports/"full-cure-original-stop-143.ffs"),before=readStoryCheckpoint(reports/"full-cure-original-before-143.ffs");
    check(stopped.runtime=="0.1.142"&&stopped.boundary.find("Spell 201 execution requires its native family owner")!=std::string::npos,"Independent original142 Full Cure failure");
    std::vector<Cast> casts;std::vector<std::array<unsigned,2>> returns;unsigned files=0,replays=0;std::set<std::vector<std::uint8_t>> verifiedFiles;
    for(const int scenario:{0,1}){const auto dir=out/std::to_string(scenario);std::filesystem::create_directories(dir);Session session(stopped,root,dir);auto& s=*session.s;
        check(session.source.boundary.empty()&&storyStateFingerprint(s)==before.state,"Whole original failure verifies before successful prefix reconstruction");
        auto bad=stopped;bad.state^=1;bool rejected=false;try{Session invalid(bad,root,dir);}catch(const std::exception&){rejected=true;}check(rejected,"Altered original state rejects");
        check(s.battlePersistent.members.at(0).view().i16(0x56)==639&&s.battle.actor(0).i32(0x38)==649,"Menu-prepared separate lab, exact retail gear and sufficient actual MP");
        casts.push_back(cast(session,201,-2,"full-cure-resumed-143",true));check(casts.back().cost==150&&casts.back().targetEffectPlays==1,"Real Full Cure spends150MP once and plays one shared effect");
        casts.push_back(cast(session,39,1,"full-cure-tornado-party-143"));check(s.battle.actor(1).i32(0x30)>=1&&s.battle.actor(1).i32(0x30)<=10,"Real Tornado injures Nacht safely");
        if(!scenario){
            casts.push_back(cast(session,5,1,"full-cure-silence-party-143"));casts.push_back(cast(session,6,1,"full-cure-mini-party-143"));
            check((s.battle.actor(1).u32(0xb4)&0x18U)==0x18U,"Real Silence and Mini coexist");
            casts.push_back(cast(session,167,1,"full-cure-aura-party-143"));casts.push_back(cast(session,21,1,"full-cure-reflect-party-143"));
            check(s.battle.actor(1).i32(0x140)==40&&s.battle.actor(1).i32(0x144)==24&&(s.battle.actor(1).u32(0xb8)&0x20U),"Actual Aura and Reflect coexist with mixed curable ailments");session.save("full-cure-mixed-ailments-143");
        }else{
            casts.push_back(cast(session,35,1,"full-cure-stone-party-143"));check(s.battle.actor(1).u32(0xb4)&0x40U,"Real Break applies Stone on injured Nacht");session.save("full-cure-stone-injury-143");
        }
        const int hp=s.battle.actor(1).i32(0x30);casts.push_back(cast(session,201,-2,"full-cure-recovery-143"));const auto& recovered=casts.back();const auto nacht=s.battle.actor(1);
        check(recovered.hpBefore[1]==hp&&recovered.hpAfter[1]==nacht.i32(0x2c)&&!(nacht.u32(0xb4)&0x5f7fU)&&recovered.pending[1]>0&&recovered.reflectedSources.empty(),"Full Cure actually restores HP and cures targeted original ailments without reflection");
        if(!scenario)check(nacht.i32(0x140)==40&&nacht.i32(0x144)==24&&(nacht.u32(0xb8)&0x20U),"Full Cure preserves active Aura/Reflect; no blanket status reset");
        session.save("full-cure-recovered-143");const auto handoff=victory(session);returns.push_back({handoff,s.frame});files+=unsigned(session.saved.size());if(!smoke)replays+=session.verify(verifiedFiles);
    }
    std::ofstream report(out/(smoke?"full-cure-smoke-143.json":"full-cure-live-143.json"));report<<std::boolalpha<<"{\"runtime\":\""<<checkpointRuntime<<"\",\"smoke_only\":"<<smoke<<",\"original_partial_verified\":true,\"tampered_old_state_rejected\":true,\"saved_checkpoint_files\":"<<files<<",\"full_checkpoint_replays\":"<<replays<<",\"returns\":[";
    for(unsigned i=0;i<returns.size();++i){if(i)report<<',';report<<"{\"scenario\":"<<i<<",\"handoff_frame\":"<<returns[i][0]<<",\"field_ready_frame\":"<<returns[i][1]<<'}';}report<<"],\"spells\":[";
    for(unsigned i=0;i<casts.size();++i){if(i)report<<',';reportCast(report,casts[i]);}report<<"]}\n";check(bool(report),"Full Cure evidence write");
    std::cout<<"FULL_CURE files="<<files<<" full_replays="<<replays<<" completed_returns="<<returns.size()<<'\n';return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
