#include "battle_revival_magic_live_helpers.h"
namespace {
void recovered(const Session& session,const Cast& r,bool full){const auto& s=*session.s;const auto a=s.battle.actor(1);const auto& model=s.battleModels[1];
    check(r.statusBefore[1]&0x80U,"Actual source Nacht KO from real Comet");check(!r.hpBefore[1],"Original KO source has zero HP");
    check(!(a.u32(0xb4)&0x80U)&&a.i32(0x30)>0,"Native revival clears KO and restores positive HP");
    check(!full||r.hpAfter[1]==a.i32(0x2c),"Arise restores full HP");check(full||r.hpAfter[1]<=a.i32(0x2c)/8,"Raise restores original bounded random fraction");
    const auto appearance=battlePlayerAppearance(s.battlePersistent.members.at(a.i32(0x10)),s.memberTables,a.u32(0xb4));
    check(a.u32(0x20)==unsigned(appearance.image)&&a.u32(0x24)==unsigned(appearance.palette)&&a.u32(0x1c)==unsigned(appearance.animation)&&model.data&&model.visible,"Actual job model and bound animation restored");
    check(!a.u8(0x62a)&&model.baseColor==0xffffffffU,"Target palette restored after real effect");
}
unsigned victory(Session& session){auto& s=*session.s;bool results=false,nachtAttack=false;session.save("revival-magic-victory-before-132");
    for(unsigned i=0;i<4000;++i){unsigned key=0;if(i%2==0){const auto owner=menuActor(s);const auto v=s.battle.view();
        if(v.u8(0x7c4c)){int target=5;while(target<13&&(!s.battle.actor(target).u8(0)||(s.battle.actor(target).u32(0xb4)&0xc0U)))++target;check(target<13,"Actual enemy target");key=targetKey(s,target);}
        else if(owner)key=commandKey(s,*owner==0&&!nachtAttack?3:1);else key=confirm;}
        session.tick(key);const auto n=s.battle.actor(1);for(int d=0;d<=n.i32(0x608);++d)nachtAttack|=n.i32(0x508+32*unsigned(d))==1;
        results|=s.battleGame.current==4&&s.battle.view().u8(0x38);
        if(s.battleGame.current!=4){check(nachtAttack&&results&&s.battleEnd.completed,"Revived Nacht completes actual physical attack, victory/results and field return");session.save("revival-magic-field-return-132");return s.frame;}}
    throw std::runtime_error("Revival victory route timed out");
}
}
int main(int argc,char** argv){try{std::cout<<std::unitbuf;check(argc==4||argc==5,"Expected assets/reports/output and optional --smoke");const bool smoke=argc==5;check(!smoke||std::string(argv[4])=="--smoke","Unknown live flag");const std::filesystem::path root=argv[1],reports=argv[2],out=argv[3];std::filesystem::create_directories(out);
    const auto stopped=readStoryCheckpoint(reports/"revival-magic-original-stop-132.ffs"),before=readStoryCheckpoint(reports/"revival-magic-original-before-132.ffs"),prefix=readStoryCheckpoint(reports/"shared-magic-comet-1-129-return.ffs");
    check(stopped.runtime=="0.1.131"&&stopped.state==385802067792724778ULL&&before.state==2136887824972679237ULL,"Independent original131 Raise capture");
    Session old(stopped,root,out);check(old.source.boundary.empty()&&storyStateFingerprint(*old.s)==before.state,"Complete original partial state verifies before prefix rebuild");
    auto bad=stopped;bad.state^=1;bool rejected=false;try{Session invalid(bad,root,out);}catch(const std::exception&){rejected=true;}check(rejected,"Altered old failure rejected");
    std::vector<int> admitted;for(const auto& [id,img]:old.s->battlePersistent.magic)if(battleRevivalMagicFamily(img.view()))admitted.push_back(id);check(admitted==std::vector<int>({9,24}),"Exact retail Raise/Arise family");
    std::vector<Cast> casts;casts.push_back(cast(old,9,1,"revival-magic-raise-132",true));recovered(old,casts.back(),false);
    const unsigned field=victory(old);if(!smoke)old.verify();unsigned replays=smoke?0:unsigned(old.saved.size());
    Session arise(prefix,root,out);casts.push_back(cast(arise,24,1,"revival-magic-arise-132"));recovered(arise,casts.back(),true);if(!smoke)arise.verify();replays+=smoke?0:unsigned(arise.saved.size());
    Session living(prefix,root,out);casts.push_back(cast(living,9,1,"revival-magic-living-first-132"));recovered(living,casts.back(),false);casts.push_back(cast(living,9,1,"revival-magic-living-again-132"));
    check(!(casts.back().statusBefore[1]&0x80U)&&casts.back().hpAfter[1]<=casts.back().hpBefore[1]&&!casts.back().pending[1],"Raise on a living target does not manufacture HP recovery");if(!smoke)living.verify();replays+=smoke?0:unsigned(living.saved.size());
    std::ofstream report(out/(smoke?"revival-magic-smoke-132.json":"revival-magic-live-132.json"));report<<std::boolalpha<<"{\"runtime\":\""<<checkpointRuntime<<"\",\"smoke_only\":"<<smoke<<",\"original_partial_verified\":true,\"tampered_old_state_rejected\":true,\"full_checkpoint_replays\":"<<replays<<",\"field_return_frame\":"<<field<<",\"revived_nacht_attacks\":true,\"casts\":[";
    for(unsigned i=0;i<casts.size();++i){if(i)report<<',';reportCast(report,casts[i]);}report<<"]}\n";
    std::cout<<"REVIVAL casts="<<casts.size()<<" field="<<field<<" full_replays="<<replays<<" smoke="<<smoke<<'\n';return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
