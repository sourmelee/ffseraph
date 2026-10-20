#include "battle_scheduler_main.h"
#include "battle_enemy.h"
#include <algorithm>

namespace seraph {
namespace {
void note(const BattleSchedulerMainServices& services,const char* phase) {
    if(services.record) services.record(phase);
}
void finishPass(BattleSchedulerMainWork& work) {
    ++work.passes;work.stage=0;work.nextActor=0;
}
std::int32_t s32(std::int64_t n) {
    const auto bits=std::uint32_t(n);
    return bits<=INT32_MAX?std::int32_t(bits):std::int32_t(std::int64_t(bits)-0x100000000LL);
}
unsigned ringIndex(std::int32_t n) {
    if(n<0 || n>=13) throw Unsupported("BattleScaduleMain ready ring index outside original owner");
    return unsigned(n);
}
unsigned actorSlot(std::uint64_t handle) {
    const auto slot=battleActorSlot(handle);
    if(!slot || *slot<0 || *slot>=13)
        throw Unsupported("BattleScaduleMain ready ring requires native actor ownership");
    return unsigned(*slot);
}
void addQueue(BattleState& b,unsigned slot,unsigned begin,unsigned tailOffset) {
    const auto a=b.actor(slot);auto v=b.view();
    for(unsigned k=0;k<13;++k) if(const auto h=v.u64(begin+8*k))
        if(b.actor(actorSlot(h)).i32(4)==a.i32(4)) return;
    const auto tail=ringIndex(v.i32(tailOffset));
    v.put64(begin+8*tail,battleActorHandle(int(slot)));v.put32(tailOffset,(tail+1)%13);
}
bool able(ConstBattleImageView a,bool presence) {
    return (!presence || a.u8(0)) && !(a.u16(0xb4)&0x18c0U) &&
        !(a.u32(0xb8)&2U) && a.i32(0x1b0)<1;
}
void idleCounter(BattleState& b) {
    // Active counter selection reaches script/RNG/action owners which this
    // milestone does not port. Retain at the callee before any partial replay.
    for(unsigned slot=0;slot<13;++slot) {
        const auto a=b.actor(slot);
        if(a.u8(0) && (a.u32(0xbc)&0x800000U))
            throw Unsupported("before CheckCounter active counter selection");
    }
    auto v=b.view();v.put32(0x7df0,v.u32(0x7df0)&~1U);
    for(unsigned slot=0;slot<13;++slot) {
        auto a=b.actor(slot);
        if(a.u8(0) && (a.u32(0xbc)&0x1000000U)) {
            a.put32(0xa8,100);a.put32(0xbc,a.u32(0xbc)&~0x1000000U);
        }
    }
    // This store is unconditional for absent as well as present actors.
    for(unsigned slot=0;slot<13;++slot) b.actor(slot).put32(0x1a4,0);
    v.put32(0x7df0,v.u32(0x7df0)&~0x201U);
}
void ongoingBattle(BattleState& b) {
    unsigned party=0,enemy=0;
    for(unsigned slot=0;slot<13;++slot) {
        const auto a=b.actor(slot);
        if(a.u8(0) && !(a.u8(0xb4)&0xc0U)) {
            if(a.i32(0x14)==0) ++party;else ++enemy;
        }
    }
    if(!party || !enemy)
        throw Unsupported("CheckBattleEnd retained before EndBattleMenu victory/defeat ownership");
}
void idleStatusInterval(BattleState& b) {
    const auto c=b.view();
    if(c.i32(0x15c)>0 && c.i32(0x15c)<=16)
        throw Unsupported("before CheckChrStatusInterval element-expiry palette ownership");
    for(unsigned timer:{0x14cU,0x150U}) if(c.i32(timer)>0 && c.i32(timer)<=16)
        throw Unsupported("before CheckChrStatusInterval periodic HP/MP work");
    for(unsigned slot=0;slot<13;++slot) {
        const auto a=b.actor(slot);
        if(!a.u8(0) || (a.u8(0xb4)&0xc0U) || (a.u8(0xb9)&0xcU)) continue;
        if((a.u32(0x9c)&0x3fffeU) || (a.u32(0xb8)&0xc2U) ||
            ((a.u32(0xb8)&3U)==1U))
            throw Unsupported("before CheckChrStatusInterval active magic status work");
        for(const auto pair:std::array<std::array<unsigned,3>,4>{{
            {0x1b4,0x138,16},{0x1b8,0x140,32},{0x1bc,0x144,32},{0x1c0,0x14c,32}}})
            if(a.i32(pair[0])>0 || a.i32(pair[1])!=int(pair[2]))
                throw Unsupported("before CheckChrStatusInterval factor status work");
        for(unsigned timer:{0x1e0U,0x1e4U,0x1e8U}) if(a.i32(timer)>0)
            throw Unsupported("before CheckChrStatusInterval timed magic status work");
        if(a.u32(0xb4)&0x1903U)
            throw Unsupported("before CheckChrStatusInterval ailment work");
    }
    auto v=b.view();
    for(unsigned timer:{0x15cU,0x14cU,0x150U}) if(v.i32(timer)>0)
        v.put32(timer,s32(std::int64_t(v.i32(timer))-16));
    for(unsigned slot=0;slot<13;++slot) {
        auto a=b.actor(slot);
        if(a.u8(0) && !(a.u8(0xb4)&0xc0U) && !(a.u8(0xb9)&0xcU) && (a.u32(0x9c)&1U))setBattleMagicFloatStatus(a);
    }
}
void copyPlayerCommand(BattleImageView a) {
    // Literal store order in BattleScaduleMain; these disjoint copies do not
    // depend on a reconstructed command or synthesized target owner.
    a.put64(0x434,a.u64(0x490));a.put64(0x46c,UINT64_MAX);
    a.put64(0x424,a.u64(0x47c));a.put32(0x418,a.u32(0x474));
    a.put32(0x42c,a.u32(0x484));a.put32(0x43c,a.u32(0x498));
    a.put64(0x458,a.u64(0x4b0));a.put32(0x430,a.u32(0x488));
    a.put32(0x440,a.u32(0x49c));a.put64(0x450,a.u64(0x4a8));
    a.put64(0x448,a.u64(0x4a0));a.put64(0x460,a.u64(0x4b8));
    a.put32(0x41c,0);a.put32(0x420,a.u32(0x478));a.put32(0x468,a.u32(0x4d0));
}
}
void battleAddCommandQueue(BattleState& b,unsigned slot) {addQueue(b,slot,0x8060,0x805c);}
void battleAddMenuQueue(BattleState& b,unsigned slot) {
    if(b.actor(slot).i32(0x14)!=1) addQueue(b,slot,0x7ff0,0x7fec);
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
    if(work.stage==7) {
        if(!services.calcFieldParam) throw Unsupported("before CalcBattleFieldParam");
        services.calcFieldParam();work.stage=8;work.nextActor=0;
        note(services,"BattleScaduleMain.CalcBattleFieldParam");
    }
    while(work.stage>=8 && work.stage<=10) {
        if(work.stage==8) {
            while(work.nextActor<13) {
                auto a=b.actor(work.nextActor);
                if(a.u8(0) && (a.u32(0xbc)&0x10000000U)) {
                    a.put32(0xbc,a.u32(0xbc)&~0x10000000U);work.stage=9;
                    note(services,"BattleScaduleMain.clearDeathHookFlag");break;
                }
                ++work.nextActor;
            }
            if(work.nextActor==13) {work.stage=11;break;}
        }
        if(work.stage==9) {
            if(!services.startScript) throw Unsupported("BattleScaduleMain requires death StartBattleScript");
            const bool started=services.startScript(0,work.nextActor,3,b.actor(work.nextActor).i32(0x18));
            note(services,"BattleScaduleMain.StartBattleScript.death");
            if(started) {
                auto a=b.actor(work.nextActor);a.put32(0xc0,a.u32(0xc0)|0x200U);work.stage=10;
            } else {++work.nextActor;work.stage=8;}
        }
        if(work.stage==10) {
            if(!services.executeScript) throw Unsupported("BattleScaduleMain requires death BattleScriptExec");
            const bool yielded=services.executeScript();note(services,"BattleScaduleMain.BattleScriptExec.death");
            if(yielded) {finishPass(work);note(services,"BattleScaduleMain.deathReturn");return;}
            ++work.nextActor;work.stage=8;
        }
    }
    if(work.stage==11) {
        if(services.checkCounter) {
            const bool busy=services.checkCounter();note(services,"BattleScaduleMain.CheckCounter");
            if(busy) {finishPass(work);note(services,"BattleScaduleMain.counterReturn");return;}
        } else {idleCounter(b);note(services,"BattleScaduleMain.CheckCounter.idle");}
        work.stage=12;
    }
    if(work.stage==12) {ongoingBattle(b);work.stage=13;note(services,"BattleScaduleMain.CheckBattleEnd.ongoing");}
    if(work.stage==13) {
        if(work.held) {finishPass(work);note(services,"BattleScaduleMain.heldReturn");return;}
        work.stage=14;
    }
    if(work.stage==14) {idleStatusInterval(b);work.stage=15;note(services,"BattleScaduleMain.CheckChrStatusInterval.idle");}
    if(work.stage==15) {
        v.put32(0x7dc0,s32(std::int64_t(v.i32(0x7dc0))+1));work.stage=16;
        note(services,"BattleScaduleMain.tick");
    }
    if(work.stage==16) {
        if(v.i32(0x8058)!=v.i32(0x805c)) {
            const auto head=ringIndex(v.i32(0x8058));const auto handle=v.u64(0x8060+head*8);
            // Validate a nonnull portable owner before the source pop stores.
            if(handle) work.queuedActor=actorSlot(handle);
            v.put64(0x8060+head*8,0);v.put32(0x8058,(head+1)%13);
            note(services,"BattleScaduleMain.popCommandQueue");
            if(handle && able(b.actor(work.queuedActor),false) && (b.actor(work.queuedActor).u32(0xbc)&0x200000U)) {
                v.put32(0x7df0,v.u32(0x7df0)&~1U);work.stage=17;
            } else {work.stage=22;work.nextActor=0;}
        } else {work.stage=22;work.nextActor=0;}
    }
    if(work.stage==17) {
        auto a=b.actor(work.queuedActor);
        if(a.i32(0x14)==1) {
            if(a.u32(0xb4)&0x600U)
                throw Unsupported("before CheckEnemyAutoAction confused/berserk ownership");
            work.stage=18;note(services,"BattleScaduleMain.CheckEnemyAutoAction.normal");
        } else if(a.i32(0x14)==0) {
            copyPlayerCommand(a);work.stage=26;note(services,"BattleScaduleMain.copyPlayerCommand");
        } else work.stage=20;
    }
    if(work.stage==18) {
        if(!services.startScript) throw Unsupported("BattleScaduleMain requires enemy-turn StartBattleScript");
        services.startScript(0,work.queuedActor,4,b.actor(work.queuedActor).i32(0x18));work.stage=19;
        note(services,"BattleScaduleMain.StartBattleScript.turn");
    }
    if(work.stage==19) {
        v.put32(0x7e80,s32(std::int64_t(v.i32(0x7e80))-1));work.stage=20;
        note(services,"BattleScaduleMain.enemyTurnCount");
    }
    if(work.stage==26) {
        if(!services.startAction) throw Unsupported("BattleScaduleMain retained before SetStartAction(10,false)");
        services.startAction(work.queuedActor,10,false);work.stage=27;
        note(services,"BattleScaduleMain.SetStartAction.player");
    }
    if(work.stage==27) {
        auto a=b.actor(work.queuedActor);a.put32(0x19c,s32(std::int64_t(a.i32(0x19c))+1));work.stage=20;
        note(services,"BattleScaduleMain.playerTurnCount");
    }
    if(work.stage==20) {
        auto a=b.actor(work.queuedActor);a.put32(0xbc,a.u32(0xbc)|0x2000000U);work.stage=21;
        note(services,"BattleScaduleMain.turnStarted");
    }
    if(work.stage==21) {
        if(!services.checkEnemyPosition) throw Unsupported("BattleScaduleMain retained before CheckEnemyPosition");
        services.checkEnemyPosition();note(services,"BattleScaduleMain.CheckEnemyPosition");
        finishPass(work);note(services,"BattleScaduleMain.turnReturn");return;
    }
    while((work.stage>=22 && work.stage<=25) || work.stage==28 || work.stage==29) {
        if(work.stage==22) {
            if(work.nextActor==13) {finishPass(work);note(services,"BattleScaduleMain.gaugesReturn");return;}
            auto a=b.actor(work.nextActor);const auto result=a.u32(0xbc);
            if(!able(a,true) || (result&0x200000U) || (!(result&0x100000U) && (result&0x80000U))) {
                ++work.nextActor;continue;
            }
            const auto side=a.i32(0x14);
            if(side<0 || side>1) throw Unsupported("BattleScaduleMain ATB side outside original modifier owner");
            const auto factor=a.i32(0x138);
            const auto speed=std::max(0,s32(std::int64_t(s32(std::int64_t(v.i32(0x130+24*unsigned(side)))*factor))/100+factor));
            if(result&0x100000U) {
                const auto charge=s32(std::int64_t(a.i32(0x410))+speed);a.put32(0x410,charge);
                note(services,"BattleScaduleMain.charge");
                if(a.i32(0x414)<=charge) {
                    a.put32(0xbc,a.u32(0xbc)&~0x100000U);work.stage=25;
                } else ++work.nextActor;
            } else {
                const auto gauge=s32(std::int64_t(a.i32(0x408))+speed);a.put32(0x408,gauge);
                note(services,"BattleScaduleMain.gauge");
                if(a.i32(0x40c)>gauge) ++work.nextActor;
                else if(side==0) {
                    if(a.u32(0xb8)&0x200000U) {
                        a.put32(0x638,0);a.put32(0x500,0);a.put32(0xb8,a.u32(0xb8)&~0x200000U);work.stage=28;
                    } else work.stage=23;
                } else {
                    a.put32(0x410,0);a.put32(0x414,v.i32(0x7de0)/8);
                    a.put32(0xbc,a.u32(0xbc)|0x100000U);
                    note(services,"BattleScaduleMain.beginCharge");++work.nextActor;
                }
            }
        }
        if(work.stage==28) {
            if(!services.clearWaitEffect) throw Unsupported("BattleScaduleMain retained before ClsWaitEffect song-end ownership");
            services.clearWaitEffect(work.nextActor);work.stage=29;note(services,"BattleScaduleMain.ClsWaitEffect.song");
        }
        if(work.stage==29) {
            if(!services.setWaitAnim) throw Unsupported("BattleScaduleMain retained before SetChrWaitAnim song-end ownership");
            services.setWaitAnim(work.nextActor);work.stage=23;note(services,"BattleScaduleMain.SetChrWaitAnim.song");
        }
        if(work.stage==23) {
            const auto a=b.actor(work.nextActor);
            if(a.u32(0xb4)&0x600U) throw Unsupported("before CheckPlayerAutoCommand confused/berserk ownership");
            if(!services.startScript) throw Unsupported("CheckPlayerAutoCommand requires real StartBattleScript");
            const bool started=services.startScript(0,work.nextActor,4,a.i32(0x18));
            note(services,"BattleScaduleMain.CheckPlayerAutoCommand.normal");
            if(started) {++work.nextActor;work.stage=22;} else work.stage=24;
        }
        if(work.stage==24) {
            battleAddMenuQueue(b,work.nextActor);auto a=b.actor(work.nextActor);
            a.put32(0xbc,a.u32(0xbc)|0x80000U);note(services,"BattleScaduleMain.AddMenuQueue");
            ++work.nextActor;work.stage=22;
        }
        if(work.stage==25) {
            battleAddCommandQueue(b,work.nextActor);auto a=b.actor(work.nextActor);
            a.put32(0xbc,a.u32(0xbc)|0x200000U);note(services,"BattleScaduleMain.AddCommandQueue");
            ++work.nextActor;work.stage=22;
        }
    }
}
}
