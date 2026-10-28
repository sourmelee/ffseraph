#include "battle_support_live_helpers.h"
#include "battle_hud.h"
namespace {
unsigned victory(Session& session){auto& s=*session.s;bool results=false;session.save("support-magic-victory-before-142");
    for(unsigned i=0;i<5000;++i){unsigned key=0;if(i%2==0){const auto owner=menuActor(s);const auto v=s.battle.view();
        if(v.u8(0x7c4c)&&v.i32(0x7c54)==9){check(bool(owner),"Self-target owner");key=targetKey(s,int(*owner));}
        else if(v.u8(0x7c4c)){int target=5;while(target<13&&(!s.battle.actor(target).u8(0)||(s.battle.actor(target).u32(0xb4)&0xc0U)))++target;check(target<13,"Actual enemy target");key=targetKey(s,target);}
        else if(owner)key=commandKey(s,1);else key=confirm;}
        session.tick(key);results|=s.battleGame.current==4&&s.battle.view().u8(0x38);
        if(s.battleGame.current!=4){check(results&&s.battleEnd.completed,"Support route completes results");session.save("support-magic-field-handoff-142");break;}}
    check(s.battleGame.current!=4,"Support victory timed out");const unsigned handoff=s.frame;
    unsigned ticks=0;while(s.fieldSceneReleased||!s.canOpenFieldMenu()){check(ticks++<120,"Field restoration timed out");session.tick();}session.save("support-magic-field-ready-142");return handoff;
}
void idle(Session& session,unsigned i){unsigned key=0;if(i%2==0&&menuActor(*session.s))key=commandKey(*session.s,3);session.tick(key);}
void factor(const FieldStoryRuntime& s,unsigned k,unsigned field,unsigned timer,int expected){check(s.battle.actor(k).i32(field)==expected&&s.battle.actor(k).i32(timer)>0,"Actual native support factor and positive timer");}
bool icon(const FieldStoryRuntime& s,const BattleAnimation& animation,int wanted){const auto draws=battlePartyHud(s.battle,5,animation,false,[](int){return std::string{};},[](int){return std::string{};},1);return std::any_of(draws.begin(),draws.end(),[&](const auto& d){return d.kind==BattleHudKind::icon&&d.value==wanted;});}
unsigned expiry(Session& session,int id){auto& s=*session.s;bool expired=false;for(unsigned i=0;i<5000;++i){idle(session,i);expired=true;
    for(unsigned k=0;k<2;++k){const auto a=s.battle.actor(k);if(id==179)expired&=a.i32(0x138)==16;else expired&=a.i32(0x140)==32&&a.i32(0x144)==32&&(id!=182||a.i32(0x14c)==32);}
    if(expired)break;check(s.battleGame.current==4,"Support expiry remains in encounter");}
    check(expired,"Support factors return to neutral under actual scheduler/UI Defend inputs");session.save("support-magic-expired-142");return s.frame;
}
}
int main(int argc,char** argv){try{
    std::cout<<std::unitbuf;check(argc==4||argc==5,"Expected assets/reports/output and optional --smoke");const bool smoke=argc==5;
    const std::filesystem::path root=argv[1],reports=argv[2],out=argv[3];std::filesystem::create_directories(out);const auto hud=prepareBattleHudAssets(root);
    std::vector<Cast> casts;std::vector<ItemCast> items;unsigned files=0,replays=0;std::vector<std::array<unsigned,4>> returns;
    for(int id:{166,167,179,182,190,191}){const auto dir=out/std::to_string(id);std::filesystem::create_directories(dir);const auto stopped=readStoryCheckpoint(reports/("support-magic-original-"+std::to_string(id)+"-stop-142.ffs")),before=readStoryCheckpoint(reports/("support-magic-original-"+std::to_string(id)+"-before-142.ffs"));
        check(stopped.runtime=="0.1.141"&&stopped.boundary.find("Spell "+std::to_string(id)+" execution requires its native family owner")!=std::string::npos,"Independent original141 support failure");Session session(stopped,root,dir);auto& s=*session.s;
        check(session.source.boundary.empty()&&storyStateFingerprint(s)==before.state,"Whole original failure verifies before prefix reconstruction");auto bad=stopped;bad.state^=1;bool rejected=false;try{Session invalid(bad,root,dir);}catch(const std::exception&){rejected=true;}check(rejected,"Altered original state rejects");
        casts.push_back(cast(session,id,id==166?-6:id==167?1:id==191?-4:-2,"support-magic-resumed-"+std::to_string(id)+"-142",true));unsigned expired=0;
        if(id==166){const auto& all=casts.back();for(unsigned k:{0U,1U,5U,6U})check(all.pending[k]>0,"Lively Lied queues native healing to both partitions");check(all.targetEffectPlays==1,"Both-side heal has one shared effect");
            casts.push_back(cast(session,39,5,"support-magic-tornado-enemy-142"));check(s.battle.actor(5).i32(0x30)>=1&&s.battle.actor(5).i32(0x30)<=10,"Real Tornado safely injures enemy without a continuing ailment");session.save("support-magic-enemy-injured-142");
            casts.push_back(cast(session,25,1,"support-magic-fire-party-142"));check(s.battle.actor(1).i32(0x30)>0&&s.battle.actor(1).i32(0x30)<s.battle.actor(1).i32(0x2c),"Real Fire injures party target");
            casts.push_back(cast(session,166,-6,"support-magic-both-side-recovery-142"));const auto& recovery=casts.back();check(recovery.hpAfter[1]>recovery.hpBefore[1]&&recovery.hpAfter[5]>recovery.hpBefore[5]&&recovery.pending[1]>0&&recovery.pending[5]>0,"Lively Lied actually heals injured party and enemy");
        }else if(id==167){factor(s,1,0x140,0x1b8,40);factor(s,1,0x144,0x1bc,24);check(icon(s,hud.animation,0x70)&&icon(s,hud.animation,0x72),"Aura uses existing attack/protect HUD icons");session.save("support-magic-aura-active-142");
            const int old=s.battle.actor(1).i32(0x1b8);unsigned ticks=0;while(s.battle.actor(1).i32(0x1b8)>old-30){check(ticks<800,"Aura timer progression timed out");idle(session,ticks++);}const int prior=s.battle.actor(1).i32(0x1b8);
            casts.push_back(cast(session,167,1,"support-magic-aura-refresh-142"));factor(s,1,0x140,0x1b8,40);check(s.battle.actor(1).i32(0x1b8)>prior,"Real Aura refresh extends existing attack-up timer");session.save("support-magic-aura-refreshed-142");expired=expiry(session,id);
        }else if(id==179){for(unsigned k:{0U,1U})factor(s,k,0x138,0x1b4,24);check(icon(s,hud.animation,0x76),"Hastega has real Haste HUD icon");session.save("support-magic-hastega-active-142");expired=expiry(session,id);
        }else if(id==182){for(unsigned k:{0U,1U}){factor(s,k,0x140,0x1b8,40);factor(s,k,0x144,0x1bc,24);factor(s,k,0x14c,0x1c0,24);check(s.battle.actor(k).i32(0x1b8)==s.battle.actor(k).i32(0x1bc)&&s.battle.actor(k).i32(0x1b8)==s.battle.actor(k).i32(0x1c0),"Mighty Wall applies three native timers together");}
            check(icon(s,hud.animation,0x70)&&icon(s,hud.animation,0x72)&&icon(s,hud.animation,0x74),"Mighty Wall shows all three real factor icons");session.save("support-magic-mighty-wall-active-142");expired=expiry(session,id);
        }else if(id==190){casts.push_back(cast(session,5,1,"support-magic-silence-party-142"));casts.push_back(cast(session,6,1,"support-magic-mini-party-142"));check((s.battle.actor(1).u32(0xb4)&0x18U)==0x18U,"Real Silence and Mini create mixed curable statuses");session.save("support-magic-curable-party-142");
            items.push_back(useItem(session,424,0,"support-magic-cure-dry-ether-142"));casts.push_back(cast(session,190,-2,"support-magic-esunaga-cure-142"));check(!(s.battle.actor(1).u32(0xb4)&0x18U)&&(casts.back().statusBefore[1]&0x18U)==0x18U,"Esunaga actually removes Silence and Mini");
        }else if(id==191){casts.push_back(cast(session,15,5,"support-magic-enemy-shell-142"));casts.push_back(cast(session,21,5,"support-magic-enemy-reflect-142"));factor(s,5,0x14c,0x1c0,24);check(s.battle.actor(5).u32(0xb8)&0x20U,"Real enemy Shell and Reflect setup");session.save("support-magic-buffed-enemy-142");
            items.push_back(useItem(session,424,0,"support-magic-dispel-dry-ether-142"));casts.push_back(cast(session,191,-4,"support-magic-dispelga-buffs-142"));const auto enemy=s.battle.actor(5);check(enemy.i32(0x14c)==32&&!enemy.i32(0x1c0)&&!(enemy.u32(0xb8)&0x20U)&&!enemy.i32(0x1e0)&&casts.back().reflectedSources.empty(),"Unreflectable Dispelga actually clears enemy Shell and Reflect");
        }
        const auto handoff=victory(session);returns.push_back({unsigned(id),handoff,s.frame,expired});files+=unsigned(session.saved.size());if(!smoke)replays+=session.verify();
    }
    std::ofstream report(out/(smoke?"support-magic-smoke-142.json":"support-magic-live-142.json"));report<<std::boolalpha<<"{\"runtime\":\""<<checkpointRuntime<<"\",\"smoke_only\":"<<smoke<<",\"original_partials_verified\":true,\"tampered_old_states_rejected\":true,\"saved_checkpoint_files\":"<<files<<",\"full_checkpoint_replays\":"<<replays<<",\"returns\":[";
    for(unsigned i=0;i<returns.size();++i){if(i)report<<',';report<<"{\"spell\":"<<returns[i][0]<<",\"handoff_frame\":"<<returns[i][1]<<",\"field_ready_frame\":"<<returns[i][2]<<",\"expiry_frame\":"<<returns[i][3]<<'}';}report<<"],\"spells\":[";
    for(unsigned i=0;i<casts.size();++i){if(i)report<<',';reportCast(report,casts[i]);}report<<"],\"items\":[";for(unsigned i=0;i<items.size();++i){if(i)report<<',';itemReport(report,items[i]);}report<<"]}\n";
    std::cout<<"SUPPORT files="<<files<<" full_replays="<<replays<<" completed_returns="<<returns.size()<<'\n';return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
