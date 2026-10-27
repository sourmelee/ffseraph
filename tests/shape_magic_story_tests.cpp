#include "battle_shape_magic_live_helpers.h"
namespace {
std::array<int,3> appearance(const FieldStoryRuntime& s){const auto a=s.battle.actor(1);return {a.i32(0x1c),a.i32(0x20),a.i32(0x24)};}
void form(Session& session,unsigned status,int image,int animation){const auto& s=*session.s;const auto a=s.battle.actor(1);
    check((a.u32(0xb4)&0x70U)==status,"Actual expected form/status bits");
    check(a.i32(0x20)==image&&a.i32(0x1c)==animation,"Original form image/animation selected");
    check(s.battleModels[1].data&&s.battleModels[1].textures==std::vector<int>{15}&&s.resources.battleCharacters()[1]&&s.resources.palette.controllers.texture(15).valid,"Real form model/image/texture ownership");
    check(!(a.u32(0xbc)&0x4000U),"Transformation request cleared by actual model owner");
}
unsigned victory(Session& session){auto& s=*session.s;bool results=false,nachtAttack=false;session.save("shape-magic-victory-before-135");
    for(unsigned i=0;i<4000;++i){unsigned key=0;if(i%2==0){const auto owner=menuActor(s);const auto v=s.battle.view();
        if(v.u8(0x7c4c)&&v.i32(0x7c54)==9){check(bool(owner),"Native self-target owner");key=targetKey(s,int(*owner));}
        else if(v.u8(0x7c4c)){int target=5;while(target<13&&(!s.battle.actor(target).u8(0)||(s.battle.actor(target).u32(0xb4)&0xc0U)))++target;check(target<13,"Actual enemy target");key=targetKey(s,target);}
        else if(owner)key=commandKey(s,*owner==0&&!nachtAttack?3:1);else key=confirm;}
        session.tick(key);const auto n=s.battle.actor(1);for(int d=0;d<=n.i32(0x608);++d)nachtAttack|=n.i32(0x508+32*unsigned(d))==1;
        results|=s.battleGame.current==4&&s.battle.view().u8(0x38);
        if(s.battleGame.current!=4){check(nachtAttack&&results&&s.battleEnd.completed,"Recovered Nacht attacks and finishes actual victory/results");session.save("shape-magic-field-handoff-135");return s.frame;}}
    throw std::runtime_error("Shape recovery victory route timed out");
}
}
int main(int argc,char** argv){try{
    std::cout<<std::unitbuf;check(argc==4||argc==5,"Expected assets/reports/output and optional --smoke");const bool smoke=argc==5;check(!smoke||std::string(argv[4])=="--smoke","Unknown option");const std::filesystem::path root=argv[1],reports=argv[2],out=argv[3];std::filesystem::create_directories(out);
    const auto stopped=readStoryCheckpoint(reports/"shape-magic-original-stop-135.ffs"),before=readStoryCheckpoint(reports/"shape-magic-original-before-135.ffs");
    check(stopped.runtime=="0.1.134"&&stopped.state==1870985775752204679ULL&&before.state==16093925202414551624ULL,"Independent original134 Mini capture");
    Session session(stopped,root,out);auto& s=*session.s;check(session.source.boundary.empty()&&storyStateFingerprint(s)==before.state,"Whole original failed image verifies before prefix rebuild");
    auto bad=stopped;bad.state^=1;bool rejected=false;try{Session invalid(bad,root,out);}catch(const std::exception&){rejected=true;}check(rejected,"Altered old Mini state rejects");
    const auto original=appearance(s);const auto object=s.battle.actor(1).u64(0x648);std::vector<Cast> spells;std::vector<ItemCast> items;
    auto castForm=[&](int id,unsigned mask,bool enabled,const std::string& stem,bool resumed=false,bool phases=false){
        for(unsigned attempt=0;attempt<5;++attempt){const int cost=battleMagicCost(s.battlePersistent,s.battle.actor(0),s.battlePersistent.magic.at(id).view());
            if(s.battle.actor(0).i32(0x38)<cost)items.push_back(useItem(session,424,0,stem+"-dry-ether"));
            spells.push_back(cast(session,id,1,stem+"-"+std::to_string(attempt),resumed&&attempt==0,phases));
            if(bool(s.battle.actor(1).u32(0xb4)&mask)==enabled)return;
        }throw std::runtime_error("Actual shape spell never reached its requested status");
    };
    castForm(6,0x10,true,"shape-magic-mini-135",true,true);form(session,0x10,4,0);
    items.push_back(useItem(session,429,1,"shape-magic-mallet-135"));form(session,0,original[1],original[0]);check(items.back().removed[1]&0x10U,"Mallet really clears Mini");
    castForm(30,0x20,true,"shape-magic-toad-135",false,true);form(session,0x20,2,3);
    items.push_back(useItem(session,428,1,"shape-magic-kiss-135"));form(session,0,original[1],original[0]);check(items.back().removed[1]&0x20U,"Maiden's Kiss really clears Frog");
    castForm(6,0x10,true,"shape-magic-mini-toggle-on-135");form(session,0x10,4,0);
    castForm(6,0x10,false,"shape-magic-mini-toggle-off-135");form(session,0,original[1],original[0]);
    castForm(35,0x40,true,"shape-magic-break-135",false,true);form(session,0x40,original[1],original[0]);
    check(s.resources.palette.controllers.controller(15).statusColor,"Actual Stone palette applied");
    items.push_back(useItem(session,427,1,"shape-magic-needle-135"));form(session,0,original[1],original[0]);check(items.back().removed[1]&0x40U,"Golden Needle really clears Stone");check(s.battle.actor(1).i32(0x40c)>0,"Petrified target's actual ATB threshold restored");
    castForm(6,0x10,true,"shape-magic-remedy-mini-135");castForm(30,0x20,true,"shape-magic-remedy-toad-135");form(session,0x30,2,3);
    items.push_back(useItem(session,434,1,"shape-magic-remedy-135"));form(session,0,original[1],original[0]);check((items.back().removed[1]&0x30U)==0x30U,"Remedy clears both actual form bits");
    castForm(35,0x40,true,"shape-magic-esuna-stone-135");spells.push_back(cast(session,20,1,"shape-magic-esuna-135",false,false));form(session,0,original[1],original[0]);
    items.push_back(useItem(session,427,1,"shape-magic-needle-empty-135"));check(!items.back().removed[1],"Healthy Golden Needle retains original consumption");
    check(appearance(s)==original&&s.battle.actor(1).u64(0x648)==object,"Recovery preserves the same original model object and complete appearance");
    const auto handoff=victory(session);unsigned neutral=0;while(s.fieldSceneReleased||!s.canOpenFieldMenu()){check(neutral<120,"Field restoration timed out");session.tick();++neutral;}
    session.save("shape-magic-field-ready-135");const auto replays=smoke?0:session.verify();
    std::ofstream report(out/(smoke?"shape-magic-smoke-135.json":"shape-magic-live-135.json"));report<<std::boolalpha<<"{\"runtime\":\""<<checkpointRuntime<<"\",\"smoke_only\":"<<smoke<<",\"original_partial_verified\":true,\"tampered_old_state_rejected\":true,\"saved_checkpoint_files\":"<<session.saved.size()<<",\"full_checkpoint_replays\":"<<replays<<",\"replay_deduplication\":\"Byte-identical entire files only; every file read/checksummed; distinct input journals always replayed\",\"handoff_frame\":"<<handoff<<",\"field_ready_frame\":"<<s.frame<<",\"neutral_field_inputs\":"<<neutral<<",\"field_generation\":"<<s.mapGeneration<<",\"nacht_attacked\":true,\"same_model_object\":true,\"items\":[";
    for(unsigned i=0;i<items.size();++i){if(i)report<<',';itemReport(report,items[i]);}report<<"],\"spells\":[";for(unsigned i=0;i<spells.size();++i){if(i)report<<',';reportCast(report,spells[i]);}report<<"]}\n";
    std::cout<<"SHAPES items="<<items.size()<<" spells="<<spells.size()<<" field="<<s.frame<<" files="<<session.saved.size()<<" unique_replays="<<replays<<'\n';return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
