#include "battle_action_exec.h"
#include "battle_action_request.h"
#include "battle_actors.h"
#include "battle_physical.h"
#include "battle_disappearance.h"
#include <algorithm>
#include <cmath>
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
void cover(BattleState& b,unsigned slot,unsigned partySlots,const BattleActionServices& s) {
    auto a=b.actor(slot);
    const auto r=rec(a);
    const auto priority=[&](ConstBattleImageView who){
        const unsigned index=who.u32(4);
        return who.i32(0x14)==0 && index<partySlots ? int(index)+2 : 1;
    };
    switch(a.i32(r+8)) {
    case 0: {
        const auto target=actor(a.u64(0x4e8));
        const auto attacker=a.u64(0x4e0);
        const bool animated=attacker && b.actor(actor(attacker)).u8(0x628);
        const auto home=call(s.coverPosition,"Cover home position",slot,true);
        auto position=call(s.coverPosition,"Cover target position",target,false);
        const auto integer=[](float value){
            if(std::isnan(value))return 0;
            if(double(value)>=INT32_MAX)return int(INT32_MAX);
            if(double(value)<=INT32_MIN)return int(INT32_MIN);
            return int(value);
        };
        position[0]-=16.0f;
        a.put32(r+12,std::uint32_t(integer(home[0])));
        a.put32(r+16,std::uint32_t(integer(home[1])));
        a.put32(r+20,a.u32(0xa0));
        a.put32(0xa0,b.actor(target).u32(0xa0));
        call(s.placeCover,"Cover actor placement",slot,position,priority(b.actor(target)));
        call(s.setAnimation,"Cover pose",slot,1);
        wait(b,animated?5:15);
        a.put32(r+8,animated?2:1);
        break;
    }
    case 1: {
        const std::array<float,2> home{float(a.i32(r+12)),float(a.i32(r+16))};
        call(s.placeCover,"Cover actor restoration",slot,home,priority(a));
        a.put64(0x4e0,0);
        a.put64(0x4e8,0);
        a.put32(0xa0,a.u32(r+20));
        resetBattleAction(b,slot);
        call(s.waitAnimation,"SetChrWaitAnim",slot);
        break;
    }
    case 2:
        if(a.u8(0x506))a.put32(r+8,1);
        break;
    }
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
ConstBattleImageView command(const BattlePersistentState& game,int id) {
    const auto it=game.commands.find(id);
    if(it==game.commands.end()) throw Unsupported("ChrActionStart requires the original command record");
    return it->second.view();
}
unsigned passCell(ConstBattleImageView a) {
    const auto p=a.i32(0x41c);
    if(p<0 || p>=4) throw Unsupported("ChrActionStart pass outside original actor work");
    return unsigned(p);
}
int fusionTargetMode(ConstBattleImageView magic) {
    const auto target=magic.u8(0x44);
    if(target&0x40U)return 8;
    if(target&8U)return 5;
    if(target&4U)return 4;
    if(target&2U)return 1;
    return (target&0x11U)==0x10U?11:0;
}
bool backup(BattleState& b,const BattlePersistentState& game,unsigned slot,std::uint64_t target,const BattleActionServices& s) {
    auto v=b.view();const auto a=b.actor(slot);bool found=false;auto sequence=v.u32(0x8130);
    for(int i=12;i>=0;--i) {
        auto x=b.actor(unsigned(i));
        if(i==a.i32(4) || !x.u8(0) || x.i32(0x14)!=a.i32(0x14) || (x.u16(0xb4)&0x18c0U) ||
            (x.u32(0xb8)&2U) || x.i32(0x1b0)>0 || !(x.u32(0xb8)&0x800000U)) continue;
        const auto p=passCell(x);x.put32(0x434+4*p,a.u32(0x434));x.put64(0x448+8*p,target);x.put32(0x420,x.u32(0x420)+1);
        for(unsigned j=0;;++j) {
            if(j>=64) throw Unsupported("Backup command list lacks its original sentinel");
            const int id=x.i32(0x2b4+4*j);if(id<0) break;const auto c=command(game,id);
            if(c.u8(0x26)==1) {x.put32(0x434+4*p,(c.u8(0x1c)&8U)?5:4);break;}
        }
        x.put32(0x418,1);x.put32(0x468,0);x.put32(0xa8,50);
        setBattlePlayAction(b,game,unsigned(i),command(game,1).u8(0x26),s);
        if(!found) sequence=v.u32(0x8130);found=true;flag(x,0xbc,0x8000000U);
    }
    if(found) {call(s.statusMessage,"Backup system message",0x13b);v.put32(0x8130,sequence);}
    return found;
}
void actionStart(BattleState& b,BattlePersistentState& game,unsigned slot,const BattleActionServices& s) {
    auto a=b.actor(slot);auto v=b.view();const auto r=rec(a);const auto c=command(game,a.i32(0x418));
    int step=a.i32(r+8);
    const auto eligible=[&] {
        if(v.i32(0x6dfc)!=2 || (v.u32(0x7dec)&0x400U)) return false;
        if(a.u32(0xb4)&std::uint32_t(std::int32_t(command(game,a.i32(0x418)).i16(0x18)))) {a.put32(0x638,0);return false;}
        return true;
    };
    const auto spell=[&] {const auto id=a.u32(0x424+4*passCell(a));a.put32(0x46c,id);a.put32(0x470,id);};
    if(step==0) {
        a.put32(0x178,0);a.put32(0x174,0);
        if(checkBattleEquipFlag(game,a,0x8000)) flag(v,0x7df0,0x10000);
        call(s.checkEnemyPosition,"CheckEnemyPosition");a.put32(r+8,1);
        if(!eligible()) return;
        if(a.i32(0x14)==0 && !(a.u32(0xb4)&0x1ef0U)) {
            if(a.i32(0x420)>0) spell();
            int id=call(s.checkFusion,"CheckInvokeFusion",slot,1,a.i32(0x418));
            if(id<=0 && a.i32(0x46c)>0 && !(c.u8(0x20)&1U)) id=call(s.checkFusion,"CheckInvokeFusion",slot,2,a.i32(0x46c));
            if(id>0) {
                if(!s.learnFusion||!s.playFusionEffect)
                    throw Unsupported("ChrActionStart Fusion "+std::to_string(id)+" requires original learning and presentation ownership");
                const auto mode=fusionTargetMode(game.magic.at(id).view());
                const auto pass=passCell(a);
                flag(a,0xc0,0x8000000U);
                s.learnFusion(slot,id);
                a.put32(0x418,5);
                a.put32(0x424+4*pass,id);a.put32(0x47c+4*pass,id);
                a.put32(0x434+4*pass,mode);a.put32(0x490+4*pass,mode);
                call(s.statusMessage,"Fusion learned message",0x153);
                a.put32(r+8,500);return;
            }
        }
        step=1;
    }
    if(step==1) {
        a.put32(r+8,a.u32(r+8)+1);
        if(a.u8(0x62c) && (c.u16(0x24)&1U)) {call(s.moveForward,"ChrActionStart MovePos",slot);flag(v,0x7df4,4);return;}
        step=2;
    }
    if(step==2) {
        if(a.i32(0x14)==0 && a.i32(0x420)>0) spell();
        const auto flags=c.u16(0x24);
        if((a.i32(0x46c)>0 && (flags&4U)) || !(flags&2U)) {a.put32(r+8,a.u32(r+8)+1);return;}
        call(s.commandMessage,"command-name top message",a.i32(0x418));
        if(eligible()) a.put32(r+8,a.u32(r+8)+1);else {wait(b,10);a.put32(r+8,202);}return;
    }
    if(step==3) {
        const auto flags=c.u16(0x24);
        for(const auto [bit,mask]:{std::pair<unsigned,unsigned>{12,0x800},{13,0x1000},{14,0x8000},{15,0x40000},{6,0x4000000}})
            if(flags&(1U<<bit)) flag(a,0xc0,mask);
        if(c.i16(0x28)<1) setBattlePlayAction(b,game,slot,c.u8(0x26),s);
        else call(s.startScript,"StartBattleScript",1U,slot,4,int(c.u16(0x28))-1);
        // r is the parent record, captured BEFORE the child push changes depth.
        a.put32(r+8,eligible()?100:202);return;
    }
    if(step==100) {
        a.put32(0x41c,a.u32(0x41c)+1);
        if(a.i32(0x41c)<a.i32(0x420)) {a.put32(0x418,a.u32(0x474));a.put32(0x468,a.u32(0x4d0));a.put32(r+8,300);return;}
        step=200;
    }
    if(step==200) {
        a.put32(r+8,201);
        if(!(a.u32(0xbc)&0x1000000U) && (a.u32(0xc0)&0x14000000U)==0x4000000U && (c.u16(0x24)&64U)) {
            const auto target=v.u64(0x7ea0)?v.u64(0x7ea0):a.u64(0x448);
            if(target && a.i32(0x14)!=b.actor(actor(target)).i32(0x14) && backup(b,game,slot,target,s)) return;
        }
        step=201;
    }
    if(step==201) {a.put32(r+8,202);flag(v,0x7df4,8);if(!v.u8(0x6e7c)) v.put16(0x7db4,0x101);return;}
    if(step==202) {
        a.put32(r+8,203);
        if(!(c.u16(0x24)&128U)) {a.put32(0x1fc,0);a.put32(0xb8,a.u32(0xb8)&0xfff7ffffU);}
        for(unsigned i=0;i<13;++i) {auto x=b.actor(i);
            if(i==a.u32(4) || !x.u8(0) || x.i32(0x14)!=a.i32(0x14) || !(x.u32(0xbc)&0x8000000U)) continue;
            call(s.waitAnimation,"SetChrWaitAnim",i);call(s.moveHome,"Backup MovePos",i);x.put32(0xa8,100);x.put32(0xbc,x.u32(0xbc)&0xf7ffffffU);
        }
        if((a.u32(0xb4)&0x400U) && a.i32(0x238)<2) {a.put32(0xb4,a.u32(0xb4)&0xfffffbffU);a.put32(0x238,0);}
        if(a.u8(0x62c) && a.u8(0x62d) && call(s.moveHome,"ChrActionStart MoveBasePos",slot)) {flag(v,0x7df4,4);return;}
        step=203;
    }
    if(step==203) {
        v.put8(0x7c6c,0);
        for(unsigned i=0;i<13;++i) if(b.actor(i).u8(0) && !b.actor(i).u8(0x504)) call(s.waitAnimation,"SetChrWaitAnim",i);
        endCommand(b,slot,s);if(!(a.u32(0xbc)&0x1000000U)) a.put32(0x638,0);call(s.waitAnimation,"SetChrWaitAnim",slot);return;
    }
    if(step==300) {if(!v.u8(0x6e7c)) v.put16(0x7db4,0x101);a.put32(r+8,301);return;}
    if(step==301) {
        bool party=false,enemy=false;
        if(!(a.u32(0xb4)&0x18c0U) && !(a.u8(0xb8)&2U) && a.i32(0x1b0)<1 && !(a.u32(0xb4)&0x600U)) {
            for(unsigned i=0;i<13;++i) {const auto x=b.actor(i);if(x.u8(0) && !(x.u8(0xb4)&0xc0U)) {if(x.i32(0x14)==0) party=true;else enemy=true;}}
        }
        a.put32(r+8,party && enemy && !(v.u32(0x7dec)&0x400U)?0:200);return;
    }
    if(step==500) {
        v.put32(0x54,255);v.put32(0x58,255);
        v.put32(0x5c,0);v.put32(0x60,0xb0);
        v.put32(0x64,1);v.put32(0x68,1);
        v.put32(0x50,(v.u32(0x50)&~15U)|3U);flag(v,0x7df4,0x10);
        a.put32(r+8,501);step=501;
    }
    if(step==501) {
        call(s.playFusionEffect,"Fusion effect",slot);
        flag(v,0x7df4,8);a.put32(r+8,502);return;
    }
    if(step==502) {v.put32(0x50,v.u32(0x50)&~0x3fU);a.put32(r+8,1);return;}
    throw Unsupported("ChrActionStart step "+std::to_string(step)+" requires its native continuation");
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
        setBattleActionTargetBuffer(b,game,partySlots,a.u32(0x434+4*unsigned(pass)),a.u64(0x448+8*unsigned(pass)),[&]{return call(services.enemyFallback,"original enemy fallback selection",slot);},services.retainEnemyFallback,services.retainTargetModes);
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
bool battleFusionLegacyBoundary(const std::string& reason) {
    return reason.rfind("BattleScene retained ChrActionStart Fusion ",0)==0 &&
        reason.find(" requires original learning and presentation ownership: formation ")!=std::string::npos;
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
        else if(action==10) actionStart(b,game,slot,services);
        else if(action==17) actionEnd(b,slot,services);
        else if(action==13 && !services.retainCover) cover(b,slot,partySlots,services);
        else if(action==21&&services.enemyTransform)services.enemyTransform(slot);
        else if(action==22&&services.startEnemyReturn) {
            if(step==0){
                call(services.startEnemyReturn,"EneActionReturn palette",slot);
                a.put32(r+8,1);
            }else if(step==1){
                call(services.setVisible,"EneActionReturn object",slot,true);
                wait(b,20);a.put32(r+8,2);
            }else if(step==2){
                resetBattleAction(b,slot);
                if(a.i32(0x14)==1){
                    call(services.setVisible,"EneActionReturn object",slot,true);
                    a.put32(0xb4,a.u32(0xb4)&~0x80U);
                }
            }
        }
        else if(action==24) execBattleEnemyDeathAction(b,slot,services);
        else if(action==27&&services.startZantetsukenDisappearance) execBattleZantetsukenDeathAction(b,slot,services);
        else if(action==25&&services.bossDeath)services.bossDeath(slot);
        else if((action==2||action==11||action==12||action==14)&&services.spellAction) services.spellAction(slot);
        else if(action==0) {resetBattleAction(b,slot);call(services.initATBWait,"InitATBWait",slot);a.put32(0x638,0);call(services.waitAnimation,"SetChrWaitAnim",slot);}
        else if(action==3) {call(services.setAnimation,"Defend pose",slot,1);wait(b,2);flag(a,0xb8,0x100000);resetBattleAction(b,slot);}
        else if(action==4 && !services.retainRowChange && services.changeRow) {
            if(!(a.u16(0xb4)&0x4c0U) && !(a.u32(0xb8)&0x20c00U)) {
                a.put32(0xa0,~a.u32(0xa0)&1U);call(services.changeRow,"SetPlayerBasePos/MoveBasePos",slot);
                flag(v,0x7df4,4);resetBattleAction(b,slot);
            }
        }
        else throw Unsupported("ChrActionExec action "+std::to_string(action)+" step "+std::to_string(step)+" requires its native handler");
    }
    // ChrActionExec publishes the current actor only while visiting the
    // pending table. Its normal epilogue clears that owner even if every
    // selected actor was suspended; an explicit boundary keeps the live call.
    v.put64(0x6d70,0);return ran;
}
}
