#include "battle_ailment_magic_live_helpers.h"
#include "battle_ailment_draw.h"
namespace {
void expectStatus(const Session& session,unsigned slot,unsigned mask,bool on){
    check(bool(session.s->battle.actor(slot).u32(0xb4)&mask)==on,"Actual native basic ailment bit");
}
void icon(const Session& session,int expected){const auto& s=*session.s;const auto a=s.battle.actor(1);const auto& model=s.battleModels[1];
    check(a.i32(0x838)==expected&&bool(battleBasicAilmentDraw(s.battle,1,model.visible,{320,160},{0,model.statusOffsetY},0)),"Actual party status selects the original overhead animation");
}
void silenceMenu(Session& session,bool sealed){auto& s=*session.s;bool inspected=false;
    for(unsigned i=0;i<1500;++i){unsigned key=0;const auto v=s.battle.view();const auto owner=menuActor(s);
        if(i%2==0&&owner&&v.u8(0x6e0d)&&v.i32(0x6e30)<=0){
            if(*owner!=1)key=commandKey(s,3);
            else if(v.i32(0x6e18)==1){
                if(sealed&&!v.u8(0x6f84+6)){
                    check(s.battle.actor(1).u32(0xb4)&8U,"Silence owns the disabled native command");
                    check(v.u8(0x6f84+1)&&!v.u8(0x6f84+7),"Ready native menu keeps Attack enabled and Black Magic sealed");
                    session.save("ailment-magic-silenced-menu-130");return;
                }
                key=commandKey(s,6);
            }
            else if(v.i32(0x6e18)==2){const auto& rows=s.battleControls.rows.at(s.battle.actor(1).i32(0x478)+1);unsigned checked=0;
                for(unsigned k=0;k<rows.values.size();++k)if(rows.values[k]>0&&s.battlePersistent.magic.at(rows.values[k]).view().u8(0x20)&0x20U){
                    check(bool(v.u8(0x79cc+k))!=sealed,"Native Silence spell row enable");++checked;}
                check(checked>0,"Actual Nacht White Magic rows inspected");inspected=true;key=0x400000;
            }
        }
        session.tick(key);
        if(inspected&&s.battle.view().i32(0x6e18)==1){session.save(sealed?"ailment-magic-silenced-menu-130":"ailment-magic-cured-menu-130");return;}
    }
    throw std::runtime_error("Silence menu inspection timed out owner="+std::to_string(menuActor(s).value_or(99))+" mode="+std::to_string(s.battle.view().i32(0x6e18))+" white="+std::to_string(s.battle.view().u8(0x6f84+6)));
}
unsigned victory(Session& session){auto& s=*session.s;bool results=false;
    for(unsigned i=0;i<3500;++i){unsigned key=0;if(i%2==0){const auto owner=menuActor(s);const auto v=s.battle.view();
            if(v.u8(0x7c4c)){int target=5;while(target<13&&(!s.battle.actor(target).u8(0)||(s.battle.actor(target).u32(0xb4)&0xc0U)))++target;check(target<13,"Actual surviving enemy target");key=targetKey(s,target);}
            else if(owner)key=commandKey(s,1);else key=confirm;}
        session.tick(key);results|=s.battleGame.current==4&&s.battle.view().u8(0x38);
        if(s.battleGame.current!=4){check(results&&s.battleEnd.completed,"Actual ailment route victory/results/field return");session.save("ailment-magic-field-return-130");return s.frame;}}
    throw std::runtime_error("Ailment route failed to complete real victory");
}
}
int main(int argc,char** argv){try{std::cout<<std::unitbuf;check(argc==4||argc==5,"Expected assets/reports/output and optional smoke flag");const bool smoke=argc==5&&std::string(argv[4])=="--smoke";const std::filesystem::path root=argv[1],reports=argv[2],out=argv[3];std::filesystem::create_directories(out);
    const auto stopped=readStoryCheckpoint(reports/"ailment-magic-original-stop-130.ffs"),before=readStoryCheckpoint(reports/"ailment-magic-original-before-130.ffs");
    check(stopped.runtime=="0.1.129"&&stopped.state==17253081525968859693ULL&&before.state==10153024035450902404ULL,"Independent original129 Silence capture");
    Session old(stopped,root,out);check(old.source.boundary.empty()&&storyStateFingerprint(*old.s)==before.state,"Old Silence failure verifies before captured successful prefix rebuild");
    auto bad=stopped;bad.state^=1;bool rejected=false;try{Session invalid(bad,root,out);}catch(const std::exception&){rejected=true;}check(rejected,"Tampered old Silence rejected");
    std::vector<int> admitted;for(const auto& [id,m]:old.s->battlePersistent.magic)if(battleAilmentMagicFamily(m.view()))admitted.push_back(id);
    std::cout<<"ADMITTED";for(int id:admitted)std::cout<<' '<<id;std::cout<<'\n';
    // 96 and 350 (Curse, category 7) joined the family with c427026 (Curse via the shared status owner).
    check(admitted==std::vector<int>({3,5,20,28,96,350,374,429}),"Exact admitted retail basic ailment/cure records");
    std::vector<Cast> casts;casts.push_back(cast(old,5,1,"ailment-magic-silence-130",true));expectStatus(old,1,8,true);icon(old,1);silenceMenu(old,true);
    casts.push_back(cast(old,20,1,"ailment-magic-esuna-130"));expectStatus(old,1,8,false);silenceMenu(old,false);
    unsigned field=0;field=victory(old);if(!smoke)old.verify();unsigned replays=smoke?0:unsigned(old.saved.size());
    Session poison(readStoryCheckpoint(reports/"hp-magic-survey-before-actions-124.ffs"),root,out);
    casts.push_back(cast(poison,28,1,"ailment-magic-poison-130"));expectStatus(poison,1,3,true);icon(poison,8);const int hp=poison.s->battle.actor(1).i32(0x30);unsigned loss=0;
    for(unsigned i=0;i<1000;++i){unsigned key=0;if(i%2==0&&menuActor(*poison.s))key=commandKey(*poison.s,3);poison.tick(key);
        if(poison.s->battle.actor(1).i32(0x30)<hp){loss=poison.s->frame;break;}}
    check(loss>0,"Actual original poison interval produces HP loss");poison.save("ailment-magic-poison-loss-130");
    casts.push_back(cast(poison,3,1,"ailment-magic-poisona-130"));expectStatus(poison,1,3,false);
    const int curedHP=poison.s->battle.actor(1).i32(0x30);for(unsigned i=0;i<180;++i){unsigned key=0;if(i%2==0&&menuActor(*poison.s))key=commandKey(*poison.s,3);poison.tick(key);}
    check(poison.s->battle.actor(1).i32(0x30)==curedHP,"Cured poison no longer produces interval damage");poison.save("ailment-magic-poisona-settled-130");
    if(!smoke)poison.verify();replays+=smoke?0:unsigned(poison.saved.size());
    Session enemy(readStoryCheckpoint(reports/"hp-magic-survey-before-actions-124.ffs"),root,out);
    std::cout<<"ENEMY immunity="<<enemy.s->battle.actor(5).u32(0x94)<<'\n';
    for(unsigned attempt=0;attempt<6;++attempt){casts.push_back(cast(enemy,28,5,"ailment-magic-enemy-poison-"+std::to_string(attempt)+"-130"));if(enemy.s->battle.actor(5).u32(0xb4)&3U)break;}
    expectStatus(enemy,5,3,true);
    check(enemy.s->resources.palette.controllers.controller(enemy.s->battleModels[5].textures.at(0)).statusColor,"Actual static enemy poison fade owner");
    for(unsigned attempt=0;attempt<6;++attempt){casts.push_back(cast(enemy,5,5,"ailment-magic-enemy-silence-"+std::to_string(attempt)+"-130"));if(enemy.s->battle.actor(5).u32(0xb4)&8U)break;}
    expectStatus(enemy,5,8,true);
    casts.push_back(cast(enemy,20,5,"ailment-magic-enemy-esuna-130"));expectStatus(enemy,5,0xf,false);
    check(!enemy.s->resources.palette.controllers.controller(enemy.s->battleModels[5].textures.at(0)).statusColor,"Actual static enemy cure restores neutral palette");
    if(!smoke)enemy.verify();replays+=smoke?0:unsigned(enemy.saved.size());
    std::ofstream report(out/(smoke?"ailment-magic-smoke-130.json":"ailment-magic-live-130.json"));report<<std::boolalpha<<"{\"runtime\":\""<<checkpointRuntime<<"\",\"smoke_only\":"<<smoke<<",\"original_partial_verified\":true,\"tampered_old_state_rejected\":true,\"full_checkpoint_replays\":"<<replays<<",\"field_return_frame\":"<<field<<",\"poison_first_loss_frame\":"<<loss<<",\"silence_menu_disabled_and_restored\":true,\"casts\":[";
    for(unsigned i=0;i<casts.size();++i){if(i)report<<',';reportCast(report,casts[i]);}report<<"]}\n";
    std::cout<<"AILMENTS live casts="<<casts.size()<<" field="<<field<<" full_replays="<<replays<<" smoke="<<smoke<<'\n';return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
