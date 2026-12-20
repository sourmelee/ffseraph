#include "battle_scheduler_start.h"
#include "battle_end.h"
#include <algorithm>
#include <limits>

namespace seraph {
namespace {
void note(const BattleSchedulerStartServices& services,const char* phase) {
    if(services.record) services.record(phase);
}
int startMessageId(std::uint32_t flags) {
    return flags&1U?0x109:flags&2U?0x10a:flags&4U?0x10b:-1;
}
void finishPass(BattleSchedulerStartWork& work,BattleImageView v,unsigned next) {
    v.put64(0x6e04,0);
    v.put64(0x6dfc,next);
    ++work.passes;work.stage=0;work.nextActor=0;work.mainPending=false;
}
void finishCall(BattleSchedulerStartWork& work) {
    ++work.passes;work.stage=0;work.nextActor=0;work.mainPending=false;
}
}
bool checkBattleActionWait(BattleState& b) {
    auto v=b.view();std::int32_t top=-1;
    // Scan before the only store, so an invalid native owner cannot partially
    // lower the sequence. Presence and pending_count are not source guards.
    for(unsigned k=0;k<13;++k) {
        const auto slot=v.i32(0x8138+4*k);
        if(slot<0) continue;
        if(slot>=13) throw Unsupported("CheckActionWait pending actor outside original 13 slots");
        const auto a=b.actor(unsigned(slot));
        const auto offset=std::int64_t(0x50c)+std::int64_t(a.i32(0x608))*0x20;
        if(offset<0 || offset+4>std::int64_t(a.size()))
            throw Unsupported("CheckActionWait sequence outside original actor image");
        top=std::max<int>(top,a.i32(std::size_t(offset)));
    }
    const auto frame=v.i32(0x81c0);
    if(frame>31) throw Unsupported("CheckActionWait script stack exceeds original 32 frames");
    for(std::int32_t i=0;i<=frame;++i) top=std::max<int>(top,v.i32(0x81d4+0x2c*unsigned(i)));
    if(top<v.i32(0x8130)) v.put32(0x8130,std::uint32_t(top));
    return top>=0;
}
void checkBattleCharacterActionIdle(const BattleState& b) {
    if(b.view().i32(0x8134)>=1) throw Unsupported("before ChrActionExec active action dispatch");
}
void stepBattleSchedulerStart(BattleSchedulerStartWork& work,BattleState& b,
    const BattleSchedulerStartServices& services) {
    auto v=b.view();
    if(work.stage==0) {
        if(v.u8(0x7db0)) {
            if(!services.damageAction) throw Unsupported("BattleScadule requires DamageActionExec");
            const bool yielded=services.damageAction();
            note(services,"BattleScadule.DamageActionExec");
            if(yielded) {finishCall(work);return;}
        } else note(services,"BattleScadule.DamageActionExec");
        work.stage=1;
    }
    if(work.stage==1) {
        if(v.u8(0x7db4)) {
            if(!services.reflectionDamage) throw Unsupported("BattleScadule requires ReflectionDamage");
            const bool yielded=services.reflectionDamage();
            note(services,"BattleScadule.ReflectionDamage");
            if(yielded) {finishCall(work);return;}
        }
        work.stage=2;
    }
    if(work.stage==2) {
        const bool busy=checkBattleActionWait(b);
        note(services,"BattleScadule.CheckActionWait");work.stage=busy?6U:3U;
    }
    if(work.stage==6) {
        if(services.executeAction) {
            const bool dispatched=services.executeAction();
            note(services,"BattleScadule.ChrActionExec");
            if(dispatched) {finishCall(work);return;}
        } else {
            checkBattleCharacterActionIdle(b);note(services,"BattleScadule.ChrActionExec.idle");
        }
        work.stage=7;
    }
    if(work.stage==7) {
        if(!services.executeScript) throw Unsupported("BattleScadule requires BattleScriptExec");
        const bool yielded=services.executeScript();note(services,"BattleScadule.BattleScriptExec");
        if(yielded) {finishCall(work);return;}
        work.stage=8;
    }
    if(work.stage==8) {
        const auto flags=v.u32(0x7df0);
        v.put32(0x7df0,flags&~0x10000U);
        if(flags&0x20000U) {v.put32(0x7df0,flags&~0x30000U);work.stage=9;}
        else {finishCall(work);return;}
    }
    if(work.stage==9) {
        if(!services.checkEnd) throw Unsupported("before CheckBattleEnd after busy script execution");
        services.checkEnd();note(services,"BattleScadule.CheckBattleEnd");finishCall(work);return;
    }
    if(work.stage==3) {
        if(v.u32(0x7dec)&0x4000U) v.put32(0x7dec,v.u32(0x7dec)&~0x4000U);
        work.stage=4;
    }
    const auto phase=v.u32(0x6dfc);
    if(phase>7) {
        // This is the original unsigned phase guard, after the idle prefix.
        ++work.passes;work.stage=0;work.nextActor=0;work.mainPending=false;return;
    }
    if(phase>=2) {
        work.mainPending=phase==2;
        if(phase==6) {
            stepBattleScheduleEnd(b);note(services,"BattleScadule.BattleScaduleEnd");finishCall(work);return;
        }
        if(phase==2 && services.main) {
            services.main();note(services,"BattleScadule.BattleScaduleMain");finishCall(work);return;
        }
        if(phase==3 && services.victory) {
            services.victory();note(services,"BattleScadule.BattleScaduleWin");finishCall(work);return;
        }
        if(phase==4 && services.defeat) {
            services.defeat();note(services,"BattleScadule.BattleScaduleLose");finishCall(work);return;
        }
        if(phase==5 && services.escape) {
            services.escape();note(services,"BattleScadule.BattleScaduleEscape");finishCall(work);return;
        }
        static constexpr const char* callees[]={"BattleScaduleMain","BattleScaduleWin",
            "BattleScaduleLose","BattleScaduleEscape","BattleScaduleEnd","BattleScaduelTelepo"};
        throw Unsupported(std::string("before ")+callees[phase-2]);
    }
    if(phase==0) {
        if(work.stage==4) {
            const auto id=startMessageId(v.u32(0x7de8));
            if(id>=0) {
                if(!services.startMessage) throw Unsupported("BattleScadule requires original start message");
                services.startMessage(id);
                note(services,"BattleScadule.StartTopMessage");
            }
            work.stage=5;
        }
        v.put32(0x7df4,v.u32(0x7df4)|0x100U);
        if(v.i32(0x7d70)==-1) {
            // Original multiplication wraps in32 bits, then division truncates
            // toward0. In the live message path StartTopMessage already set60.
            const auto product=std::uint32_t(v.u32(0x7de4)*40U);
            const auto signedProduct=product<=std::uint32_t(std::numeric_limits<std::int32_t>::max())
                ?std::int64_t(product):std::int64_t(product)-0x100000000LL;
            v.put32(0x7d70,std::uint32_t(std::max<std::int64_t>(1,signedProduct/16)));
        }
        finishPass(work,v,1);note(services,"BattleScadule.phase1");return;
    }
    while(work.nextActor<13) {
        const auto slot=work.nextActor;
        if(b.actor(slot).u8(0)) {
            if(!services.waitAnimation) throw Unsupported("BattleScadule requires original actor wait pose");
            services.waitAnimation(slot);
            note(services,"BattleScadule.SetChrWaitAnim");
        }
        ++work.nextActor;
    }
    finishPass(work,v,2);note(services,"BattleScadule.phase2");
}
}
