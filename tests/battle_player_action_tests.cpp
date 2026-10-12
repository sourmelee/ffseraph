#include "battle_fusion.h"
#include "battle_tables.h"
#include "battle_physical.h"
#include "battle_action_exec.h"
#include "battle_scheduler_start.h"
#include <iostream>
using namespace seraph;
namespace {
void check(bool b,const char* why){if(!b) throw std::runtime_error(why);}
template<class F> void unsupported(F f){try{f();}catch(const Unsupported&){return;}throw std::runtime_error("Expected retained missing owner");}
BattleState state() {
    BattleState b;for(unsigned i=0;i<13;++i) {b.actor(i).put32(4,i);b.view().put32(0x8138+4*i,UINT32_MAX);}
    b.view().put32(0x81c0,UINT32_MAX);b.view().put32(0x6dfc,2);b.actor(0).put8(0,1);b.actor(0).put64(8,1);
    b.actor(5).put8(0,1);b.actor(5).put32(0x14,1);return b;
}
BattlePersistentState game() {
    BattlePersistentState g;g.members.emplace(0,MemberStatusImage{});g.members.emplace(1,MemberStatusImage{});
    for(int i=0;i<8;++i) g.magic.emplace(i,BattleMagicImage{});
    g.commands.emplace(1,BattleCommandImage{});g.commands.at(1).view().put8(0x26,3);g.random.inject({});return g;
}
void fusion(const Bytes& boot) {
    const auto retail=decodeBattleFusions(boot);check(retail.loaded && retail.recipes.size()==50,"Retail Fusion ownership/count");
    check(retail.recipes[0].spell==0 && !retail.recipes[0].chance && retail.recipes[0].components[0].identity==1,"Retail dummy recipe must survive lossless decode");
    auto b=state();auto g=game();auto a=b.actor(0);auto m=g.members.at(0).view();m.put8(0x30,1);
    BattleFusionTable table;table.loaded=true;
    table.recipes={ {0,0,{{{1,1},{1,2}}}}, {1,255,{{{1,1},{1,2}}}},
        {2,255,{{{1,8},{1,9}}}}, {3,255,{{{1,1},{1,1}}}} };
    // Learned ownership is member+30, distinct from actor's bound member.
    g.members.at(1).view().put8(0x5c,2);a.put8(0x3b5,1);
    auto match=checkBattleInvokeFusion(g,a,table,{},1,1);
    check(match && match->recipeIndex==3 && match->recipe.spell==3 && g.random.used()==3,"Fusion must skip learned result but draw for zero chance and irrelevant components");
    m.put8(0xbc,2);auto draws=g.random.used();check(!checkBattleInvokeFusion(g,a,{}, {},1,1) && draws==g.random.used(),"Disabled Fusion must not require a table or draw");
    m.put8(0xbc,0);unsupported([&]{checkBattleInvokeFusion(g,a,{}, {},1,1);});
    table.recipes={{3,255,{{{1,1},{2,4}}}}};m.put8(0x2b4,16);g.magic.at(4).view().put8(0x20,32);a.put32(0xb4,8);
    check(!checkBattleInvokeFusion(g,a,table,{},1,1),"Silence must seal a castable partner");
    a.put32(0xb4,0);g.magic.at(3).view().put8(0x10,1);g.sharedMagic[0][0]=32;
    draws=g.random.used();check(!checkBattleInvokeFusion(g,a,table,{{3,5}},1,1) && draws==g.random.used(),"Linked learned result must skip RNG using original lazy knowledge");
    g.sharedMagic[0][0]=0;check(bool(checkBattleInvokeFusion(g,a,table,{},1,1)),"Castable unsealed spell partner must allow a match");
}
void weaponOwnership() {
    auto g=game();g.items.emplace(1,BattleItemImage{});auto m=g.members.at(1).view();m.put16(0x50,1);
    g.items.at(1).view().put16(0x26,1);
    check(!battleIsBothHand(g,0,1) && battleIsBothHand(g,1,1) && !battleIsBothHand(g,1,0) && !battleIsBothHand(g,2,99),"IsBothHand direct member index and hand guard");
    g.items.at(1).view().put16(0x26,2);check(!battleIsBothHand(g,1,1),"Conditional weapon requires passive bit1");
    m.put8(0x12c,2);check(battleIsBothHand(g,1,1),"Conditional weapon/passive combination");
    unsupported([&]{battleIsBothHand(g,0,99);});
}
struct Action {
    BattleState b=state();BattlePersistentState g=game();BattleActionServices s;std::vector<int> order;
    Action() {
        auto a=b.actor(0);a.put32(0x418,1);a.put32(0x420,1);a.put32(0x424,UINT32_MAX);a.put32(0x46c,UINT32_MAX);a.put8(0x62c,1);a.put8(0x62d,1);a.put8(0x62e,1);
        s.hideStatus=[](unsigned){};s.checkEnemyPosition=[&]{order.push_back(1);};
        s.checkFusion=[&](unsigned who,int kind,int id){check(who==0 && kind==1 && id==1,"Fusion action provenance");order.push_back(2);return -1;};
        s.moveForward=[&](unsigned){order.push_back(3);};s.moveHome=[&](unsigned){order.push_back(4);return true;};
        s.waitAnimation=[&](unsigned n){order.push_back(10+int(n));};s.initATBWait=[&](unsigned){order.push_back(5);};
        s.setAnimation=[](unsigned,int){};s.statusMessage=[&](int id){order.push_back(id);};
        setBattleStartAction(b,g,0,10,s);
    }
    void tick(){checkBattleActionWait(b);execBattleCharacterActions(b,g,5,s);}
};
void parentAndPasses() {
    Action x;auto a=x.b.actor(0);auto v=x.b.view();x.g.commands.at(1).view().put16(0x24,0xf041);
    x.tick();check(a.i32(0x510)==2 && x.order==std::vector<int>{1,2,3} && (v.u32(0x7df4)&4),"Step0 falls through forward movement and suspends at2");
    x.tick();check(a.i32(0x510)==3,"Message-free command advances exactly one step");
    x.tick();check(a.i32(0x510)==100 && a.i32(0x528)==3 && !a.i32(0x530) && a.i32(0x608)==1 && (a.u32(0xc0)&0x4049800U)==0x4049800U,"Child push must preserve parent100 and command flag mapping");
    x.tick();check(a.i32(0x608)==0 && a.u8(0x504) && (a.u32(0xb8)&0x100000U),"Defend child must return to live parent");
    x.tick();check(a.i32(0x510)==202 && a.i32(0x41c)==1 && v.u16(0x7db4)==0x101,"Final pass must fall through apply before epilogue");
    a.put32(0xb4,0x400);a.put32(0x238,1);a.put32(0x1fc,3);x.tick();
    check(a.i32(0x510)==203 && !a.i32(0x1fc) && !a.u32(0xb4) && !a.i32(0x238) && x.order.back()==4,"Focus/confusion clear before home movement wait");
    x.tick();check(!a.u8(0x504) && a.i32(0x608)==-1 && !v.u32(0x8134) && !a.i32(0x418) && a.i32(0x46c)==-1,"Original epilogue clears command and restarts ATB");
    Action p;auto pa=p.b.actor(0);pa.put32(0x510,100);pa.put32(0x420,2);pa.put32(0x474,1);pa.put32(0x4d0,7);p.tick();
    check(pa.i32(0x510)==300 && pa.i32(0x468)==7,"Next pass restores queued type before apply");
    p.tick();check(pa.i32(0x510)==301 && p.b.view().u16(0x7db4)==0x101,"Pass apply suspends at301");p.tick();check(!pa.i32(0x510),"Both live sides allow next pass");
    pa.put32(0x510,301);p.b.actor(5).put8(0xb4,0x80);p.tick();check(pa.i32(0x510)==200,"Absent living enemy stops further passes");
}
void backupOrder() {
    Action x;auto a=x.b.actor(0);auto v=x.b.view();a.put32(0x510,200);a.put32(0xc0,0x4000000);a.put64(0x448,6);a.put32(0x434,4);
    auto c=x.g.commands.at(1).view();c.put16(0x24,64);c.put8(0x26,1);c.put8(0x1c,8);
    for(unsigned i:{1U,2U}) {auto ally=x.b.actor(i);ally.put8(0,1);ally.put64(0x610,1);ally.put32(0xb8,0x800000);ally.put32(0x2b4,1);ally.put32(0x2b8,UINT32_MAX);}
    x.tick();check(a.i32(0x510)==201 && v.i32(0x8134)==3 && v.i32(0x813c)==2 && v.i32(0x8140)==1 && v.u32(0x8130)==x.b.actor(2).u32(0x50c),"Backup must scan reverse slots and restore first ally sequence");
    for(unsigned i:{1U,2U}) {auto ally=x.b.actor(i);check(ally.i32(0x434)==5 && ally.u64(0x448)==6 && ally.i32(0xa8)==50 && (ally.u32(0xbc)&0x8000000U),"Backup target/damage/provenance");resetBattleAction(x.b,i);}
    x.tick();check(a.i32(0x510)==202 && v.u16(0x7db4)==0x101,"Backup completion retains original apply phase");
}
}
int main(int argc,char** argv){try{if(argc!=2) throw std::runtime_error("Expected retail assets");fusion(Bytes::load(std::filesystem::path(argv[1])/"boot_data.dat"));weaponOwnership();parentAndPasses();backupOrder();std::cout<<"4 grouped Fusion/weapon/player-action/Backup contracts, 0 failures\n";return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
