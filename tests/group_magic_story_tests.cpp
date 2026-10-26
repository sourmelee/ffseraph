#include "battle_magic_live_helpers.h"
int main(int argc,char** argv){try{
    std::cout<<std::unitbuf;check(argc==4,"Expected assets, frozen reports and isolated output");const std::filesystem::path root=argv[1],reports=argv[2],out=argv[3];std::filesystem::create_directories(out);
    const auto stopped=readStoryCheckpoint(reports/"group-magic-original-stop-125.ffs"),before=readStoryCheckpoint(reports/"group-magic-original-before-125.ffs");
    check(stopped.runtime=="0.1.124"&&stopped.state==13246149838186742855ULL&&before.state==5555372871931897626ULL,"Independent baseline124 Holy captures");
    Session holy(stopped,root,out);check(holy.source.boundary.empty()&&storyStateFingerprint(*holy.s)==before.state,"Complete old Holy failure verified before exact prefix rebuild");
    auto wrong=stopped;wrong.state^=1;bool rejected=false;try{Session invalid(wrong,root,out);}catch(const std::exception&){rejected=true;}check(rejected,"Altered old partial state rejected");
    std::vector<Cast> results;
    const auto verifyGroup=[](const Session& session,const Cast& r,unsigned expectedTargets){check(r.screen&&r.blackAlpha==128,"Native black fade reaches its half-opacity hold");
        check(r.targetEffectPlays==expectedTargets&&r.paletted.size()==expectedTargets,"Original per-target effects and palette owners");
        for(const auto& [id,binding]:session.s->battleEffects.bindings)check(binding.bank!=4,"Spell and nested effect controllers must retire at native return");};
    results.push_back(cast(holy,23,5,"group-magic-holy-125",true));verifyGroup(holy,results.back(),1);holy.verify();unsigned replays=unsigned(holy.saved.size());
    const auto prefix=readStoryCheckpoint(reports/"hp-magic-survey-before-actions-124.ffs");
    for(int spell:{40,41,42}){Session single(prefix,root,out);results.push_back(cast(single,spell,5,"group-magic-spell-"+std::to_string(spell)+"-125"));verifyGroup(single,results.back(),1);
        check(results.back().hpAfter[5]<results.back().hpBefore[5],"Actual enemy HP damage");single.verify();replays+=unsigned(single.saved.size());}
    Session all(prefix,root,out);results.push_back(cast(all,40,-4,"group-magic-firaga-all-125"));verifyGroup(all,results.back(),2);
    check(results.back().hpAfter[5]<results.back().hpBefore[5]&&results.back().hpAfter[6]<results.back().hpBefore[6],"All-target Firaga damages both actual Goblins");all.verify();replays+=unsigned(all.saved.size());
    std::ofstream report(out/"group-magic-live-125.json");check(bool(report),"Live group evidence report");report<<std::boolalpha<<"{\"runtime\":\""<<checkpointRuntime<<"\",\"seed\":"<<prefix.seed<<",\"layout\":"<<prefix.layout<<",\"original_partial_verified\":true,\"tampered_old_state_rejected\":true,\"full_checkpoint_replays\":"<<replays<<",\"casts\":[";
    for(unsigned i=0;i<results.size();++i){const auto& r=results[i];if(i)report<<',';report<<"{\"spell\":"<<r.spell<<",\"target\":"<<r.target<<",\"return_frame\":"<<r.frame<<",\"elapsed_frames\":"<<r.frames
        <<",\"mp_before\":"<<r.mpBefore<<",\"mp_after\":"<<r.mpAfter<<",\"native_cost\":"<<r.cost<<",\"mp_payments\":"<<r.charges<<",\"black_alpha_max\":"<<r.blackAlpha<<",\"per_target_effects\":"<<r.targetEffectPlays<<",\"paletted_targets\":"<<r.paletted.size()<<",\"actors\":[";
        for(unsigned slot=0;slot<13;++slot){if(slot)report<<',';report<<"{\"slot\":"<<slot<<",\"hp_before\":"<<r.hpBefore[slot]<<",\"hp_after\":"<<r.hpAfter[slot]<<",\"pending_hp\":"<<r.pending[slot]<<'}';}report<<"]}";}
    report<<"]}\n";check(bool(report),"Write complete group evidence");return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
