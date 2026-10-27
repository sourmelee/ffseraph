#include "battle_sleep_magic_live_helpers.h"
#include "battle_incapacitation.h"
#include "battle_ailment_draw.h"
#include "battle_appearance.h"
namespace {
void status(const Session& session,unsigned mask,bool on,unsigned target=1){check(bool(session.s->battle.actor(target).u32(0xb4)&mask)==on,"Actual target incapacitation bit");}
void icon(const Session& session,int expected){const auto& s=*session.s;const auto a=s.battle.actor(1);const auto& m=s.battleModels[1];
    const auto reason="Original incapacitation overhead animation sequence="+std::to_string(a.i32(0x838))+" busy="+std::to_string(a.u8(0x504))+" display="+std::to_string(a.u8(0x505))+" active="+std::to_string(a.u8(0x834));
    check(a.i32(0x838)==expected&&bool(battleBasicAilmentDraw(s.battle,1,m.visible,{320,160},{0,m.statusOffsetY},0)),reason.c_str());}
unsigned defend(Session& s,unsigned i){return i%2==0&&menuActor(*s.s)?commandKey(*s.s,3):0;}
unsigned victory(Session& session){auto& s=*session.s;bool results=false;
    for(unsigned i=0;i<3500;++i){unsigned key=0;if(i%2==0){const auto owner=menuActor(s);const auto v=s.battle.view();
            if(v.u8(0x7c4c)){int target=5;while(target<13&&(!s.battle.actor(target).u8(0)||(s.battle.actor(target).u32(0xb4)&0xc0U)))++target;check(target<13,"Actual enemy target");key=targetKey(s,target);}
            else if(owner)key=commandKey(s,1);else key=confirm;}
        session.tick(key);results|=s.battleGame.current==4&&s.battle.view().u8(0x38);
        if(s.battleGame.current!=4){check(results&&s.battleEnd.completed,"Actual Sleep route victory/results/field return");session.save("sleep-magic-field-return-131");return s.frame;}}
    throw std::runtime_error("Sleep route failed to reach real victory");
}
struct Recovery{unsigned frame=0,blocked=0,checks=0;};
Recovery recover(Session& session,unsigned mask,bool save,unsigned target=1){auto& s=*session.s;auto a=s.battle.actor(target);const unsigned fatigue=mask==0x800?0x234:0x22c;int old=a.i32(fatigue);const int hp=a.i32(0x30);Recovery r;
    for(unsigned i=0;i<6000;++i){const bool active=a.u32(0xb4)&mask;if(active){check(menuActor(s)!=std::optional<unsigned>(target),"Incapacitated actor cannot own a command menu");++r.blocked;}
        session.tick(defend(session,i));if(a.i32(fatigue)!=old){++r.checks;old=a.i32(fatigue);}
        if(target>=5)check(a.i32(0x30)==hp,"Natural enemy Sleep recovery receives no physical wake damage");
        if(!(a.u32(0xb4)&mask)){r.frame=s.frame;check(!old&&!a.i32(mask==0x800?0x230:0x1c4),"Original recovery clears counter and accumulated chance");if(save)session.save("sleep-magic-natural-recovery-131");break;}}
    check(r.frame&&r.blocked&&r.checks,"Actual native recovery completes after blocked passes");return r;
}
unsigned wake(Session& session){auto& s=*session.s;auto target=s.battle.actor(1);const int hp=target.i32(0x30);bool queued=false;unsigned frame=0;
    session.save("sleep-magic-physical-wake-before-131");
    for(unsigned i=0;i<2500;++i){session.tick(defend(session,i));queued|=bool((target.u32(0xd8)|target.u32(0xdc))&0xc00U);
        if(target.i32(0x30)<hp&&!(target.u32(0xb4)&0x800U)){frame=s.frame;check(!(target.u32(0xb4)&0x80U)&&target.i32(0x30)>0,"Real enemy physical hit wakes a surviving party target");
            check(queued,"Original enemy physical hit queued its native wake mask");session.save("sleep-magic-physical-wake-hit-131");return frame;}
    }
    throw std::runtime_error("Physical waking route timed out");
}
Recovery paralysisAdapter(const StoryCheckpoint& prefix,const std::filesystem::path& root,const std::filesystem::path& out){
    Session session(prefix,root,out);auto& s=*session.s;auto a=s.battle.actor(1);
    // Explicit isolated pending requests; actual reflection/status/model services
    // consume them. No saved input route or player-selected Paralysis claim.
    const auto request=[&](unsigned add,unsigned clear){a.put32(0xe4,add);a.put32(0xdc,clear);a.put32(0xbc,a.u32(0xbc)|0x400U);s.battle.view().put8(0x7db4,1);session.tick();};
    request(0x1000,0);
    for(unsigned i=0;i<120&&(!a.u8(0x505)||!a.u8(0x834)||a.i32(0x838)!=4);++i)session.tick(defend(session,i));
    status(session,0x1000,true);icon(session,4);
    const auto r=recover(session,0x1000,false);
    request(0x1000,0);request(0,0x5e00);
    check(!(a.u32(0xb4)&0x1000U)&&!a.i32(0x1c4)&&!a.i32(0x22c),"Isolated Basuna mask clears actual Paralysis and recovery work");
    std::ofstream report(out/"sleep-magic-paralysis-adapter-131.json");report<<"{\"scope\":\"Explicit isolated pending Paralysis/Basuna-mask requests through actual reflection/status/model adapters, recovery and blocked-menu checks; not a player-selected spell or replayable checkpoint\",\"recovery_frame\":"<<r.frame<<",\"blocked_passes\":"<<r.blocked<<",\"recovery_changes\":"<<r.checks<<",\"cure_clears_native_work\":true}\n";return r;
}
}
int main(int argc,char** argv){try{std::cout<<std::unitbuf;check(argc==4||argc==5,"Expected assets/reports/output and optional smoke flag");const bool smoke=argc==5&&std::string(argv[4])=="--smoke",adapter=argc==5&&std::string(argv[4])=="--adapter-only";check(argc==4||smoke||adapter,"Unknown live test option");const std::filesystem::path root=argv[1],reports=argv[2],out=argv[3];std::filesystem::create_directories(out);
    const auto stopped=readStoryCheckpoint(reports/"sleep-magic-original-stop-131.ffs"),before=readStoryCheckpoint(reports/"sleep-magic-original-before-131.ffs"),prefix=readStoryCheckpoint(reports/"hp-magic-survey-before-actions-124.ffs");
    if(adapter){const auto r=paralysisAdapter(prefix,root,out);std::cout<<"PARALYSIS adapter recovery="<<r.frame<<" checks="<<r.checks<<'\n';return 0;}
    check(stopped.runtime=="0.1.130"&&stopped.state==11021759665017122019ULL&&before.state==15557277579691468276ULL,"Independent original130 Sleep capture");
    Session old(stopped,root,out);check(old.source.boundary.empty()&&storyStateFingerprint(*old.s)==before.state,"Old Sleep failure verifies before captured prefix rebuild");
    auto bad=stopped;bad.state^=1;bool rejected=false;try{Session invalid(bad,root,out);}catch(const std::exception&){rejected=true;}check(rejected,"Altered old Sleep rejected");
    {const auto c=readStoryCheckpoint(reports/"sleep-magic-friendly-target-stop-131.ffs");Session guard(c,root,out);check(guard.source.boundary.empty()&&storyStateFingerprint(*guard.s)==2304024472255260014ULL&&c.boundary=="BattleScene retained Native SetAtkTargetBuf mode 0 is not integrated: formation 1 from Map 1","Original friendly failure verifies before adopted target prefix rebuild");}
    std::vector<int> admitted;for(const auto& [id,m]:old.s->battlePersistent.magic)if(battleIncapacitationMagicFamily(m.view()))admitted.push_back(id);
    check(admitted==std::vector<int>({10,20,29,343,356,373}),"Exact Sleep/Paralysis/cure retail family");std::vector<Cast> casts;
    casts.push_back(cast(old,29,1,"sleep-magic-basuna-sleep-131",true));status(old,0x800,true);icon(old,2);
    for(unsigned i=0;i<40;++i){check(menuActor(*old.s)!=std::optional<unsigned>(1),"Sleeping party actor remains unavailable");old.tick(defend(old,i));}
    casts.push_back(cast(old,10,1,"sleep-magic-basuna-131"));status(old,0x800,false);check(!old.s->battle.actor(1).i32(0x230)&&!old.s->battle.actor(1).i32(0x234),"Actual Basuna clears Sleep timer work");
    const unsigned field=victory(old);if(!smoke)old.verify();unsigned replays=smoke?0:unsigned(old.saved.size());
    Session natural(prefix,root,out);for(unsigned attempt=0;attempt<6;++attempt){casts.push_back(cast(natural,29,5,"sleep-magic-natural-"+std::to_string(attempt)+"-131"));if(natural.s->battle.actor(5).u32(0xb4)&0x800U)break;}
    status(natural,0x800,true,5);const auto recovery=recover(natural,0x800,true,5);check(recovery.checks>1,"Natural Sleep recovery accumulates native chance across checks");if(!smoke)natural.verify();replays+=smoke?0:unsigned(natural.saved.size());
    Session physical(prefix,root,out);casts.push_back(cast(physical,29,1,"sleep-magic-wake-131"));status(physical,0x800,true);const unsigned wakeFrame=wake(physical);if(!smoke)physical.verify();replays+=smoke?0:unsigned(physical.saved.size());
    Session esuna(prefix,root,out);casts.push_back(cast(esuna,29,1,"sleep-magic-esuna-sleep-131"));casts.push_back(cast(esuna,20,1,"sleep-magic-esuna-131"));status(esuna,0x800,false);if(!smoke)esuna.verify();replays+=smoke?0:unsigned(esuna.saved.size());
    const auto paralysis=paralysisAdapter(prefix,root,out);
    std::ofstream report(out/(smoke?"sleep-magic-smoke-131.json":"sleep-magic-live-131.json"));report<<std::boolalpha<<"{\"runtime\":\""<<checkpointRuntime<<"\",\"smoke_only\":"<<smoke<<",\"original_partial_verified\":true,\"tampered_old_state_rejected\":true,\"full_checkpoint_replays\":"<<replays<<",\"field_return_frame\":"<<field<<",\"sleep_recovery_frame\":"<<recovery.frame<<",\"sleep_blocked_passes\":"<<recovery.blocked<<",\"sleep_recovery_changes\":"<<recovery.checks<<",\"physical_wake_frame\":"<<wakeFrame<<",\"isolated_paralysis_recovery_frame\":"<<paralysis.frame<<",\"casts\":[";
    for(unsigned i=0;i<casts.size();++i){if(i)report<<',';reportCast(report,casts[i]);}report<<"]}\n";
    std::cout<<"SLEEP live casts="<<casts.size()<<" field="<<field<<" recovery="<<recovery.frame<<" physical_wake="<<wakeFrame<<" full_replays="<<replays<<" smoke="<<smoke<<'\n';return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
