#include "battle_drain_live_helpers.h"
namespace {
unsigned victory(Session& session){auto& s=*session.s;bool results=false;session.save("drain-magic-victory-before-139");
    for(unsigned i=0;i<4000;++i){unsigned key=0;if(i%2==0){const auto owner=menuActor(s);const auto v=s.battle.view();
        if(v.u8(0x7c4c)&&v.i32(0x7c54)==9){check(bool(owner),"Self-target owner");key=targetKey(s,int(*owner));}
        else if(v.u8(0x7c4c)){int target=5;while(target<13&&(!s.battle.actor(target).u8(0)||(s.battle.actor(target).u32(0xb4)&0xc0U)))++target;check(target<13,"Actual enemy target");key=targetKey(s,target);}
        else if(owner)key=commandKey(s,1);else key=confirm;}
        session.tick(key);results|=s.battleGame.current==4&&s.battle.view().u8(0x38);
        if(s.battleGame.current!=4){check(results&&s.battleEnd.completed,"Transfer route completes results");session.save("drain-magic-field-handoff-139");return s.frame;}}
    throw std::runtime_error("Transfer victory timed out");
}
}
int main(int argc,char** argv){try{
    std::cout<<std::unitbuf;check(argc==4||argc==5,"Expected assets/reports/output and optional --smoke");const bool smoke=argc==5;
    const std::filesystem::path root=argv[1],reports=argv[2],out=argv[3];std::filesystem::create_directories(out);std::vector<Cast> casts;unsigned files=0,replays=0,handoff=0,field=0;
    for(int id:{34,37}){const auto dir=out/std::to_string(id);std::filesystem::create_directories(dir);const auto stopped=readStoryCheckpoint(reports/("drain-magic-original-"+std::to_string(id)+"-stop-139.ffs")),before=readStoryCheckpoint(reports/("drain-magic-original-"+std::to_string(id)+"-before-139.ffs"));
        check(stopped.runtime=="0.1.138"&&stopped.boundary.find("Spell "+std::to_string(id)+" execution requires its native family owner")!=std::string::npos,"Independent original138 transfer failure");Session session(stopped,root,dir);auto& s=*session.s;
        check(session.source.boundary.empty()&&storyStateFingerprint(s)==before.state,"Whole old failure verifies before prefix rebuild");auto bad=stopped;bad.state^=1;bool rejected=false;try{Session invalid(bad,root,dir);}catch(const std::exception&){rejected=true;}check(rejected,"Altered old state rejects");
        check(s.battleControls.spells.at(34)[0]=="Drain"&&s.battleControls.spells.at(37)[0]=="Osmose","Pinned retail transfer records");
        casts.push_back(cast(session,id,1,"drain-magic-resumed-"+std::to_string(id)+"-139",true));
        if(id==34){check(casts.back().pending[0]>0&&casts.back().pending[1]<0,"Actual Drain queues both HP sides");
            casts.push_back(cast(session,25,0,"drain-magic-fire-self-139"));check(s.battle.actor(0).i32(0x30)>0&&s.battle.actor(0).i32(0x30)<s.battle.actor(0).i32(0x2c),"Actual Fire injures caster without KO");
            casts.push_back(cast(session,34,1,"drain-magic-hp-recovery-139"));const auto& c=casts.back();check(c.hpAfter[0]>c.hpBefore[0]&&c.hpAfter[1]<c.hpBefore[1],"Actual Drain heals caster and damages selected party target");
        }else{
            casts.push_back(cast(session,18,1,"drain-magic-spend-mp-139"));
            casts.push_back(cast(session,37,1,"drain-magic-mp-recovery-139"));const auto& recovered=casts.back();check(recovered.mpAfter>recovered.mpBefore&&recovered.mpAfterActor[1]<recovered.mpBeforeActor[1]&&recovered.pendingMP[0]>0&&recovered.pendingMP[1]<0,"Actual Osmose transfers available MP after cost");
            unsigned drains=0;while(s.battle.actor(5).i32(0x38)>0){check(++drains<16,"Actual enemy MP drain must converge");casts.push_back(cast(session,37,5,"drain-magic-enemy-mp-"+std::to_string(drains)+"-139"));check(casts.back().mpAfterActor[5]<casts.back().mpBeforeActor[5],"Actual Osmose depletes enemy MP");}
            casts.push_back(cast(session,37,5,"drain-magic-empty-mp-139"));const auto& empty=casts.back();check(empty.mpBeforeActor[5]==0&&empty.mpAfterActor[5]==0&&empty.mpBefore-empty.mpAfter==empty.cost&&!empty.pendingMP[0],"Empty enemy MP gives no refund and pays original cost");
            casts.push_back(cast(session,34,5,"drain-magic-enemy-hp-139"));check(casts.back().pending[5]<0&&casts.back().pending[0]>0,"Enemy Drain queues original damage and recovery");
            handoff=victory(session);unsigned ticks=0;while(s.fieldSceneReleased||!s.canOpenFieldMenu()){check(ticks++<120,"Field restoration timed out");session.tick();}field=s.frame;session.save("drain-magic-field-ready-139");
        }
        files+=unsigned(session.saved.size());if(!smoke)replays+=session.verify();
    }
    std::ofstream report(out/(smoke?"drain-magic-smoke-139.json":"drain-magic-live-139.json"));report<<std::boolalpha<<"{\"runtime\":\""<<checkpointRuntime<<"\",\"smoke_only\":"<<smoke<<",\"original_partials_verified\":true,\"tampered_old_states_rejected\":true,\"saved_checkpoint_files\":"<<files<<",\"full_checkpoint_replays\":"<<replays<<",\"handoff_frame\":"<<handoff<<",\"field_ready_frame\":"<<field<<",\"spells\":[";
    for(unsigned i=0;i<casts.size();++i){if(i)report<<',';reportCast(report,casts[i]);}report<<"]}\n";
    std::cout<<"TRANSFERS files="<<files<<" full_replays="<<replays<<" handoff="<<handoff<<" field="<<field<<'\n';return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
