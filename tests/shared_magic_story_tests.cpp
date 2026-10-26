#include "battle_shared_magic_live_helpers.h"
namespace {
void verifyCast(Session& session,const Cast& r,bool quake){auto& s=*session.s;
    check(r.targetEffectPlays==1,"Single actual primary/shared effect request");
    if(quake){check(r.blackAlpha==128&&r.actorShake&&r.backgroundShake&&r.markedTarget&&r.placedShake,"Quake black prelude and real marked target shake");check(r.shakeRngEnd>r.shakeRngStart,"Quake uses actual shared shake RNG");}
    else check(!r.actorShake&&!r.backgroundShake&&!r.blackAlpha,"Comet retains its original no-shake/no-black-screen record");
    check(!s.battle.view().u32(0x100)&&!s.battle.view().u32(0xe4),"Spell return clears actor/background shake work");
    for(unsigned k=0;k<13;++k)check(!s.battle.actor(k).u8(0x83d),"Spell return clears per-target shake markers");
    for(const auto& [id,binding]:s.battleEffects.bindings)check(binding.bank!=4,"Shared and nested effect owners retire");
}
unsigned fieldReturn(Session& session){auto& s=*session.s;bool reward=false;unsigned returned=0;
    for(unsigned i=0;i<2500;++i){unsigned key=i%2==0?confirm:0;session.tick(key);reward|=s.battleGame.current==4&&s.battle.view().u8(0x38);
        if(s.battleGame.current!=4){returned=s.frame;break;}}
    check(returned&&reward&&s.battleEnd.completed,"Quake victory/results and native field return");session.save("shared-magic-quake-field-129");return returned;
}
}
int main(int argc,char** argv){try{std::cout<<std::unitbuf;check(argc==4||argc==5,"Expected assets/reports/output and optional smoke flag");const bool smoke=argc==5&&std::string(argv[4])=="--smoke";const std::filesystem::path root=argv[1],reports=argv[2],out=argv[3];std::filesystem::create_directories(out);
    const auto stopped=readStoryCheckpoint(reports/"shared-magic-original-stop-129.ffs"),before=readStoryCheckpoint(reports/"shared-magic-original-before-129.ffs");check(stopped.runtime=="0.1.128"&&stopped.state==8722080766473239129ULL&&before.state==18137065937358838758ULL,"Independent old128 Quake capture");
    Session old(stopped,root,out);check(old.source.boundary.empty()&&storyStateFingerprint(*old.s)==before.state,"Old Quake failure verified before captured successful prefix rebuild");
    auto bad=stopped;bad.state^=1;bool rejected=false;try{Session invalid(bad,root,out);}catch(const std::exception&){rejected=true;}check(rejected,"Tampered old Quake rejected");
    std::vector<int> admitted;for(const auto& [id,m]:old.s->battlePersistent.magic)if(battleSharedHPMagicFamily(m.view()))admitted.push_back(id);
    check(admitted==std::vector<int>({43,45,252,317,320,324,325,329,399,405,420,430,439,440,443,456,487,490}),"Exact newly admitted retail shared HP records");
    std::vector<Cast> casts;casts.push_back(cast(old,43,-4,"shared-magic-quake-129",true,true,41));verifyCast(old,casts.back(),true);
    const unsigned field=fieldReturn(old);if(!smoke)old.verify();unsigned replays=smoke?0:unsigned(old.saved.size());
    const auto prefix=readStoryCheckpoint(reports/"hp-magic-survey-before-actions-124.ffs");
    for(int target:{5,1}){Session single(prefix,root,out);casts.push_back(cast(single,45,target,"shared-magic-comet-"+std::to_string(target)+"-129",false,true,225));verifyCast(single,casts.back(),false);
        check(casts.back().effects.count(268),"Comet executes original nested EFD268");check(casts.back().hpAfter[target]<casts.back().hpBefore[target],"Actual Comet HP loss");if(!smoke)single.verify();replays+=smoke?0:unsigned(single.saved.size());}
    std::ofstream report(out/(smoke?"shared-magic-smoke-129.json":"shared-magic-live-129.json"));report<<std::boolalpha<<"{\"runtime\":\""<<checkpointRuntime<<"\",\"smoke_only\":"<<smoke<<",\"original_partial_verified\":true,\"tampered_old_state_rejected\":true,\"full_checkpoint_replays\":"<<replays<<",\"quake_field_return_frame\":"<<field<<",\"casts\":[";
    for(unsigned i=0;i<casts.size();++i){if(i)report<<',';const auto& c=casts[i];report<<"{\"cast\":";reportCast(report,c);report<<",\"black_alpha\":"<<c.blackAlpha<<",\"actor_shake\":"<<c.actorShake<<",\"background_shake\":"<<c.backgroundShake<<",\"marked_target\":"<<c.markedTarget<<",\"placed_shake\":"<<c.placedShake<<",\"shake_rng_start\":"<<c.shakeRngStart<<",\"shake_rng_end\":"<<c.shakeRngEnd<<'}';}report<<"]}\n";
    std::cout<<"SHARED live casts="<<casts.size()<<" field="<<field<<" full_replays="<<replays<<" smoke="<<smoke<<'\n';return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
