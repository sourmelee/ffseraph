#include "battle_utility_live_helpers.h"
namespace {
struct BlinkBlock{unsigned frame=0;int before=0,after=0,hp=0;};
std::vector<BlinkBlock> consumeBlink(Session& session){auto& s=*session.s;auto a=s.battle.actor(1);check((a.u32(0xb8)&4U)&&a.i32(0x1dc)==2,"Actual Blink starts with two charges");
    std::vector<BlinkBlock> blocks;session.save("utility-magic-blink-blocks-before-138");int prior=2;
    for(unsigned i=0;i<7000;++i){unsigned key=0;if(i%2==0&&menuActor(s))key=commandKey(s,3);const int hp=a.i32(0x30);session.tick(key);const int next=a.i32(0x1dc);
        if(next!=prior){check(prior-next==1&&a.i32(0x30)==hp&&!a.i32(0xc8)&&!a.i32(0xcc),"Actual enemy physical attack spends one charge without HP damage");blocks.push_back({s.frame,prior,next,hp});session.save("utility-magic-blink-block-"+std::to_string(blocks.size())+"-138");prior=next;}
        if(!(a.u32(0xb8)&4U)){check(blocks.size()==2&&next==0,"Two real physical attacks exhaust Blink");return blocks;}}
    throw std::runtime_error("Actual enemies did not consume both Blink charges");
}
unsigned victory(Session& session){auto& s=*session.s;bool results=false;session.save("utility-magic-victory-before-138");
    for(unsigned i=0;i<4000;++i){unsigned key=0;if(i%2==0){const auto owner=menuActor(s);const auto v=s.battle.view();
        if(v.u8(0x7c4c)&&v.i32(0x7c54)==9){check(bool(owner),"Self-target owner");key=targetKey(s,int(*owner));}
        else if(v.u8(0x7c4c)){int target=5;while(target<13&&(!s.battle.actor(target).u8(0)||(s.battle.actor(target).u32(0xb4)&0xc0U)))++target;check(target<13,"Actual enemy target");key=targetKey(s,target);}
        else if(owner)key=commandKey(s,1);else key=confirm;}
        session.tick(key);results|=s.battleGame.current==4&&s.battle.view().u8(0x38);
        if(s.battleGame.current!=4){check(results&&s.battleEnd.completed,"Utility route completes real results");session.save("utility-magic-field-handoff-138");return s.frame;}}
    throw std::runtime_error("Utility victory timed out");
}
void checkBounce(const Cast& c,int original,int minDestination,int maxDestination){
    check(c.reflectedSources==std::set<int>{original}&&c.reflectedDestinations.size()==1,"Original single reflected target and alternate");const int d=*c.reflectedDestinations.begin();
    check(d>=minDestination&&d<=maxDestination&&c.effects.count(45),"Native opposite-side alternate and retail Reflect shield effect");
    check(c.hitByFlags[d]&0x80U,"Reflected party spell retains native caster attribution");
}
}
int main(int argc,char** argv){try{
    std::cout<<std::unitbuf;check(argc==4||argc==5,"Expected assets/reports/output and optional --smoke");const bool smoke=argc==5;
    const std::filesystem::path root=argv[1],reports=argv[2],out=argv[3];std::filesystem::create_directories(out);std::vector<Cast> casts;std::vector<BlinkBlock> blocks;unsigned files=0,replays=0,handoff=0,field=0,expiry=0;
    for(int id:{14,21,22}){const auto dir=out/std::to_string(id);std::filesystem::create_directories(dir);const auto stopped=readStoryCheckpoint(reports/("utility-magic-original-"+std::to_string(id)+"-stop-138.ffs")),before=readStoryCheckpoint(reports/("utility-magic-original-"+std::to_string(id)+"-before-138.ffs"));
        check(stopped.runtime=="0.1.137"&&stopped.boundary.find("Spell "+std::to_string(id)+" execution requires its native family owner")!=std::string::npos,"Independent original137 utility failure");Session session(stopped,root,dir);auto& s=*session.s;
        check(session.source.boundary.empty()&&storyStateFingerprint(s)==before.state,"Complete old failure verifies before prefix rebuild");auto bad=stopped;bad.state^=1;bool rejected=false;try{Session invalid(bad,root,dir);}catch(const std::exception&){rejected=true;}check(rejected,"Altered old utility state rejects");
        check(s.battleControls.spells.at(18)[0]=="Haste","Pinned retail Haste record");
        casts.push_back(cast(session,id,1,"utility-magic-resumed-"+std::to_string(id)+"-138",true));
        if(id==14)blocks=consumeBlink(session);
        else if(id==21){check(s.battle.actor(1).u32(0xb8)&0x20U,"Actual Reflect applies");session.save("utility-magic-reflect-glow-138");
            casts.push_back(cast(session,1,1,"utility-magic-reflected-cure-138"));checkBounce(casts.back(),1,5,12);
            session.save("utility-magic-reflect-expiry-before-138");unsigned ticks=0;while(s.battle.actor(1).u32(0xb8)&0x20U){check(ticks++<7000,"Natural Reflect expiry timed out");unsigned key=ticks%2==0&&menuActor(s)?commandKey(s,3):0;session.tick(key);}expiry=s.frame;check(!s.battle.actor(1).i32(0x1e0),"Original Reflect timer naturally reaches zero");session.save("utility-magic-reflect-expired-138");
            casts.push_back(cast(session,21,1,"utility-magic-reflect-reapply-138"));check(s.battle.actor(1).u32(0xb8)&0x20U,"Reflect reapplies through actual input");
            casts.push_back(cast(session,22,1,"utility-magic-dispel-reflect-138"));check(casts.back().reflectedSources.empty()&&!(s.battle.actor(1).u32(0xb8)&0x20U)&&!s.battle.actor(1).i32(0x1e0),"Retail Dispel is unreflectable and directly removes Reflect");
        }else{
            casts.push_back(cast(session,18,1,"utility-magic-dispel-haste-138"));check(s.battle.actor(1).i32(0x138)==24,"Actual Haste applies before Dispel");
            casts.push_back(cast(session,14,1,"utility-magic-dispel-blink-138"));check(s.battle.actor(1).u32(0xb8)&4U,"Actual Blink applies before Dispel");
            casts.push_back(cast(session,22,1,"utility-magic-dispel-buffs-138"));const auto a=s.battle.actor(1);check(a.i32(0x138)==16&&!a.i32(0x1b4)&&!(a.u32(0xb8)&4U)&&!a.i32(0x1dc),"Actual Dispel clears Haste and Blink through original selective reset");
            handoff=victory(session);unsigned neutral=0;while(s.fieldSceneReleased||!s.canOpenFieldMenu()){check(neutral++<120,"Field restoration timed out");session.tick();}field=s.frame;session.save("utility-magic-field-ready-138");
        }
        files+=unsigned(session.saved.size());if(!smoke)replays+=session.verify();
    }
    std::ofstream report(out/(smoke?"utility-magic-smoke-138.json":"utility-magic-live-138.json"));report<<std::boolalpha<<"{\"runtime\":\""<<checkpointRuntime<<"\",\"smoke_only\":"<<smoke<<",\"original_partials_verified\":true,\"tampered_old_states_rejected\":true,\"saved_checkpoint_files\":"<<files<<",\"full_checkpoint_replays\":"<<replays<<",\"handoff_frame\":"<<handoff<<",\"field_ready_frame\":"<<field<<",\"reflect_expiry_frame\":"<<expiry<<",\"blink_blocks\":[";
    for(unsigned i=0;i<blocks.size();++i){if(i)report<<',';const auto b=blocks[i];report<<"{\"frame\":"<<b.frame<<",\"before\":"<<b.before<<",\"after\":"<<b.after<<",\"hp\":"<<b.hp<<'}';}report<<"],\"spells\":[";for(unsigned i=0;i<casts.size();++i){if(i)report<<',';reportCast(report,casts[i]);}report<<"]}\n";
    std::cout<<"UTILITIES files="<<files<<" full_replays="<<replays<<" blink_blocks="<<blocks.size()<<" expiry="<<expiry<<" field="<<field<<'\n';return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
