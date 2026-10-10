#include "battle_action_exec.h"
#include "battle_action_request.h"
#include "battle_actors.h"
#include "battle_physical.h"
#include <algorithm>
namespace seraph {
namespace {
template<class F,class... A> auto call(const F& f,const char* name,A... args) {
    if(!f) throw Unsupported(std::string("Native battle action requires ")+name);
    return f(args...);
}
unsigned rec(ConstBattleImageView a) {
    const auto p=std::int64_t(0x508)+std::int64_t(a.i32(0x608))*32;
    if(p<0 || p+32>std::int64_t(a.size())) throw Unsupported("Action record outside original actor image");
    return unsigned(p);
}
void clearRecord(BattleImageView a,unsigned p) {for(unsigned i=0;i<32;i+=8) a.put64(p+i,0);}
int pending(const BattleState& b,int identity) {
    for(unsigned i=0;i<13;++i) if(b.view().i32(0x8138+4*i)==identity) return int(i);
    return -1;
}
unsigned actor(std::uint64_t h) {
    const auto s=battleActorSlot(h);
    if(!s || *s<0 || *s>=13) throw Unsupported("Action requires a nonnull real actor owner");
    return unsigned(*s);
}
void flag(BattleImageView a,unsigned p,std::uint32_t bits) {a.put32(p,a.u32(p)|bits);}
void wait(BattleState& b,int n) {auto v=b.view();flag(v,0x7df4,2);v.put32(0x7df8,std::max(n,v.i32(0x7df8)));}
void waitActor(BattleState& b,unsigned s) {
    auto a=b.actor(s);if(a.u8(0x504) && !a.u8(0x506)) {a.put8(0x506,1);b.view().put32(0x6ce8,b.view().u32(0x6ce8)+1);}
}
void endCommand(BattleState& b,unsigned slot,const BattleActionServices& services) {
    auto a=b.actor(slot);a.put32(0xb8,a.u32(0xb8)&0x3fff0bffU);a.put16(0x630,1);
    a.put32(0xc0,a.u32(0xc0)&0x81f8071fU);a.put32(0xa8,100);a.put32(0xac,0);a.put32(0x470,UINT32_MAX);
    a.put8(0x154,0);a.put32(0x158,0);a.put32(0xb0,0);a.put32(0x418,0);a.put32(0x41c,0);
    a.put32(0x420,0);a.put32(0x468,0);a.put32(0x46c,UINT32_MAX);
    for(unsigned i=0;i<32;i+=8) {a.put64(0x448+i,0);a.put64(0x424+i,0);}a.put64(0x180,0);
    resetBattleAction(b,slot);
    if(a.u8(0x62e)) call(services.initATBWait,"InitATBWait",slot);
    call(services.waitAnimation,"SetChrWaitAnim",slot);
}
void actionEnd(BattleState& b,unsigned slot,const BattleActionServices& services) {
    auto a=b.actor(slot);auto v=b.view();const auto r=rec(a);const auto step=a.u32(r+8);
    if(step>=4) return;
    if(step==0) {a.put32(r+8,1);resolveBattleAttackTargets(b);v.put16(0x7db0,0x101);return;}
    if(step==1) {a.put32(r+8,2);flag(v,0x7df4,8);if(!v.u8(0x6e7c)) v.put16(0x7db4,0x101);return;}
    if(step==2) {
        a.put32(r+8,3);
        for(unsigned s=0;s<13;++s) if(b.actor(s).u8(0) && !b.actor(s).u8(0x504)) call(services.waitAnimation,"SetChrWaitAnim",s);
        if(a.u8(0x62c) && a.u8(0x62d) && call(services.moveHome,"MoveBasePos",slot)) {flag(v,0x7df4,4);return;}
    }
    v.put8(0x7c6c,0);endCommand(b,slot,services);
}
bool counter(const BattleState& b,ConstBattleImageView a,ConstBattleImageView t) {
    return (t.u32(0xc0)&0x100U) && !(t.u32(0xb4)&0x20U) && a.i32(0x14)!=t.i32(0x14) &&
        !(b.view().u32(0x7df0)&0x200U) && !(t.u32(0xbc)&0x1000000U);
}
void attack(BattleState& b,BattlePersistentState& game,unsigned partySlots,unsigned slot,const BattleActionServices& services) {
    auto a=b.actor(slot);auto v=b.view();const auto r=rec(a);int step=a.i32(r+8),next5=5;
    if(step==0) {
        a.put32(r+8,1);
        if(!a.u8(0x628)) {call(services.flashPalette,"static enemy attack palette",slot);wait(b,6);return;}
    } else if(step==1) {
        if(!a.u8(0x628)) call(services.restoreStatusPalette,"SetStatusPal",slot);
    } else if(step>=2 && step<=5) {
        if(step==2) {v.put32(0x50,v.u32(0x50)&~0x30U);step=3;a.put32(r+8,3);}
        if(step==3) {
            const auto mask=a.u32(0xc4);
            if(!(a.u32(0xbc)&0x8000000U) && mask) {
                int i=a.i32(r+16);
                for(;i<15;++i) {
                    const auto bit=1U<<(unsigned(i)&31U);
                    if(bit&mask) {
                        call(services.statusMessage,"status-landed system message",299+i);
                        if(bit&0xc0U) a.put32(r+8,5);else a.put32(r+16,unsigned(i)+1);
                        return;
                    }
                    a.put32(r+16,unsigned(i)+1);
                }
                a.put32(0xc4,0);
            }
            next5=step+2;a.put32(r+8,step+1);step=4;
        }
        if(step==4) {
            const int cover=a.i32(r+20);
            if(cover>=0 && a.u8(0x628)) {waitActor(b,unsigned(cover));a.put32(r+20,UINT32_MAX);return;}
            a.put32(r+8,next5);
        }
        resolveBattleAttackTargets(b);v.put16(0x7db0,0x101);
        if(v.u32(0x7f08)==1) {
            const auto t=b.actor(actor(v.u64(0x7f10)));
            if(counter(b,a,t) && (std::int64_t(t.i32(0xc8))+t.i32(0x30)>0 || !(t.u16(0xe0)&0x1ee0U))) {
                a.put32(r+8,500);return;
            }
        }
        if(a.u8(0x15c) && a.i32(r+12)<2) {a.put32(r+8,0);return;}
        resetBattleAction(b,slot);return;
    } else if(step==500 || step==501) throw Unsupported("ChrActionAttack requires original counter-stance action");
    else return;
    a.put32(r+16,0);a.put32(r+20,UINT32_MAX);
    if(!a.i32(r+12)) {
        const int pass=a.i32(0x41c);
        if(pass<0 || pass>1) throw Unsupported("Attack target pass exceeds original two cells");
        setBattleActionTargetBuffer(b,game,partySlots,a.u32(0x434+4*unsigned(pass)),a.u64(0x448+8*unsigned(pass)));
    }
    if(v.i32(0x7f08)<1) {resetBattleAction(b,slot);return;}
    const MemberStatusImage* m=nullptr;
    if(a.u64(8)) {const auto it=game.members.find(int(a.u64(8)-1));if(it==game.members.end()) throw Unsupported("Attack lacks its persistent member");m=&it->second;}
    setBattleUseWeaponParam(a,m,game,a.i32(r+12));
    if(!(a.u32(0xbc)&0x8000000U) && checkBattleProtect(b,game,partySlots,slot,actor(v.u64(0x7f10)))) {
        const auto sequence=v.u32(0x8130);const auto cover=actor(v.u64(0x7f80));auto c=b.actor(cover);
        c.put64(0x4e0,battleActorHandle(int(slot)));c.put64(0x4e8,v.u64(0x7f10));v.put64(0x7f10,battleActorHandle(int(cover)));
        setBattleStartAction(b,game,cover,13,services);
        if(!a.u8(0x628)) waitActor(b,cover);else {v.put32(0x8130,sequence);a.put32(r+20,cover);}
    }
    if(v.u32(0x7f08)==1 && counter(b,a,b.actor(actor(v.u64(0x7f10)))))
        throw Unsupported("ChrActionAttack requires original counter-stance roll");
    BattlePhysicalServices physical;physical.isBothHand=services.isBothHand;
    if(checkBattleCritical(b,game,slot,physical)) {
        flag(a,0xb8,0x2000);flag(a,0xc0,0x400);v.put32(0x6c,UINT32_MAX);
        v.put32(0x70,3);v.put32(0x74,3);v.put32(0x78,2);flag(v,0x50,0x30);
    }
    call(services.setAnimation,"MtxAnmCtrl::SetAnimeID",slot,0);resolveBattleAttackTargets(b);
    const auto count=v.u32(0x7e9c);
    if(!count) throw Unsupported("Original attack resolved a null target list");
    for(unsigned i=0;i<count;++i) {
        auto t=b.actor(actor(v.u64(0x7ea0+8*i)));
        if(!(v.u32(0x7df0)&0x200U)) {t.put64(0x4f0,battleActorHandle(int(slot)));t.put32(0x4f8,a.u32(0x418));t.put32(0x4fc,a.u32(0x46c));}
    }
    for(unsigned i=0;i<count;++i) setBattleNormalPhysicalAttack(b,game,slot,actor(v.u64(0x7ea0+8*i)));
    if(a.u8(0x628)) call(services.attackMotion,"PlayAttackMotion",slot);
    call(services.attackEffect,"PlayAttackEffect",slot,false);flag(v,0x7df4,8);
    a.put32(0xc0,a.u32(0xc0)&~0x400U);a.put32(r+8,a.u32(r+8)+1);a.put32(r+12,a.u32(r+12)+1);
}
}
void resetBattleAction(BattleState& b,unsigned slot) {
    auto a=b.actor(slot);auto v=b.view();const auto p=pending(b,a.i32(4));if(p<0) return;
    const int depth=a.i32(0x608);clearRecord(a,rec(a));a.put32(0x608,std::uint32_t(depth)-1);
    if(depth<1) {a.put8(0x504,0);if(a.u8(0x506)) {a.put8(0x506,0);v.put32(0x6ce8,v.u32(0x6ce8)-1);}}
    else if(a.u8(0x504)) return;
    v.put32(0x8138+4*unsigned(p),UINT32_MAX);v.put32(0x8134,v.u32(0x8134)-1);v.put32(0x7df0,v.u32(0x7df0)&~0x10000U);
}
void setBattleStartAction(BattleState& b,const BattlePersistentState& game,unsigned slot,int action,const BattleActionServices& services,bool keepStatus) {
    auto a=b.actor(slot);auto v=b.view();flag(v,0x7df4,8);int p=pending(b,a.i32(4));
    if(p<0) {for(unsigned i=0;i<13;++i) if(v.i32(0x8138+4*i)==-1) {p=int(i);break;}if(p<0) return;v.put32(0x8134,v.u32(0x8134)+1);}
    v.put32(0x8138+4*unsigned(p),a.u32(4));
    if(action==10 && checkBattleEquipFlag(game,a,0x8000)) flag(v,0x7df0,0x10000);
    a.put32(0x608,0);clearRecord(a,0x508);a.put32(0x508,action);v.put32(0x8130,v.u32(0x8130)+1);a.put32(0x50c,v.u32(0x8130));a.put8(0x504,1);
    if(!keepStatus) call(services.hideStatus,"SetChrStatusNoDisp",slot);
}
void setBattlePlayAction(BattleState& b,const BattlePersistentState& game,unsigned slot,int action,const BattleActionServices& services) {
    auto a=b.actor(slot);if(pending(b,a.i32(4))<0) {setBattleStartAction(b,game,slot,action,services);return;}
    const auto depth=a.i32(0x608);if(depth>=24) throw Unsupported("Nested action record exceeds original actor image");
    a.put32(0x608,std::uint32_t(depth)+1);const auto p=rec(a);clearRecord(a,p);a.put32(p,action);
    auto v=b.view();v.put32(0x8130,v.u32(0x8130)+1);a.put32(p+4,v.u32(0x8130));
}
void resolveBattleAttackTargets(BattleState& b) {
    auto v=b.view();const auto count=v.u32(0x7f08);if(count>13) throw Unsupported("Attack target list exceeds original capacity");
    v.put32(0x7e9c,0);for(unsigned p=0x7ea0;p<=0x7f00;p+=8) v.put64(p,0);
    for(unsigned i=0;i<count;++i) {auto h=v.u64(0x7f10+8*i);if(b.actor(actor(h)).u32(0xbc)&4U) h=v.u64(0x7f80+8*i);v.put64(0x7ea0+8*i,h);}
    v.put32(0x7e9c,count);
}
bool checkBattleProtect(BattleState& b,BattlePersistentState& game,unsigned partySlots,unsigned attacker,unsigned target) {
    auto v=b.view();for(unsigned p=0x7f80;p<=0x7fe0;p+=8) v.put64(p,0);v.put32(0x7f78,0);
    const auto a=b.actor(attacker),t=b.actor(target);
    if(!(t.u32(0xb8)&0x20000000U) || a.i32(0x14)==0 || t.i32(0x14)!=0 || (t.u32(0xb4)&0xc0U) || (t.u32(0xb8)&0xc00U)) return false;
    if(partySlots>5) throw Unsupported("Cover partition exceeds five party slots");
    for(unsigned k=0;k<partySlots;++k) {
        const auto x=b.actor(k);
        if(!x.u8(0) || x.i32(4)==a.i32(4) || x.i32(4)==t.i32(4) || (x.u16(0xb4)&0x1ef0U) || (x.u16(0xb8)&0xc02U) || !x.u64(8)) continue;
        const auto m=game.members.find(int(x.u64(8)-1));if(m==game.members.end()) throw Unsupported("Cover lacks original persistent member");
        if(game.random.rand(100)>=m->second.view().i32(0x140)) continue;
        bool listed=false;for(unsigned i=0;i<v.u32(0x7f08);++i) if(v.u64(0x7f10+8*i)==battleActorHandle(int(k))) listed=true;
        if(listed) continue;
        if(!v.u64(0x7f80)) {v.put64(0x7f80,battleActorHandle(int(k)));v.put32(0x7f78,v.u32(0x7f78)+1);}
        else if(b.actor(actor(v.u64(0x7f80))).i32(0x30)<x.i32(0x30)) v.put64(0x7f80,battleActorHandle(int(k)));
    }
    return v.i32(0x7f78)>0;
}
bool execBattleCharacterActions(BattleState& b,BattlePersistentState& game,unsigned partySlots,const BattleActionServices& services) {
    auto v=b.view();if(v.i32(0x8134)<1) return false;bool ran=false;
    for(unsigned i=0;i<13;++i) {
        const auto id=v.i32(0x8138+4*i);if(id<0) continue;if(id>=13) throw Unsupported("Pending action actor outside original roster");
        const auto slot=unsigned(id);auto a=b.actor(slot);const auto r=rec(a);
        if(v.i32(0x8130)>a.i32(r+4)) continue;v.put64(0x6d70,battleActorHandle(id));
        if(!a.u8(0)) {resetBattleAction(b,slot);continue;}
        if(v.i32(0x6ce8)>=1 && !a.u8(0x506)) continue;
        if(a.u64(0x610)) {if(b.actor(actor(a.u64(0x610))).u8(0x504)) continue;a.put64(0x610,0);}
        ran=true;const int action=a.i32(r),step=a.i32(r+8);
        if(action==18) {
            if(step==0) {setBattlePlayAction(b,game,slot,v.i32(0x81c4),services);a.put32(r+8,a.u32(r+8)+1);}
            else if(step==1 && pending(b,a.i32(4))>=0) {clearRecord(a,r);a.put32(r,17);}
        } else if(action==16) {
            if(step==0) {
                a.put32(r+8,1);
                if(call(services.returnHome,"ChrActionMoveBasePos movement",slot)) {flag(v,0x7df4,4);continue;}
            } else if(step!=1) continue;
            resetBattleAction(b,slot);call(services.waitAnimation,"SetChrWaitAnim",slot);
        } else if(action==1) attack(b,game,partySlots,slot,services);
        else if(action==17) actionEnd(b,slot,services);
        else if(action==0) {resetBattleAction(b,slot);call(services.initATBWait,"InitATBWait",slot);a.put32(0x638,0);call(services.waitAnimation,"SetChrWaitAnim",slot);}
        else if(action==3) {call(services.setAnimation,"Defend pose",slot,1);wait(b,2);flag(a,0xb8,0x100000);resetBattleAction(b,slot);}
        else throw Unsupported("ChrActionExec action "+std::to_string(action)+" step "+std::to_string(step)+" requires its native handler");
    }
    // ChrActionExec publishes the current actor only while visiting the
    // pending table. Its normal epilogue clears that owner even if every
    // selected actor was suspended; an explicit boundary keeps the live call.
    v.put64(0x6d70,0);return ran;
}
}
