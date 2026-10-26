#include "battle_magic_live_helpers.h"
#include "battle_control.h"
#include "battle_control_draw.h"
namespace {
bool statusPalette(const Session& session,unsigned slot,bool stopped){for(int texture:session.s->battleModels[slot].textures){const auto& p=session.s->resources.palette.controllers.controller(texture);if(stopped?p.statusColor:p.statusRotate)return true;}return false;}
struct Route{Cast cast;unsigned ticks=0,expiry=0,stoppedPasses=0;int hpReturn=0,hpExpiry=0;};
Route stop(Session& session,bool resumed){Route r;r.cast=cast(session,38,1,"control-magic-stop-128",resumed);auto& s=*session.s;auto a=s.battle.actor(1);
    check(a.u32(0xb8)&2U,"Stop applies its actual actor bit");check(statusPalette(session,1,true),"Stop applies original gray status color");int timer=a.i32(0x1b0),gauge=a.i32(0xa8);r.hpReturn=a.i32(0x30);session.save("control-magic-stop-active-128");
    for(unsigned i=0;i<4000;++i){unsigned key=0;if(i%2==0&&menuActor(s))key=commandKey(s,3);const bool active=a.u32(0xb8)&2U;session.tick(key);
        if(active&&(a.u32(0xb8)&2U)){check(a.i32(0xa8)==gauge,"Stopped actor ATB stays frozen");check(menuActor(s)!=std::optional<unsigned>(1),"Stopped actor cannot own a menu");++r.stoppedPasses;}
        if(a.i32(0x1b0)!=timer){check(a.i32(0x1b0)==timer-1,"Stop countdown decrements exactly once per status pass");timer=a.i32(0x1b0);++r.ticks;}
        if(!(a.u32(0xb8)&2U)&&!statusPalette(session,1,true)){r.expiry=s.frame;break;}}
    check(r.expiry&&r.ticks>0&&timer==0&&r.stoppedPasses>0,"Stop reaches native expiry and restores status color");r.hpExpiry=a.i32(0x30);session.save("control-magic-stop-expired-128");return r;}
Route sap(Session& session,int target,const std::string& stem){Route r;r.cast=cast(session,36,target,stem);auto& s=*session.s;auto a=s.battle.actor(1);const int expected=target==-2?8:16;
    check((a.u32(0xb8)&0x40U)&&a.i32(0x1d4)==expected,"Bio queues original Sap duration with multi-target scaling");check(statusPalette(session,1,false),"Sap native green palette pulse");r.hpReturn=a.i32(0x30);int count=a.i32(0x1d4);session.save(stem+"-active");
    for(unsigned i=0;i<5000;++i){unsigned key=0;if(i%2==0&&menuActor(s))key=commandKey(s,3);session.tick(key);const int now=a.i32(0x1d4);if(now!=count){check(now==count-1,"Sap consumes one native direct HP tick");count=now;++r.ticks;if(r.ticks==1)session.save(stem+"-first-loss");}
        if(!(a.u32(0xb8)&0x40U)&&!statusPalette(session,1,false)){r.expiry=s.frame;break;}check(!(a.u8(0xb4)&0xc0U),"Bio test target survives real spell and Sap damage");}
    r.hpExpiry=a.i32(0x30);check(r.expiry&&r.ticks==unsigned(expected)&&r.hpExpiry<r.hpReturn,"All native Sap losses complete before expiry");session.save(stem+"-expired");return r;}
void doomAdapter(const StoryCheckpoint& prefix,const std::filesystem::path& root,const std::filesystem::path& out){
    Session s(prefix,root,out);auto& r=*s.s;auto a=r.battle.actor(1);const auto before=storyStateFingerprint(r);
    // Explicit isolated setup: this is not a player command, input replay or save.
    setBattleControlStatus(r.battle,1,17,0);check(storyStateFingerprint(r)!=before,"Constructed Doom timer setup");unsigned digits=0;
    for(unsigned i=0;i<4000;++i){const auto image=renderBattleStory(r,prepareBattleRenderAssets(r),BattleRenderMode::startupInspection);for(const auto& d:image.commands)if(d.texture==2&&d.actor==1)++digits;
        if(a.u8(0xb4)&0x80U){check(a.i32(0x30)==0&&!(a.u32(0xb8)&1U)&&!a.u8(0x504),"Doom executes real party death and command cleanup");check(r.battleModels[1].data&&r.battleModels[1].clock.sequence==9,"Doom rebuilds actual party KO model");check(digits>0,"Actual borrowed number texture renders countdown");
            std::ofstream report(out/"control-magic-doom-adapter-128.json");report<<"{\"scope\":\"Explicit isolated Doom setup; actual runtime timer/death/model/render adapters, not live player selection or input replay\",\"slot\":1,\"native_duration\":0,\"ko_frame\":"<<r.frame<<",\"digit_draws\":"<<digits<<",\"hp\":0,\"ko_sequence\":9}\n";return;}
        unsigned key=0;if(i%2==0&&menuActor(r))key=commandKey(r,3);s.tick(key);}
    throw std::runtime_error("Constructed Doom failed to reach real KO adapter");}
}
int main(int argc,char** argv){try{std::cout<<std::unitbuf;check(argc==4,"Expected assets/reports/output");const std::filesystem::path root=argv[1],reports=argv[2],out=argv[3];std::filesystem::create_directories(out);
    const auto stopped=readStoryCheckpoint(reports/"control-magic-original-stop-128.ffs"),before=readStoryCheckpoint(reports/"control-magic-original-before-128.ffs");check(stopped.runtime=="0.1.127"&&stopped.state==17372660423928543550ULL&&before.state==13633095166594726117ULL,"Independent old Stop capture");
    Session old(stopped,root,out);check(old.source.boundary.empty()&&storyStateFingerprint(*old.s)==before.state,"Original failed Stop state verified before prefix rebuild");auto bad=stopped;bad.state^=1;bool rejected=false;try{Session invalid(bad,root,out);}catch(const std::exception&){rejected=true;}check(rejected,"Tampered original Stop rejected");
    std::vector<Route> routes;routes.push_back(stop(old,true));old.verify();unsigned replays=unsigned(old.saved.size());
    const auto prefix=readStoryCheckpoint(reports/"hp-magic-survey-before-actions-124.ffs");Session single(prefix,root,out);routes.push_back(sap(single,1,"control-magic-bio-single-128"));single.verify();replays+=unsigned(single.saved.size());
    Session all(prefix,root,out);routes.push_back(sap(all,-2,"control-magic-bio-party-128"));all.verify();replays+=unsigned(all.saved.size());
    doomAdapter(prefix,root,out);
    std::ofstream report(out/"control-magic-live-128.json");report<<std::boolalpha<<"{\"runtime\":\""<<checkpointRuntime<<"\",\"original_partial_verified\":true,\"tampered_old_state_rejected\":true,\"full_checkpoint_replays\":"<<replays<<",\"routes\":[";
    for(unsigned i=0;i<routes.size();++i){if(i)report<<',';const auto& r=routes[i];report<<"{\"cast\":";reportCast(report,r.cast);report<<",\"ticks\":"<<r.ticks<<",\"stopped_frames\":"<<r.stoppedPasses<<",\"hp_at_return\":"<<r.hpReturn<<",\"hp_at_expiry\":"<<r.hpExpiry<<",\"expiry_frame\":"<<r.expiry<<'}';std::cout<<"ROUTE "<<i<<" ticks="<<r.ticks<<" expiry="<<r.expiry<<'\n';}report<<"]}\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
