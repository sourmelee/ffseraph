#include "battle_petrify_live_helpers.h"
namespace {
void enemyForm(const Session& session,unsigned bits,int image){const auto& s=*session.s;const auto a=s.battle.actor(5);const int bank=a.i32(0x830);
    check((a.u32(0xb4)&0x30U)==bits&&a.i32(0x20)==image,"Original expected enemy form bits and retail image");
    check(bank>=0&&bank<2&&s.battleModels[5].textures==std::vector<int>{19+bank}&&s.resources.palette.controllers.texture(19+bank).valid,"Live enemy model uses its selected alternate bank");
    check(!s.resources.palette.controllers.texture(20-bank).valid&&!(a.u32(0xbc)&0x4000U),"Old image disposed and transform request completed");
}
unsigned finishPaidCast(Session& session,int spell,const std::string& stem){auto& s=*session.s;const auto a=s.battle.actor(0);const int mp=a.i32(0x38);check(a.i32(0x46c)==spell&&a.u8(0x504),"Captured cast retains its real original action");
    session.save(stem+"-before");bool seen=false;std::set<int> banks;bool saved=false;const auto object=s.battle.actor(5).u64(0x648);
    for(unsigned i=0;i<900;++i){session.tick();const auto e=s.battle.actor(5);seen|=e.u8(0x504)&&e.i32(0x508)==21;
        if(seen){check(e.u64(0x648)==object,"Transformation retains original scene object");if(!s.battleModels[5].textures.empty())banks.insert(s.battleModels[5].textures[0]);if(!saved&&banks.size()==2){session.save(stem+"-blink");saved=true;}}
        check(a.i32(0x38)==mp,"Resumed post-payment cast never charges MP twice");
        if(!a.u8(0x504)&&a.i32(0x608)==-1){check(seen&&banks.count(19)&&banks.count(20),"Original action21 alternates both real controller images");session.save(stem+"-return");std::cout<<"RESUMED "<<spell<<" frame="<<s.frame<<" already-paid MP="<<mp<<'\n';return s.frame;}}
    throw std::runtime_error("Captured enemy form cast did not complete");
}
unsigned victory(Session& session){auto& s=*session.s;bool results=false;session.save("petrify-magic-victory-before-137");
    for(unsigned i=0;i<3500;++i){unsigned key=0;if(i%2==0){const auto owner=menuActor(s);const auto v=s.battle.view();
        if(v.u8(0x7c4c)&&v.i32(0x7c54)==9){check(bool(owner),"Self-target owner");key=targetKey(s,int(*owner));}
        else if(v.u8(0x7c4c)){int target=5;while(target<13&&(!s.battle.actor(target).u8(0)||(s.battle.actor(target).u32(0xb4)&0xc0U)))++target;check(target<13,"Actual enemy target");key=targetKey(s,target);}
        else if(owner)key=commandKey(s,1);else key=confirm;}
        session.tick(key);results|=s.battleGame.current==4&&s.battle.view().u8(0x38);
        if(s.battleGame.current!=4){check(results&&s.battleEnd.completed,"Real enemy-form route completes results");session.save("petrify-magic-field-handoff-137");return s.frame;}}
    throw std::runtime_error("Enemy-form victory timed out");
}
}
int main(int argc,char** argv){try{
    std::cout<<std::unitbuf;check(argc==4||argc==5,"Expected assets/reports/output and optional --smoke");const bool smoke=argc==5;const std::filesystem::path root=argv[1],reports=argv[2],out=argv[3];std::filesystem::create_directories(out);std::vector<Cast> casts;std::vector<ItemCast> items;unsigned files=0,replays=0,handoff=0,field=0;
    for(int id:{6,30}){const auto dir=out/std::to_string(id);std::filesystem::create_directories(dir);const auto stopped=readStoryCheckpoint(reports/("petrify-magic-original-"+std::to_string(id)+"-stop-137.ffs")),before=readStoryCheckpoint(reports/("petrify-magic-original-"+std::to_string(id)+"-before-137.ffs"));
        check(stopped.runtime=="0.1.136"&&stopped.state==(id==6?1167838764278531179ULL:15916809005743996724ULL),"Independent original136 enemy-form failure");Session session(stopped,root,dir);auto& s=*session.s;
        check(session.source.boundary.empty()&&storyStateFingerprint(s)==before.state,"Complete old failed image verifies before prefix rebuild");auto bad=stopped;bad.state^=1;bool rejected=false;try{Session invalid(bad,root,dir);}catch(const std::exception&){rejected=true;}check(rejected,"Altered enemy-form capture rejects");
        const auto monster=s.battlePersistent.monsters.at(s.battle.actor(5).i32(0x10)).view();const int original=monster.i16(0x46);const auto object=s.battle.actor(5).u64(0x648);
        finishPaidCast(session,id,"petrify-magic-resumed-"+std::to_string(id)+"-137");enemyForm(session,id==6?0x10U:0x20U,id==6?83:82);
        const int item=id==6?429:428;items.push_back(useItem(session,item,5,"petrify-magic-cure-"+std::to_string(id)+"-137"));enemyForm(session,0,original);check(s.battle.actor(5).u64(0x648)==object,"Cure retains original enemy object");
        for(unsigned attempt=0;attempt<6;++attempt){casts.push_back(cast(session,id,5,"petrify-magic-reapply-"+std::to_string(id)+"-"+std::to_string(attempt)+"-137"));if(s.battle.actor(5).u32(0xb4)&0x30U)break;}
        enemyForm(session,id==6?0x10U:0x20U,id==6?83:82);
        casts.push_back(cast(session,20,5,"petrify-magic-esuna-"+std::to_string(id)+"-137"));enemyForm(session,0,original);
        if(id==30){handoff=victory(session);unsigned neutral=0;while(s.fieldSceneReleased||!s.canOpenFieldMenu()){check(neutral++<120,"Field restoration timed out");session.tick();}field=s.frame;session.save("petrify-magic-field-ready-137");}
        files+=unsigned(session.saved.size());if(!smoke)replays+=session.verify();
    }
    std::ofstream report(out/(smoke?"petrify-magic-smoke-137.json":"petrify-magic-live-137.json"));report<<std::boolalpha<<"{\"runtime\":\""<<checkpointRuntime<<"\",\"smoke_only\":"<<smoke<<",\"original_partials_verified\":true,\"tampered_old_states_rejected\":true,\"post_payment_resume_not_recharged\":true,\"saved_checkpoint_files\":"<<files<<",\"full_checkpoint_replays\":"<<replays<<",\"handoff_frame\":"<<handoff<<",\"field_ready_frame\":"<<field<<",\"items\":[";for(unsigned i=0;i<items.size();++i){if(i)report<<',';itemReport(report,items[i]);}report<<"],\"spells\":[";for(unsigned i=0;i<casts.size();++i){if(i)report<<',';reportCast(report,casts[i]);}report<<"]}\n";
    std::cout<<"ENEMY FORMS files="<<files<<" unique_replays="<<replays<<" field="<<field<<'\n';return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
