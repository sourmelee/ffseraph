#include "battle_damage_apply.h"

namespace seraph {
namespace {
template<class F,class... A> auto call(const F& f,const char* name,A... args) {
    if(!f) throw Unsupported(std::string("ReflectionDamage requires ")+name);
    return f(args...);
}
void flags(BattleImageView a,unsigned at,std::uint32_t bits) {a.put32(at,a.u32(at)|bits);}
void hpCritical(BattleImageView a) {
    a.put32(0xb8,(a.u32(0xb8)&0xdfffffffU)|(a.i32(0x30)<=a.i32(0x2c)/8?0x20000000U:0));
}
}
bool reflectBattleDamageOne(BattleState& b,const BattlePersistentState& game,unsigned slot,
    const BattleDamageApplyServices& s) {
    // status.py reflection_damage_one at pinned FFOracle35d120; source85934.
    // Word arithmetic uses unsigned aliases to reproduce ARM32 wrap.
    auto a=b.actor(slot);const auto oldStatus=a.u32(0xb4);
    const auto hp=a.u32(0xcc)+a.u32(0xc8),mp=a.u32(0xd4)+a.u32(0xd0);
    const auto removed=a.u32(0xdc)|a.u32(0xd8);
    auto added=a.u32(0xe4)|a.u32(0xe0);
    a.put32(0xc8,0);a.put32(0xcc,hp);a.put32(0xd0,0);a.put32(0xd4,mp);
    a.put32(0xd8,0);a.put32(0xdc,removed);a.put32(0xe0,0);a.put32(0xe4,added);
    if(a.u8(0xbe)&1U) {
        call(s.deadCharacter,"DeadBtlCharacter",slot,true);
        call(s.waitAnimation,"SetChrWaitAnim",slot);return true;
    }
    if(hp) {
        a.put32(0x30,a.u32(0x30)+hp);
        if(a.u8(0x632)) {a.put32(0x30,a.u32(0x634));a.put32(0x634,0);}
        a.put8(0x632,0);
        if(a.i32(0xcc)<0) {
            flags(a,0x1a4,0x200);a.put32(0x1ac,a.u32(0x1ac)+1);
            if(a.i32(0x30)<1) a.put32(0x30,0);
        } else if(a.i32(0x2c)<a.i32(0x30)) a.put32(0x30,a.u32(0x2c));
    }
    if(mp) {
        a.put32(0x38,a.u32(0x38)+mp);
        if(a.i32(0x38)<0) a.put32(0x38,0);
        else if(a.i32(0x38)>a.i32(0x34)) a.put32(0x38,a.u32(0x34));
    }
    if(removed) {call(s.clearStatus,"ClsStatus",slot);added=a.u32(0xe4);}
    if(added && !(a.u8(0xb4)&0xc0U) && a.i32(0x30)>0 && call(s.addStatus,"AddStatus",slot)) return true;
    if(oldStatus&0x80U) {
        if(a.i32(0x30)>0) {call(s.reviveCharacter,"ReturnBtlCharacter",slot);return true;}
        return false;
    }
    if(oldStatus&0x40U) {
        if(a.u8(0xb4)&0x40U) return false;
        a.put32(0x638,0);call(s.initATBWait,"InitATBWait",slot);hpCritical(a);
        call(s.startAction,"SetStartAction",slot,0x10,false);
        if(!(a.u32(0xbc)&0x4000U) || a.i32(0x14)!=0) return true;
        if(a.u8(0)) {
            call(s.reserveSE,"SoundCtrlClass::ReserveSE2",0x2d);
            call(s.setPlayerModel,"SetBtlPlayerModel",slot);a.put32(0xbc,a.u32(0xbc)&0xffffbfffU);
        }
        return true;
    }
    for(unsigned k=0;k<18;++k)
        if(a.u32(0xe8)&(1U<<k)) call(s.setMagicStatus,"SetMagicStatus queued",slot,k,a.i32(0xec+4*k));
    for(unsigned k=0;k<18;++k)
        if(a.u32(0x9c)&(1U<<k)) call(s.setMagicStatus,"SetMagicStatus auto",slot,k,10);
    if(a.u32(0xbc)&0x1000U) {
        const int old=a.i32(0x228);a.put32(0x228,a.u32(0x228)-1);
        if(a.i32(0x228)==0 || old<1) a.put32(0x220,0);
        a.put32(0xbc,a.u32(0xbc)&0xffffefffU);
    }
    if(a.i32(0x134)>=1) {
        const int id=a.i32(0x134);const auto it=game.magic.find(id);
        if(it==game.magic.end()) throw Unsupported("ReflectionDamage requires the original barrier magic record "+std::to_string(id));
        const auto m=it->second.view();const int mode=m.i16(0x24);
        if(std::uint32_t(mode)-5U<4) a.put32(0x220,mode-4);
        flags(a,0xb8,0x400000);a.put32(0x224,m.u8(0x3d));a.put32(0x228,m.i16(0x2a));
    }
    hpCritical(a);bool result=false;
    if(a.i32(0x30)<1) {result=true;call(s.deadCharacter,"DeadBtlCharacter",slot,true);}
    else if((a.u32(0xbc)&0x4000U) && a.i32(0x14)==1) {
        result=true;call(s.setEnemyTransform,"SetEnemyTransformStatus",slot,true);
        if(a.u8(0x504) && !a.u8(0x506)) {a.put8(0x506,1);b.view().put32(0x6ce8,b.view().u32(0x6ce8)+1);}
    } else if((a.u32(0xbc)&0x4000U) && a.i32(0x14)==0) {
        call(s.setPlayerTransform,"SetPlayerTransform",slot);
        if(a.u8(0xb4)&0x30U) call(s.clearGuard,"ClsChrGuard",slot);
        result=true;
    }
    if(a.u8(0x504)) return result;
    if(a.u8(0xb4)&0xc0U) {call(s.waitAnimation,"SetChrWaitAnim",slot);return true;}
    call(s.startAction,"SetStartAction",slot,0x10,true);return true;
}
bool reflectBattleDamage(BattleState& b,const BattlePersistentState& game,const BattleDamageApplyServices& s) {
    // death.py reflection_damage; source70967. The loop clears all thirteen
    // records, including absent actors, and preserves the compiler's diagonal
    // queued-time store (+ec+4*slot), rather than clearing every timed timer.
    auto v=b.view();const auto sequence=v.u32(0x8130);bool result=false;
    for(unsigned slot=0;slot<13;++slot) {
        auto a=b.actor(slot);
        if(a.u8(0) && (a.u32(0xbc)&0x400U)) {
            a.put8(0x629,0);call(s.waitAnimation,"SetChrWaitAnim",slot);
            result=reflectBattleDamageOne(b,game,slot,s)||result;
        }
        a.put64(0xe4,0);a.put64(0xcc,0);a.put64(0xc4,0);a.put64(0xdc,0);a.put64(0xd4,0);
        a.put32(0xec+4*slot,0);a.put32(0x134,0);a.put32(0xbc,a.u32(0xbc)&0x5ffcf000U);
    }
    call(s.calcFieldParam,"CalcBattleFieldParam");call(s.calcActivateParam,"CalcActivateParam",true);
    v.put32(0x8130,sequence);
    if(result && v.u8(0x7db5)) flags(v,0x7df4,8);
    v.put8(0x7db4,0);return result;
}
}
