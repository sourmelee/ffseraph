#include "battle_damage.h"
#include "battle_damage_apply.h"
#include "battle_action_exec.h"
#include "battle_startup.h"
#include "battle_physical.h"
#include "battle_spells.h"
#include <iostream>
using namespace seraph;
void check(bool v,const char* text) {if(!v) throw std::runtime_error(text);}
BattleState initial() {
    BattleState b;auto a=b.actor(0);a.put8(0,1);a.put32(4,0);a.put32(0x2c,71);a.put32(0x30,71);a.put32(0x34,21);a.put32(0x38,21);
    a.put32(0xbc,0x19);a.put32(0xc8,std::uint32_t(-8));a.put32(0x1a4,0x101);b.view().put16(0x7db0,0x101);
    for(unsigned i=0;i<13;++i) b.view().put32(0x8138+4*i,UINT32_MAX);return b;
}
void commit() {
    auto b=initial();std::vector<std::string> calls;BattleDamageServices s;
    s.hideStatus=[&](unsigned n){check(n==0,"hit actor");calls.push_back("hide");};
    s.reaction=[&](unsigned){calls.push_back("hurt");return BattleDamageEffect{7,10};};
    s.number=[&](unsigned,bool hp){check(hp,"HP branch");calls.push_back("number");return BattleDamageEffect{8,30};};
    s.configure=[&](int n,std::optional<float> delay){check(n==8 && !delay,"HP number flags and no delay");calls.push_back("flags");};
    check(execBattleDamageAction(b,s),"party damage must hold");auto a=b.actor(0);auto v=b.view();
    check(calls==std::vector<std::string>{"hide","hurt","number","flags"},"original display order");
    check(a.i32(0x30)==71 && a.i32(0xc8)==0 && a.i32(0xcc)==-8 && a.u32(0xbc)==0x800400 && a.u8(0x629)==1,"commit must defer HP application");
    check(v.u32(0x7df4)==10 && v.i32(0x7df8)==15 && v.u8(0x7db6) && !v.u8(0x7db0) && v.u8(0x7db1),"original number half-duration and damage flags");
    check(!execBattleDamageAction(b,s) && calls.size()==4,"cleared phase repeated presentation");
}
void flagsAndSkippedDisplay() {
    auto b=initial();auto a=b.actor(0);a.put32(0xbc,0x20000803);a.put32(0xcc,INT32_MAX);a.put32(0xc8,1);
    a.put32(0xd8,1);a.put32(0xdc,2);a.put32(0xe0,4);a.put32(0xe4,8);a.put32(0xc0,0x80100002);a.put32(0xb8,0x10080001);a.put32(0x1fc,9);
    b.view().put32(0x7df0,3);b.view().put16(0x7db2,0x1234);
    check(!execBattleDamageAction(b,{}),"bit11 excluded hold/display");
    check(a.i32(0xcc)==INT32_MIN && a.u32(0xdc)==3 && a.u32(0xe4)==12 && a.u32(0xbc)==0x400,"commit wrap/status masks/counter suppression");
    check(a.u32(0xc0)==2 && a.u32(0xb8)==1 && !a.u32(0x1fc) && b.view().u32(0x7df0)==1 && !b.view().u16(0x7db2),"charge/runic/phase cleanup");
}
void missCommit() {
    for(bool force:{false,true}) {
        auto b=initial();auto a=b.actor(0);auto v=b.view();
        a.put32(0xbc,2);a.put32(0xc8,0);a.put8(0x504,1);v.put8(0x6e7d,force);
        std::vector<std::string> calls;BattleDamageServices s;
        s.miss=[&](unsigned slot) {
            check(slot==0 && a.u32(0xbc)==2 && a.i32(0x30)==71 && !a.i32(0xcc),"Miss presentation must precede scalar commit without HP damage");
            check(!v.u8(0x6e7d),"One-shot force wait must be consumed before miss display");
            calls.push_back("miss");return BattleDamageEffect{9,30};
        };
        s.configure=[&](int id,std::optional<float> delay) {
            check(id==9 && !delay && a.u32(0xbc)==2,"Miss controller flags precede scalar commit and have no start delay");
            calls.push_back("flags");
        };
        check(execBattleDamageAction(b,s),"A miss shown on an acting actor must report busy when damage-phase hold is set");
        check(calls==std::vector<std::string>{"miss","flags"},"Pure miss must not hide status, play a hurt reaction, or draw a damage number");
        check(a.i32(0x30)==71 && a.i32(0x38)==21 && !a.i32(0xc8) && !a.i32(0xcc) && !a.i32(0xd0) && !a.i32(0xd4),"Miss commit changed HP/MP or their pending/committed deltas");
        check(a.u32(0xbc)==0x800400 && a.u32(0x1a4)==0x101 && !a.u8(0x629) && !v.u8(0x7db6),"Miss commit must preserve hit provenance, set apply/counter eligibility, and omit hurt state");
        check(v.u32(0x7df4)==(force?10U:8U) && v.i32(0x7df8)==(force?15:0),"A pure miss only gets the half-duration timer when the actual force-wait input requests it");
        check(!v.u8(0x7db0) && !execBattleDamageAction(b,s) && calls.size()==2,"Completed miss phase replayed its effect");
    }
    // Indexed actors display before either actor's scalar result is committed.
    auto b=initial();auto a=b.actor(0);auto v=b.view();a.put32(0xbc,2);a.put32(0xc8,0);
    auto enemy=b.actor(5);enemy.put8(0,1);enemy.put32(0x14,1);enemy.put32(0xbc,2);enemy.put32(0x30,43);
    v.put8(0x7db1,0);std::vector<int> order;BattleDamageServices s;
    s.miss=[&](unsigned slot) {check(a.u32(0xbc)==2 && enemy.u32(0xbc)==2,"Display loop must finish before indexed commit");order.push_back(int(slot));return BattleDamageEffect{-1,30};};
    check(!execBattleDamageAction(b,s) && order==std::vector<int>{0,5},"Miss effects must follow actor index order without treating an absent controller as configured");
    check(a.u32(0xbc)==0x800400 && enemy.u32(0xbc)==0x800400 && enemy.i32(0x30)==43 && !v.u32(0x7df4),"Nonacting zero-delta misses must commit without a fabricated wait");
}
void apply() {
    auto b=initial();auto a=b.actor(0);a.put32(0xc8,0);a.put32(0xcc,std::uint32_t(-8));a.put32(0xbc,0x800400);
    b.view().put32(0x8130,3);b.view().put16(0x7db4,0x101);
    // Deliberately seed absent slots: outer cleanup has no presence guard.
    b.actor(2).put32(0xec+8,55);b.actor(2).put32(0xec+4,66);b.actor(2).put32(0xe4,123);
    BattlePersistentState g;BattleDamageApplyServices s;std::vector<int> calls;
    s.waitAnimation=[&](unsigned n){check(n==0,"apply wait actor");calls.push_back(1);};
    s.startAction=[&](unsigned n,int action,bool keep){check(n==0 && action==16 && keep,"apply return-action arguments");calls.push_back(2);setBattleStartAction(b,g,n,action,{},keep);};
    s.calcFieldParam=[&]{calls.push_back(3);};s.calcActivateParam=[&](bool wait){check(wait,"activate wait argument");calls.push_back(4);};
    check(reflectBattleDamage(b,g,s),"nonacting actor must request return action");
    check(a.i32(0x30)==63 && a.i32(0x38)==21 && a.u32(0x1a4)==0x301 && a.u32(0x1ac)==1 && !a.u32(0xcc),"actual HP and hit provenance application");
    check(calls==std::vector<int>{1,2,3,4} && a.u8(0x504) && a.i32(0x508)==16 && a.u32(0x50c)==4 && b.view().u32(0x8130)==3,"original calls and saved shared sequence quirk");
    check(!b.actor(2).u32(0xec+8) && b.actor(2).u32(0xec+4)==66 && !b.actor(2).u32(0xe4) && !b.view().u8(0x7db4),"all-slot diagonal timed-word cleanup");
}
void returnMovement() {
    auto b=initial();auto a=b.actor(0);a.put32(0x63c,400);a.put32(0x640,80);FieldEffects f({},{});const int object=f.objectPool.allocate();a.put64(0x648,object+1);BattlePlayerModel m;
    m.placement.current={420,80,0};m.placement.flip=8;
    check(moveBattleActorHome(b,0,m,f,false) && m.placement.home==std::array<float,3>{400,80,0} && m.placement.duration==1 && m.placement.moving && m.clock.sequence==13 && m.placement.flip==0,"Original home motion duration and direction");
    m.placement.moving=false;m.placement.current={400.75f,80,0};
    check(!moveBattleActorHome(b,0,m,f,false) && m.placement.current[0]==400.75f,"MovePos integer-difference equality quirk");
    m.placement.current={405,80,0};check(moveBattleActorHome(b,0,m,f,false) && m.placement.current==m.placement.home && m.clock.sequence==0,"Short move snaps and selects completion animation");
    a.put32(0xb8,0x400);m.placement.current={430,80,0};check(!moveBattleActorHome(b,0,m,f,false) && m.placement.current[0]==430,"MovePos lock must preserve current location");
}
void elementalBarrier(){
    for(int mode:{6,7,8}){
        BattleState b;
        BattlePersistentState game;
        auto v=b.view();
        auto caster=b.actor(0),target=b.actor(1);
        const int id=mode==6?234:250+mode;
        const bool group=mode==6;
        auto magic=game.magic[id].view();
        magic.put8(0x10,group?14:19);
        magic.put16(0x22,4);
        magic.put16(0x24,mode);
        magic.put16(0x28,1);
        magic.put16(0x2a,1);
        magic.put8(0x3d,1);
        magic.put16(0x42,group?0x200:0);
        magic.put8(0x44,group?2:1);
        magic.put16(0x46,100);
        magic.put16(0x56,0x400);
        caster.put32(0x46c,id);
        caster.put32(0x468,1);
        target.put8(0,1);
        target.put8(0x504,1);
        target.put32(0x2c,71);
        target.put32(0x30,71);
        target.put32(0xbc,1);
        if(group){
            target.put32(0xc0,0x100000);
            const auto before=b.words;
            bool retained=false;
            try{applyBattleSpellTargetDamage(b,game,0,1);}catch(const Unsupported&){retained=true;}
            check(retained&&b.words==before,"Existing Runic refund boundary must precede barrier mutation");
            target.put32(0xc0,0);
        }
        applyBattleSpellTargetDamage(b,game,0,1);
        check(target.i32(0x134)==id&&target.u32(0xbc)==0x201&&!target.i32(0x228),
            "Hit stages barrier ID and display bit before applying any charge");
        v.put8(0x7db0,1);
        check(!execBattleDamageAction(b,{})&&(target.u32(0xbc)&0x400U),"Barrier hit commits without a damage number");
        BattleDamageApplyServices services;
        services.waitAnimation=[](unsigned slot){check(slot==1,"Barrier apply wait actor");};
        services.calcFieldParam=[]{};
        services.calcActivateParam=[](bool wait){check(wait,"Barrier apply activation waits");};
        reflectBattleDamage(b,game,services);
        check(!target.i32(0x134)&&target.i32(0x220)==mode-4&&target.u32(0x224)==1&&target.i32(0x228)==1,
            "ReflectionDamage installs the original mode, element and single charge");
        check(calcBattleElementPoint(b,1,2,true)==16&&!(target.u32(0xbc)&0x1000U),
            "A different element does not mark the charge for consumption");
        target.put32(0xbc,target.u32(0xbc)|0x400U);
        reflectBattleDamage(b,game,services);
        check(target.i32(0x228)==1,"A nonmatching damage apply retains the barrier charge");
        const int expected=mode==6?8:mode==7?0:-16;
        check(calcBattleElementPoint(b,1,1,true)==expected&&(target.u32(0xbc)&0x1000U),
            "Original half, null and absorb calculations mark a matching hit");
        target.put32(0xbc,target.u32(0xbc)|0x400U);
        reflectBattleDamage(b,game,services);
        check(!target.i32(0x220)&&!target.i32(0x228)&&calcBattleElementPoint(b,1,1,true)==16,
            "The matching hit consumes the charge and the next hit is neutral");
    }
}
int main() {try {commit();flagsAndSkippedDisplay();missCommit();apply();returnMovement();elementalBarrier();std::cout<<"6 grouped damage commit/application/movement contracts, 0 failures\n";return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
