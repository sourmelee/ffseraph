#include "battle_formula_live_helpers.h"
namespace {
unsigned victory(Session& session){auto& s=*session.s;bool results=false;session.save("formula-magic-victory-before-140");
    for(unsigned i=0;i<5000;++i){unsigned key=0;if(i%2==0){const auto owner=menuActor(s);const auto v=s.battle.view();
        if(v.u8(0x7c4c)&&v.i32(0x7c54)==9){check(bool(owner),"Self-target owner");key=targetKey(s,int(*owner));}
        else if(v.u8(0x7c4c)){int target=5;while(target<13&&(!s.battle.actor(target).u8(0)||(s.battle.actor(target).u32(0xb4)&0xc0U)))++target;check(target<13,"Actual enemy target");key=targetKey(s,target);}
        else if(owner)key=commandKey(s,1);else key=confirm;}
        session.tick(key);results|=s.battleGame.current==4&&s.battle.view().u8(0x38);
        if(s.battleGame.current!=4){check(results&&s.battleEnd.completed,"Formula route completes results");session.save("formula-magic-field-handoff-140");return s.frame;}}
    throw std::runtime_error("Formula victory timed out");
}
void remainingHP(const FieldStoryRuntime& s,unsigned slot){const auto a=s.battle.actor(slot);check(a.i32(0x30)>=1&&a.i32(0x30)<=10,"Retail Tornado leaves original bounded remaining HP");check(!a.u8(0x632)&&!a.i32(0x634),"Existing damage owner consumes exact HP override markers");}
}
int main(int argc,char** argv){try{
    std::cout<<std::unitbuf;check(argc==4||argc==5,"Expected assets/reports/output and optional --smoke");const bool smoke=argc==5;
    const std::filesystem::path root=argv[1],reports=argv[2],out=argv[3];std::filesystem::create_directories(out);std::vector<Cast> casts;std::vector<ItemCast> items;unsigned files=0,replays=0,handoff=0,field=0;
    for(int id:{39,173}){const auto dir=out/std::to_string(id);std::filesystem::create_directories(dir);const auto stopped=readStoryCheckpoint(reports/("formula-magic-original-"+std::to_string(id)+"-stop-140.ffs")),before=readStoryCheckpoint(reports/("formula-magic-original-"+std::to_string(id)+"-before-140.ffs"));
        check(stopped.runtime=="0.1.139"&&stopped.boundary.find("Spell "+std::to_string(id)+" execution requires its native family owner")!=std::string::npos,"Independent original139 formula failure");Session session(stopped,root,dir);auto& s=*session.s;
        check(session.source.boundary.empty()&&storyStateFingerprint(s)==before.state,"Whole original failure verifies before prefix rebuild");auto bad=stopped;bad.state^=1;bool rejected=false;try{Session invalid(bad,root,dir);}catch(const std::exception&){rejected=true;}check(rejected,"Altered old state rejects");
        check(s.battleControls.spells.at(39)[0]=="Tornado"&&s.battleControls.spells.at(173)[0]=="White Wind","Pinned retail formula records");
        casts.push_back(cast(session,id,id==39?1:-2,"formula-magic-resumed-"+std::to_string(id)+"-140",true));
        if(id==39){remainingHP(s,1);session.save("formula-magic-remaining-hp-140");items.push_back(useItem(session,420,1,"formula-magic-safety-potion-140"));
            casts.push_back(cast(session,173,-2,"formula-magic-party-recovery-140"));check(casts.back().hpAfter[1]>casts.back().hpBefore[1]&&casts.back().pending[0]>0&&casts.back().pending[1]>0,"Actual Blue menu heals both party members");
        }else{
            casts.push_back(cast(session,14,0,"formula-magic-blink-140"));check(s.battle.actor(0).u32(0xb8)&4U,"Actual Blink protects the low-HP test");
            casts.push_back(cast(session,39,0,"formula-magic-self-tornado-140"));remainingHP(s,0);
            items.push_back(useItem(session,423,0,"formula-magic-ether-140"));check(s.battle.actor(0).i32(0x38)>=45,"Actual Ether restores enough MP");
            casts.push_back(cast(session,173,-2,"formula-magic-current-hp-heal-140"));const auto& c=casts.back();check(c.hpBefore[0]>=1&&c.hpBefore[0]<=10&&c.pending[0]==c.hpBefore[0]&&c.pending[1]==c.hpBefore[0],"White Wind scales from actual caster current HP, not maximum HP");
            check(c.hpAfter[0]>c.hpBefore[0]&&c.hpAfter[0]<=20,"Actual low-HP caster receives the current-HP heal");
            handoff=victory(session);unsigned ticks=0;while(s.fieldSceneReleased||!s.canOpenFieldMenu()){check(ticks++<120,"Field restoration timed out");session.tick();}field=s.frame;session.save("formula-magic-field-ready-140");
        }
        files+=unsigned(session.saved.size());if(!smoke)replays+=session.verify();
    }
    std::ofstream report(out/(smoke?"formula-magic-smoke-140.json":"formula-magic-live-140.json"));report<<std::boolalpha<<"{\"runtime\":\""<<checkpointRuntime<<"\",\"smoke_only\":"<<smoke<<",\"original_partials_verified\":true,\"tampered_old_states_rejected\":true,\"saved_checkpoint_files\":"<<files<<",\"full_checkpoint_replays\":"<<replays<<",\"handoff_frame\":"<<handoff<<",\"field_ready_frame\":"<<field<<",\"spells\":[";
    for(unsigned i=0;i<casts.size();++i){if(i)report<<',';reportCast(report,casts[i]);}report<<"],\"items\":[";for(unsigned i=0;i<items.size();++i){if(i)report<<',';itemReport(report,items[i]);}report<<"]}\n";
    std::cout<<"FORMULAS files="<<files<<" full_replays="<<replays<<" handoff="<<handoff<<" field="<<field<<'\n';return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
