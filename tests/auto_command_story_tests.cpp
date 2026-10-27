#include "battle_auto_command_live_helpers.h"
namespace {
unsigned defend(const FieldStoryRuntime& s,unsigned i){if(i%2)return 0;const auto owner=menuActor(s);if(!owner)return 0;return s.battle.view().u8(0x7c4c)?targetKey(s,int(*owner)):commandKey(s,3);}
bool attack(const FieldStoryRuntime& s,unsigned k){const auto a=s.battle.actor(k);for(int d=0;d<=a.i32(0x608);++d)if(a.i32(0x508+unsigned(d)*32)==1)return true;return false;}
void finishSelfSelection(Session& session){for(unsigned i=0;i<60&&session.s->battle.view().u8(0x7c4c)&&session.s->battle.view().i32(0x7c54)==9;++i){const auto k=menuActor(*session.s);check(bool(k),"Existing self-selection owner");session.tick(i%2?0:targetKey(*session.s,int(*k)));}}
unsigned victory(Session& session){auto& s=*session.s;bool results=false;session.save("auto-command-victory-before-136");
    for(unsigned i=0;i<4000;++i){unsigned key=0;if(i%2==0){const auto owner=menuActor(s);const auto v=s.battle.view();
        if(v.u8(0x7c4c)&&v.i32(0x7c54)==9){check(bool(owner),"Native self-target owner");key=targetKey(s,int(*owner));}
        else if(v.u8(0x7c4c)){int target=5;while(target<13&&(!s.battle.actor(target).u8(0)||(s.battle.actor(target).u32(0xb4)&0xc0U)))++target;check(target<13,"Actual enemy target");key=targetKey(s,target);}
        else if(owner)key=commandKey(s,1);else key=confirm;}
        session.tick(key);results|=s.battleGame.current==4&&s.battle.view().u8(0x38);
        if(s.battleGame.current!=4){check(results&&s.battleEnd.completed,"Automatic command route finishes actual results");session.save("auto-command-field-handoff-136");return s.frame;}}
    throw std::runtime_error("Automatic command victory timed out");
}
}
int main(int argc,char** argv){try{
    std::cout<<std::unitbuf;check(argc==4||argc==5,"Expected assets/reports/output and optional --smoke");const bool smoke=argc==5;check(!smoke||std::string(argv[4])=="--smoke","Unknown option");const std::filesystem::path root=argv[1],reports=argv[2],out=argv[3];std::filesystem::create_directories(out);
    std::vector<Cast> casts;std::vector<ItemCast> items;unsigned replays=0,files=0;
    for(int id:{11,16}){
        const auto stopped=readStoryCheckpoint(reports/("auto-command-original-"+std::to_string(id)+"-stop-136.ffs")),before=readStoryCheckpoint(reports/("auto-command-original-"+std::to_string(id)+"-before-136.ffs"));
        check(stopped.runtime=="0.1.135"&&stopped.state==(id==11?4300670414873551086ULL:14949614623441736220ULL),"Independent baseline135 automatic spell stop");
        const auto dir=out/std::to_string(id);std::filesystem::create_directories(dir);Session session(stopped,root,dir);auto& s=*session.s;
        check(session.source.boundary.empty()&&storyStateFingerprint(s)==before.state,"Original135 failed image verifies before prefix rebuild");
        auto bad=stopped;bad.state^=1;bool rejected=false;try{Session invalid(bad,root,dir);}catch(const std::exception&){rejected=true;}check(rejected,"Altered old automatic spell state rejects");
        std::vector<int> admitted;for(const auto& [mid,m]:s.battlePersistent.magic)if(battleAutoMagicFamily(m.view()))admitted.push_back(mid);check(admitted==std::vector<int>({11,16,393}),"Exact retail automatic spell family");
        casts.push_back(cast(session,id,1,"auto-command-party-"+std::to_string(id)+"-136",true));
        std::cout<<"AUTO APPLIED "<<id<<" status="<<s.battle.actor(1).u32(0xb4)<<" timers="<<s.battle.actor(1).i32(0x238)<<','<<s.battle.actor(1).i32(0x23c)<<'\n';
        bool automatic=false,friendly=false,enemy=false,rendered=false;
        for(unsigned i=0;i<900&&s.battleGame.current==4;++i){const auto a=s.battle.actor(1);automatic|=(a.u32(0xbc)&0x100000U)&&a.i32(0x474)==1;
            if(!rendered&&a.u8(0x834)&&a.u8(0x505)&&a.i32(0x838)==(id==11?3:10)){session.save("auto-command-icon-"+std::to_string(id)+"-136");rendered=true;}
            if(attack(s,1)&&a.i32(0x608)>=0&&a.i32(0x510+32*unsigned(a.i32(0x608)))>=2){for(unsigned j=0;j<s.battle.view().u32(0x7f08);++j){const auto slot=battleActorSlot(s.battle.view().u64(0x7f10+8*j));if(slot){friendly|=*slot<5;enemy|=*slot>=5;}}}
            session.tick(defend(s,i));if(automatic&&(friendly||enemy)&&!attack(s,1))break;}
        std::cout<<"AUTO TURN "<<id<<" charge="<<automatic<<" friendly="<<friendly<<" enemy="<<enemy<<" status="<<s.battle.actor(1).u32(0xb4)<<" frame="<<s.frame<<'\n';
        check(automatic&&(friendly||enemy)&&rendered,"Real automatic charge, attack target and original overhead icon");
        session.save("auto-command-party-"+std::to_string(id)+"-turn-136");
        finishSelfSelection(session);
        if(s.battleGame.current==4&&(s.battle.actor(1).u32(0xb4)&0x600U))items.push_back(useItem(session,434,1,"auto-command-remedy-"+std::to_string(id)+"-136"));
        files+=unsigned(session.saved.size());if(!smoke)replays+=session.verify();
    }
    {
        const auto stopped=readStoryCheckpoint(reports/"sleep-magic-friendly-target-stop-131.ffs");const auto dir=out/"friendly";std::filesystem::create_directories(dir);Session session(stopped,root,dir);
        check(stopped.state==16268125528701309538ULL&&session.source.boundary.empty()&&storyStateFingerprint(*session.s)==2304024472255260014ULL,"Archived131 friendly-target failure verifies before prefix rebuild");
        auto bad=stopped;bad.state^=1;bool rejected=false;try{Session invalid(bad,root,dir);}catch(const std::exception&){rejected=true;}check(rejected,"Altered friendly failure rejects");
        auto& s=*session.s;const int hp=s.battle.actor(1).i32(0x30);session.save("auto-command-friendly-resumed-before-136");
        for(unsigned i=0;i<400;++i){session.tick(defend(s,i));if(!attack(s,0)&&s.battle.actor(1).i32(0x30)<hp)break;}
        check(s.battle.actor(1).i32(0x30)<hp&&!(s.battle.actor(1).u32(0xb4)&0x800U),"Actual friendly physical hit damages and wakes sleeping Nacht");session.save("auto-command-friendly-resumed-after-136");files+=unsigned(session.saved.size());if(!smoke)replays+=session.verify();
    }
    const auto prefix=readStoryCheckpoint(reports/"hp-magic-survey-before-actions-124.ffs");
    for(int id:{11,16}){const auto dir=out/("enemy-"+std::to_string(id));std::filesystem::create_directories(dir);Session session(prefix,root,dir);auto& s=*session.s;
        casts.push_back(cast(session,id,5,"auto-command-enemy-"+std::to_string(id)+"-136"));bool request=false,played=false;int targetMode=-1;
        for(unsigned i=0;i<1600;++i){const auto a=s.battle.actor(5);if(a.u8(0x504)&&a.i32(0x508)==18){request=true;targetMode=a.i32(0x434);}played|=request&&attack(s,5);
            session.tick(defend(s,i));if(played&&!a.u8(0x504))break;check(s.battleGame.current==4,"Enemy automatic route remains in battle");}
        check(request&&played&&(targetMode==2||targetMode==6),"Real enemy automatic attack request and physical action");session.save("auto-command-enemy-"+std::to_string(id)+"-turn-136");std::cout<<"ENEMY AUTO "<<id<<" mode="<<targetMode<<" frame="<<s.frame<<'\n';files+=unsigned(session.saved.size());if(!smoke)replays+=session.verify();
    }
    const auto dir=out/"natural";std::filesystem::create_directories(dir);Session natural(prefix,root,dir);auto& s=*natural.s;
    casts.push_back(cast(natural,30,1,"auto-command-natural-toad-136"));check(s.battle.actor(1).u32(0xb4)&0x20U,"Actual Frog for low-damage automatic turns");
    casts.push_back(cast(natural,16,1,"auto-command-natural-berserk-136"));check(s.battle.actor(1).u32(0xb4)&0x200U,"Actual Berserk for natural expiry");
    int previous=s.battle.actor(1).i32(0x23c);unsigned decrements=0,turns=0;bool inAttack=false;
    for(unsigned i=0;i<12000&&(s.battle.actor(1).u32(0xb4)&0x200U);++i){const bool active=attack(s,1);if(active&&!inAttack)++turns;inAttack=active;natural.tick(defend(s,i));const int now=s.battle.actor(1).i32(0x23c);if(now<previous){++decrements;previous=now;natural.save("auto-command-expiry-"+std::to_string(decrements)+"-136");}check(s.battleGame.current==4,"Natural automatic expiry remains in actual battle");}
    check(!(s.battle.actor(1).u32(0xb4)&0x200U)&&decrements>0&&turns>0,"Berserk expires through actual automatic attacks and InitATBWait");
    finishSelfSelection(natural);items.push_back(useItem(natural,428,1,"auto-command-natural-kiss-136"));const auto handoff=victory(natural);unsigned neutral=0;while(s.fieldSceneReleased||!s.canOpenFieldMenu()){check(neutral++<120,"Field restoration timed out");natural.tick();}natural.save("auto-command-field-ready-136");
    files+=unsigned(natural.saved.size());if(!smoke)replays+=natural.verify();
    std::ofstream report(out/(smoke?"auto-command-smoke-136.json":"auto-command-live-136.json"));report<<std::boolalpha<<"{\"runtime\":\""<<checkpointRuntime<<"\",\"smoke_only\":"<<smoke<<",\"original_partials_verified\":true,\"tampered_old_states_rejected\":true,\"saved_checkpoint_files\":"<<files<<",\"full_checkpoint_replays\":"<<replays<<",\"natural_decrements\":"<<decrements<<",\"automatic_attack_turns\":"<<turns<<",\"handoff_frame\":"<<handoff<<",\"field_ready_frame\":"<<s.frame<<",\"items\":[";for(unsigned i=0;i<items.size();++i){if(i)report<<',';itemReport(report,items[i]);}report<<"],\"spells\":[";for(unsigned i=0;i<casts.size();++i){if(i)report<<',';reportCast(report,casts[i]);}report<<"]}\n";
    std::cout<<"AUTO COMMAND files="<<files<<" unique_replays="<<replays<<" expiry="<<decrements<<" turns="<<turns<<" field="<<s.frame<<'\n';return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
