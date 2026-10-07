#include "battle_scheduler_main.h"

namespace seraph {
namespace {
void note(const BattleSchedulerMainServices& services,const char* phase) {
    if(services.record) services.record(phase);
}
void finishPass(BattleSchedulerMainWork& work) {
    ++work.passes;work.stage=0;work.nextActor=0;
}
}
bool battleSchedulerAtbHeld(const BattleState& b,int activePartyCount,int configActive) {
    const auto v=b.view();
    const auto normal=[&] {
        if(!v.u8(0x6e0d) || configActive!=0) return false;
        return v.u8(0x7c4c)!=0 || v.i32(0x6e18)>1;
    };
    if(!(v.u32(0x7dec)&1U)) return normal();
    if((v.u32(0x7de8)&16U) || activePartyCount<=0) return true;
    if(activePartyCount>5)
        throw Unsupported("BattleScaduleMain party count exceeds original five-slot native owner");
    int live=0,off=0;
    for(int slot=0;slot<activePartyCount;++slot) {
        const auto a=b.actor(unsigned(slot));
        if(a.u8(0) && !(a.u32(0xb4)&0x1ec0U) && !(a.u32(0xb8)&2U)) {
            ++live;if(a.u32(0xb8)&0x20400U) ++off;
        }
    }
    return live==off?true:normal();
}
void stepBattleSchedulerMain(BattleSchedulerMainWork& work,BattleState& b,
    const BattlePersistentState& game,const BattleSchedulerMainServices& services) {
    auto v=b.view();
    if(work.stage==0) {
        work.held=battleSchedulerAtbHeld(b,services.activePartyCount,game.configActive);
        work.stage=v.u8(0x8b8c)?3U:1U;
        if(work.stage==3) work.nextActor=13;
        note(services,"BattleScaduleMain.hold");
    }
    while(work.stage==1 || work.stage==2) {
        if(work.stage==1) {
            while(work.nextActor<13 && v.u8(0x8b8d+work.nextActor)) ++work.nextActor;
            if(work.nextActor==13) {work.stage=3;break;}
            // The original marks even an absent actor before its presence
            // test, and before a start service which may retain a boundary.
            v.put8(0x8b8d+work.nextActor,1);work.stage=2;
            note(services,"BattleScaduleMain.initDone");
        }
        const auto slot=work.nextActor;
        if(b.actor(slot).u8(0)) {
            if(!services.startScript) throw Unsupported("BattleScaduleMain requires actor init StartBattleScript");
            const bool started=services.startScript(0,slot,0,b.actor(slot).i32(0x18));
            note(services,"BattleScaduleMain.StartBattleScript.init");
            if(started) {
                v.put32(0x7df0,v.u32(0x7df0)|1U);
                finishPass(work);note(services,"BattleScaduleMain.initReturn");return;
            }
        }
        ++work.nextActor;work.stage=1;
    }
    if(work.stage==3) {
        if(v.i32(0x8bc0)>0 && !work.held) {
            work.nextActor=0;
            while(work.nextActor<13 && !b.actor(work.nextActor).u8(0)) ++work.nextActor;
            work.stage=work.nextActor<13?4U:6U;
        } else work.stage=6;
    }
    if(work.stage==4) {
        if(!services.startScript) throw Unsupported("BattleScaduleMain requires formation StartBattleScript");
        const bool started=services.startScript(0,work.nextActor,100,v.i32(0x8bc0));
        note(services,"BattleScaduleMain.StartBattleScript.monitor");
        if(started) {v.put32(0x7df0,v.u32(0x7df0)|4U);work.stage=5;}
        else work.stage=6;
    }
    if(work.stage==5) {
        if(!services.executeScript) throw Unsupported("BattleScaduleMain requires formation BattleScriptExec");
        const bool yielded=services.executeScript();
        note(services,"BattleScaduleMain.BattleScriptExec.monitor");
        if(yielded) {finishPass(work);note(services,"BattleScaduleMain.monitorReturn");return;}
        work.stage=6;
    }
    if(work.stage==6) {
        v.put32(0x7df0,v.u32(0x7df0)&~4U);work.stage=7;
        note(services,"BattleScaduleMain.clearMonitorFlag");
    }
    throw Unsupported("before CalcBattleFieldParam");
}
}
