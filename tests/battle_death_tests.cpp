#include "battle_state_replay.h"
#include "battle_death.h"
#include "battle_action_exec.h"
#include "battle_timing.h"
#include "battle_enemy.h"
#include <iostream>
using namespace seraph;
using namespace battle_test;
namespace {
void bind(RoutineState& s){for(const auto& [id,m]:s.actorMembers){s.game.members.emplace(id,m);s.battle.actor(unsigned(id)).put64(8,std::uint64_t(id)+1);}}
void replay(const Node& c){
    const auto& shape=c.at("state");auto s=decode(shape),e=decode(shape);bind(s);bind(e);auto& b=s.battle;
    const auto& args=c.at("args");const auto& want=c.at("expect");const auto kind=c.at("case").string();const auto slot=unsigned(args.at("t").number());
    std::vector<std::string> hooks;auto hook=[&](const char* n){hooks.push_back(n);};BattleDeathServices services;
    services.clearWaitEffect=[&](unsigned){hook("ClsWaitEffect");};
    services.clearGuard=[&](unsigned k){if(kind=="clsdead")hook("ClsChrGuard");else clearBattleGuard(b,k,services);};
    services.setMagicStatus=[&](unsigned k,unsigned type,int){if(type)throw Unsupported("Death automatic non-Float status retained");setBattleMagicFloatStatus(b.actor(k));};
    services.setPlayerModel=[&](unsigned){hook("SetBtlPlayerModel");};
    services.objectVisible=[&](unsigned k){return s.objectVisible.at(int(k))!=0;};
    services.setObjectVisible=[&](unsigned k,bool value){s.objectVisible.at(int(k))=value;};
    services.setAnimation=[&](unsigned,int){hook("MtxAnmCtrl::SetAnimeID");};
    services.hasDeathScript=[&](int id){hook("BufferControl::Get");const auto it=s.bscHooks.find(id);return it!=s.bscHooks.end()&&it->second[3]>=0;};
    services.startAction=[&](unsigned k,int action,bool keep){BattleActionServices a;a.hideStatus=[&](unsigned){hook("SetChrStatusNoDisp");};setBattleStartAction(b,s.game,k,action,a,keep);};
    services.initATBWait=[&](unsigned k){BattleATBServices a;a.clearWaitEffect=services.clearWaitEffect;a.startAction=services.startAction;BattleATBWaitWork work;initBattleATBWait(work,b,k,a);};
    if(kind=="guard")clearBattleGuard(b,slot,services);
    else if(kind=="clsdead")clearBattleDeadStatus(b,slot,services);
    else if(kind=="clrcmd")clearBattleCommand(b,slot);
    else if(kind=="dropitem")addBattleDropItem(b,int(args.at("item").number()));
    else if(kind=="dropdata")addBattleEnemyDropData(b,s.game,unsigned(s.partyCount),slot);
    else deadBattleCharacter(b,s.game,unsigned(s.partyCount),slot,args.at("check").type=='t',services);
    require(s.game.random.used()==std::size_t(want.at("rand_used").number()),"Original death RNG draw count");
    std::vector<std::string> expectedHooks;for(const auto& n:want.at("hooks").array)expectedHooks.push_back(n.string());
    if(hooks!=expectedHooks){std::string why="Original death callees: got";for(const auto& h:hooks)why+=' '+h;why+="; expected";for(const auto& h:expectedHooks)why+=' '+h;throw std::runtime_error(why);}
    for(const auto& [id,changes]:want.at("actors").object){unruns(e.battle.actor(unsigned(std::stoul(id))),changes.at("b"));if(changes.at("member").type!='n')unruns(e.actorMembers.at(std::stoi(id)).view(),changes.at("member"));}
    e.battle.view().put32(0x7df0,want.at("bc").at(0).number());e.battle.view().put32(0x7db8,want.at("bc").at(1).number());e.battle.view().put32(0x6ce8,want.at("bc").at(2).number());
    for(const auto& [k,v]:want.at("bcx").object)e.setScalar(k,std::uint32_t(v.number()));
    for(const auto& [id,who]:want.at("hit_by").object)e.battle.actor(unsigned(std::stoul(id))).put64(0x4f0,battleActorHandle(battle_test::slot(who)));
    // Legacy loot is a separate zero-valued fixture field; native death totals
    // live in bcx.exp_total/gil_total/ap_total and must retain those owners.
    require(!want.at("loot").at(0).number()&&!want.at("loot").at(1).number(),"Unexpected legacy loot projection");
    for(const auto& [k,v]:want.at("extra").object){
        if(k=="pending")words(e.battle.view(),0x8138,v);
        else if(k=="party_bonus")words(e.battle.view(),0x7e18,v);
        else if(k=="drops"){e.battle.view().put32(0x7e2c,v.at(0).number());words(e.battle.view(),0x7e30,v.at(1));words(e.battle.view(),0x7e58,v.at(2));}
        else if(k=="obj")for(const auto& [id,value]:v.object)e.objectVisible.at(std::stoi(id))=int(value.number());
        else throw std::runtime_error("Unhandled original extra death output "+k);
    }
    if(want.at("queues").type!='n'){pointerList(e,want.at("queues").at("cmd"),0x8060);pointerList(e,want.at("queues").at("menu"),0x7ff0);}
    const auto actual=encode(s,shape),expected=encode(e,shape);
    for(const auto& [k,v]:expected.object)if(!same(actual.at(k),v)){
        if(v.type=='o')for(const auto& [name,value]:v.object)if(value.type=='i'&&actual.at(k).at(name).type=='i'&&!same(actual.at(k).at(name),value))throw std::runtime_error("Original "+k+'.'+name+" got "+std::to_string(actual.at(k).at(name).number())+" expected "+std::to_string(value.number()));
        throw std::runtime_error("Original death state differs in "+k);}
}
}
int main(int argc,char** argv){try{require(argc==2,"Expected unchanged original battle vectors");const auto doc=oracle::load(argv[1]).at("document");unsigned count=0,retained=0,index=0;
    for(const auto& c:doc.at("cases").array){const auto kind=c.at("case").string();if(kind=="guard"||kind=="clsdead"||kind=="clrcmd"||kind=="dropitem"||kind=="dropdata"||kind=="dead"){
        try{replay(c);++count;}catch(const Unsupported& ex){if(kind=="dead"&&std::string(ex.what())=="Death automatic non-Float status retained"){++retained;std::cout<<"RETAINED dead["<<index<<"] non-Float automatic status\n";}else throw;}
        catch(const std::exception& ex){throw std::runtime_error(kind+"["+std::to_string(index)+"] "+ex.what());}}++index;}
    require(count==58&&retained==2,"Scoped original death vectors and retained status boundaries");std::cout<<count<<" unchanged original ARM death/guard/command/drop projections pass;2 non-Float status cases explicitly retained; original expected outputs preserved\n";return 0;
}catch(const std::exception& ex){std::cerr<<ex.what()<<'\n';return 1;}}
