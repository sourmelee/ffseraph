#include "battle_magic_live_helpers.h"
#include "battle_hud.h"
namespace {
struct RegenRoute {Cast cast;unsigned ticks=0,healEvents=0,numbers=0,expiredFrame=0;int hpAtReturn=0,hpAtExpiry=0,totalHealing=0;};
bool pulse(const Session& session){for(int texture:session.s->battleModels[0].textures)if(session.s->resources.palette.controllers.controller(texture).statusRotate)return true;return false;}
RegenRoute regen(Session& session,const BattleAnimation& animation,const std::string& stem,bool resumed=false){
    RegenRoute r;r.cast=cast(session,17,0,stem,resumed);auto& s=*session.s;auto a=s.battle.actor(0);
    check(r.cast.blackAlpha==128,"Regen uses its original black-background prelude");
    check((a.u32(0xb8)&0x80)&&a.i32(0x1cc)==32&&a.i32(0x1c8)==s.battle.view().i32(0x7de0),"Original Regen application and 32 healing ticks");
    check(pulse(session),"Regen persistent palette pulse at native return");
    const auto hud=battlePartyHud(s.battle,5,animation,false,[](int){return std::string{};},[](int){return std::string{};},1);
    check(std::any_of(hud.begin(),hud.end(),[](const auto& d){return d.kind==BattleHudKind::icon&&d.value==0x7a;}),"Original bottom-screen Regen icon");
    int remaining=a.i32(0x1cc),previousHP=a.i32(0x30);r.hpAtReturn=previousHP;auto history=s.battleEffects.history.size();bool queuedSaved=false,healedSaved=false;
    for(unsigned frame=0;frame<16000;++frame){unsigned key=0;if(frame%2==0&&menuActor(s))key=commandKey(s,3);session.tick(key);
        const int now=a.i32(0x1cc);if(now!=remaining){check(now==remaining-1,"Regen consumes exactly one native healing tick");remaining=now;++r.ticks;
            check(a.i32(0xc8)==std::max(1,a.i32(0x2c)/64)&&s.battle.view().u8(0x7db3),"Queued maxHP/64 healing and original Regen-number flag");
            if(!queuedSaved){session.save(stem+"-healing-queued");queuedSaved=true;}}
        const int hp=a.i32(0x30);if(hp>previousHP){++r.healEvents;r.totalHealing+=hp-previousHP;if(!healedSaved){session.save(stem+"-healed");healedSaved=true;}}previousHP=hp;
        while(history<s.battleEffects.history.size()){const auto effect=s.battleEffects.history[history++];if(effect[0]==0&&effect[1]==3)++r.numbers;}
        if(!(a.u32(0xb8)&0x80)&&!a.i32(0xc8)&&!a.i32(0xcc)&&!pulse(session)){r.expiredFrame=s.frame;break;}
        check(s.battleGame.current==4,"Native Regen route retains its real encounter");
    }
    check(r.expiredFrame&&r.ticks==32&&r.numbers==32&&r.healEvents>0&&r.totalHealing>0,"32 real queued/healed/number cycles and complete native expiry");
    r.hpAtExpiry=a.i32(0x30);session.save(stem+"-expired");
    std::cout<<"REGEN ticks="<<r.ticks<<" numbers="<<r.numbers<<" actual_healing="<<r.totalHealing<<" expiry="<<r.expiredFrame<<'\n';return r;
}
}
int main(int argc,char** argv){try{
    std::cout<<std::unitbuf;check(argc==4,"Expected assets, frozen reports and isolated output");const std::filesystem::path root=argv[1],reports=argv[2],out=argv[3];std::filesystem::create_directories(out);
    const auto stopped=readStoryCheckpoint(reports/"regen-magic-original-stop-127.ffs"),before=readStoryCheckpoint(reports/"regen-magic-original-before-127.ffs");
    check(stopped.runtime=="0.1.126"&&stopped.state==16852470729521234429ULL&&before.state==6863364962437724560ULL,"Independent baseline126 Regen captures");
    Session old(stopped,root,out);check(old.source.boundary.empty()&&storyStateFingerprint(*old.s)==before.state,"Complete old failure verified before independently captured prefix rebuild");
    auto wrong=stopped;wrong.state^=1;bool rejected=false;try{Session invalid(wrong,root,out);}catch(const std::exception&){rejected=true;}check(rejected,"Tampered old Regen capture rejected");
    const auto hud=prepareBattleHudAssets(root);std::vector<RegenRoute> routes;
    routes.push_back(regen(old,hud.animation,"regen-magic-resumed-127",true));old.verify();unsigned replays=unsigned(old.saved.size());
    const auto prefix=readStoryCheckpoint(reports/"hp-magic-survey-before-actions-124.ffs");Session injured(prefix,root,out);
    const auto fire=cast(injured,25,0,"regen-magic-injury-fire-127",false,false);check(fire.hpAfter[0]>0&&fire.hpAfter[0]<fire.hpBefore[0],"UI Fire creates an actual surviving injury");
    routes.push_back(regen(injured,hud.animation,"regen-magic-injured-127"));injured.verify();replays+=unsigned(injured.saved.size());
    std::ofstream report(out/"regen-magic-live-127.json");check(bool(report),"Live Regen report");report<<std::boolalpha<<"{\"runtime\":\""<<checkpointRuntime<<"\",\"seed\":"<<prefix.seed<<",\"layout\":"<<prefix.layout<<",\"original_partial_verified\":true,\"tampered_old_state_rejected\":true,\"full_checkpoint_replays\":"<<replays<<",\"routes\":[";
    for(unsigned i=0;i<routes.size();++i){if(i)report<<',';const auto& r=routes[i];report<<"{\"cast\":";reportCast(report,r.cast);report<<",\"ticks\":"<<r.ticks<<",\"healing_number_effects\":"<<r.numbers<<",\"actual_healing_events\":"<<r.healEvents<<",\"total_observed_healing\":"<<r.totalHealing<<",\"hp_at_return\":"<<r.hpAtReturn<<",\"hp_at_expiry\":"<<r.hpAtExpiry<<",\"expiry_frame\":"<<r.expiredFrame<<'}';}
    report<<"]}\n";check(bool(report),"Complete live evidence report");return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
