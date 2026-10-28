#include "battle_blue_live_helpers.h"
namespace {
unsigned victory(Session& session){auto& s=*session.s;bool results=false;session.save("blue-magic-victory-before-141");
    for(unsigned i=0;i<5000;++i){unsigned key=0;if(i%2==0){const auto owner=menuActor(s);const auto v=s.battle.view();
        if(v.u8(0x7c4c)&&v.i32(0x7c54)==9){check(bool(owner),"Self-target owner");key=targetKey(s,int(*owner));}
        else if(v.u8(0x7c4c)){int target=5;while(target<13&&(!s.battle.actor(target).u8(0)||(s.battle.actor(target).u32(0xb4)&0xc0U)))++target;check(target<13,"Actual enemy target");key=targetKey(s,target);}
        else if(owner)key=commandKey(s,1);else key=confirm;}
        session.tick(key);results|=s.battleGame.current==4&&s.battle.view().u8(0x38);
        if(s.battleGame.current!=4){check(results&&s.battleEnd.completed,"Blue route completes results");session.save("blue-magic-field-handoff-141");break;}}
    check(s.battleGame.current!=4,"Blue victory timed out");const unsigned handoff=s.frame;
    unsigned ticks=0;while(s.fieldSceneReleased||!s.canOpenFieldMenu()){check(ticks++<120,"Field restoration timed out");session.tick();}session.save("blue-magic-field-ready-141");return handoff;
}
}
int main(int argc,char** argv){try{
    std::cout<<std::unitbuf;check(argc==4||argc==5,"Expected assets/reports/output and optional --smoke/--stop-smoke");const bool smoke=argc==5,stopOnly=smoke&&std::string(argv[4])=="--stop-smoke";
    const std::filesystem::path root=argv[1],reports=argv[2],out=argv[3];std::filesystem::create_directories(out);std::vector<Cast> casts;unsigned files=0,replays=0,stopFrame=0;std::vector<std::array<unsigned,3>> returns;
    if(!stopOnly)for(int id:{155,156,160,163,170,174,187,189,199}){const auto dir=out/std::to_string(id);std::filesystem::create_directories(dir);const auto stopped=readStoryCheckpoint(reports/("blue-magic-original-"+std::to_string(id)+"-stop-141.ffs")),before=readStoryCheckpoint(reports/("blue-magic-original-"+std::to_string(id)+"-before-141.ffs"));
        check(stopped.runtime=="0.1.140"&&stopped.boundary.find("Spell "+std::to_string(id)+" execution requires its native family owner")!=std::string::npos,"Independent original140 Blue failure");Session session(stopped,root,dir);auto& s=*session.s;
        check(session.source.boundary.empty()&&storyStateFingerprint(s)==before.state,"Whole original failure verifies before prefix rebuild");auto bad=stopped;bad.state^=1;bool rejected=false;try{Session invalid(bad,root,dir);}catch(const std::exception&){rejected=true;}check(rejected,"Altered old state rejects");
        casts.push_back(cast(session,id,id==163||id==199?-4:5,"blue-magic-resumed-"+std::to_string(id)+"-141",true));const auto& c=casts.back();
        check(c.hpAfter[5]<c.hpBefore[5]&&c.pending[5]<0,"Actual offensive Blue damage");
        if(id==163||id==199)check(c.hpAfter[6]<c.hpBefore[6]&&c.pending[6]<0&&c.targetEffectPlays==1,"Original all-enemy shared damage and one shared effect");
        if(id==199)for(unsigned k=0;k<13;++k)check(!s.battle.actor(k).u8(0x83d),"Shared foreground priority restored");
        const auto handoff=victory(session);returns.push_back({unsigned(id),handoff,s.frame});files+=unsigned(session.saved.size());if(!smoke)replays+=session.verify();
    }
    {const auto dir=out/"stop";std::filesystem::create_directories(dir);Session session(readStoryCheckpoint(reports/"hp-magic-survey-before-actions-124.ffs"),root,dir);auto& s=*session.s;
     casts.push_back(cast(session,15,-2,"blue-magic-shell-141"));
     for(unsigned k:{0U,1U})check(s.battle.actor(k).i32(0x14c)==24&&s.battle.actor(k).i32(0x1c0)>0,"Actual Shell timed factor prepares surviving Stop targets");
     casts.push_back(cast(session,21,5,"blue-magic-enemy-reflect-141"));check(s.battle.actor(5).u32(0xb8)&0x20U,"Actual Reflect on enemy");
     casts.push_back(cast(session,174,5,"blue-magic-deep-freeze-reflected-141"));const auto& bounce=casts.back();check(bounce.reflectedSources==std::set<int>{5}&&bounce.reflectedDestinations.size()==1,"Actual Blue Reflect source and alternate");const int recipient=*bounce.reflectedDestinations.begin();check(recipient==0||recipient==1,"Original party reflection destination");auto a=s.battle.actor(unsigned(recipient));check(a.i32(0x30)>0&&(a.u32(0xb8)&2U)&&a.i32(0x1b0)>0&&bounce.pending[unsigned(recipient)]<0,"Deep Freeze applies HP damage and actual Stop timer to a living party target");
     int gauge=a.i32(0xa8);unsigned frozen=0;session.save("blue-magic-stop-active-141");
     for(unsigned i=0;i<4000;++i){unsigned key=0;if(i%2==0&&menuActor(s))key=commandKey(s,3);session.tick(key);if(a.u32(0xb8)&2U){check(a.i32(0xa8)==gauge&&menuActor(s)!=std::optional<unsigned>(unsigned(recipient)),"Stopped actor ATB freezes and cannot own a menu");++frozen;if(frozen==3)session.save("blue-magic-stop-frozen-141");}
      else{stopFrame=s.frame;session.save("blue-magic-stop-expired-141");break;}gauge=a.i32(0xa8);}
     check(stopFrame&&frozen>0,"Actual Stop expires after frozen ATB frames");const auto handoff=victory(session);returns.push_back({174,handoff,s.frame});files+=unsigned(session.saved.size());if(!smoke)replays+=session.verify();}
    std::ofstream report(out/(smoke?"blue-magic-smoke-141.json":"blue-magic-live-141.json"));report<<std::boolalpha<<"{\"runtime\":\""<<checkpointRuntime<<"\",\"smoke_only\":"<<smoke<<",\"original_partials_verified\":true,\"tampered_old_states_rejected\":true,\"saved_checkpoint_files\":"<<files<<",\"full_checkpoint_replays\":"<<replays<<",\"stop_expiry_frame\":"<<stopFrame<<",\"returns\":[";
    for(unsigned i=0;i<returns.size();++i){if(i)report<<',';report<<"{\"spell\":"<<returns[i][0]<<",\"handoff_frame\":"<<returns[i][1]<<",\"field_ready_frame\":"<<returns[i][2]<<'}';}report<<"],\"spells\":[";
    for(unsigned i=0;i<casts.size();++i){if(i)report<<',';reportCast(report,casts[i]);}report<<"]}\n";
    std::cout<<"BLUE files="<<files<<" full_replays="<<replays<<" completed_returns="<<returns.size()<<" stop_expiry="<<stopFrame<<'\n';return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
