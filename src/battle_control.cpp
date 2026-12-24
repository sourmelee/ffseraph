#include "battle_control.h"
#include "battle_death.h"
#include <algorithm>
namespace seraph {
namespace {
int word(std::int64_t n){const auto x=std::uint32_t(n);return x<=INT32_MAX?int(x):int(std::int64_t(x)-0x100000000LL);}
void require(bool ok,const char* reason){if(!ok)throw Unsupported(reason);}
int period(const BattleState& b,int shift,int divisor){return word(std::int64_t(b.view().i32(0x7de0))*(std::int64_t(1)<<shift))/divisor;}
}
void resetBattleCommandAndWait(BattleState& b,unsigned slot,const BattleControlServices& s) {
    auto a=b.actor(slot);
    require(bool(s.initATBWait),"ATB reset requires InitATBWait ownership");
    require(!((a.u32(0xb8)&0x200000U)||(a.u32(0xc0)&4U))||bool(s.clearWaitEffect),
        "ATB reset requires its persistent wait-effect release owner");
    clearBattleCommand(b,slot);
    BattleDeathServices guard;guard.clearWaitEffect=s.clearWaitEffect;
    clearBattleGuard(b,slot,guard);
    if(a.u32(0xc0)&4U){
        a.put64(0x204,0);
        a.put32(0xc0,a.u32(0xc0)&~4U);
        s.clearWaitEffect(slot);
    }
    for(const auto& [bit,timer]:std::array<std::array<unsigned,2>,2>{{{8,0x20c},{16,0x214}}}){
        if(!(a.u32(0xc0)&bit))continue;
        a.put64(timer,0);
        a.put32(0xc0,a.u32(0xc0)&~bit);
    }
    s.initATBWait(slot);
}
bool setBattleControlStatus(BattleState& b,unsigned slot,unsigned type,int duration,const BattleControlServices& s){
    require(type==3||type==5||type==16||type==17,"SetMagicStatus requires its native non-control status owner");
    auto a=b.actor(slot);if(a.u32(0x98)&(1U<<type))return false;
    const auto state=a.u32(0xb8);
    if(type==16){
        resetBattleCommandAndWait(b,slot,s);
        return true;
    }
    if(type==3){
        require(!(state&0x200000U)||bool(s.clearWaitEffect),"Stop requires its persistent wait-effect release owner");
        a.put32(0xb8,state|2U);const int time=word(std::int64_t(b.view().i32(0x7de0))*duration);
        if(a.i32(0x1b0)<time)a.put32(0x1b0,time);
        clearBattleCommand(b,slot);BattleDeathServices guard;guard.clearWaitEffect=s.clearWaitEffect;clearBattleGuard(b,slot,guard);
        a.put32(0xb8,a.u32(0xb8)&~0x800000U);a.put32(0xc0,a.u32(0xc0)&~0x100U);return true;
    }
    if(type==5){const bool fresh=!(state&0x40U);if(fresh){a.put32(0xb8,state|0x40U);a.put32(0x1d0,period(b,4,6));}a.put32(0x1d4,duration);return fresh;}
    if(!(state&1U)){a.put32(0xb8,state|1U);a.put32(0x1ec,period(b,5,5));}
    else{if(a.i32(0x1f0)<=std::min(99,duration))return true;a.put32(0x1ec,period(b,5,5));}
    a.put32(0x1f0,std::min(99,duration));return true;
}
int checkBattleControlInterval(BattleState& b,unsigned slot,unsigned type,const BattleControlServices& s){
    require(type==3||type==5||type==17,"CheckMagicStatusInterval requires its native non-control status owner");auto a=b.actor(slot);
    if(type==3){if(!(a.u32(0xb8)&2U))return 0;const int old=a.i32(0x1b0);a.put32(0x1b0,word(std::int64_t(old)-1));
        if(old>1)return 0;a.put32(0xb8,a.u32(0xb8)&~2U);return 1;}
    if(type==17){if((a.u32(0xb8)&3U)!=1)return 0;const int next=word(std::int64_t(a.i32(0x1ec))-a.i32(0x138));
        if(next<=0&&a.i32(0x1f0)<=0)require(bool(s.deadCharacter),"Doom expiry requires DeadBtlCharacter ownership");
        a.put32(0x1ec,next);if(next>0)return 0;const int count=a.i32(0x1f0);a.put32(0x1f0,word(std::int64_t(count)-1));
        if(count>0){a.put32(0x1ec,period(b,5,5));return 0;}a.put32(0xb8,a.u32(0xb8)&~1U);s.deadCharacter(slot,true);return 2;}
    if(!(a.u32(0xb8)&0x40U))return 0;const int old=a.i32(0x1d0),next=word(std::int64_t(old)-16);
    if(next!=0&&old>15){a.put32(0x1d0,next);return 0;}
    const int hp=word(std::int64_t(a.i32(0x30))-(s.partyUnharmed&&a.i32(0x14)==0?0:std::max(1,a.i32(0x2c)/128)));
    if(hp<1&&!a.u8(0x62f)&&(a.i32(0x14)==0||a.i32(0x14)==1))require(bool(s.deadCharacter),"Sap expiry requires DeadBtlCharacter ownership");
    const auto state=a.u32(0xb8);const int finalHP=std::max(0,hp);
    if(!(hp<1&&!a.u8(0x62f))&&bool(state&0x20000000U)!=(finalHP<=a.i32(0x2c)/8))
        require(bool(s.waitAnimation),"Sap critical state requires SetChrWaitAnim ownership");
    if(hp<1&&!a.u8(0x62f)&&a.i32(0x14)==0)require(bool(s.waitAnimation),"Sap death requires SetChrWaitAnim ownership");
    a.put32(0x1d0,next);a.put32(0x30,finalHP);
    if(hp<1&&!a.u8(0x62f)){if(a.i32(0x14)==1)a.put32(0xbc,a.u32(0xbc)|0x20000U);
        if(a.i32(0x14)==0||a.i32(0x14)==1)s.deadCharacter(slot,true);if(a.i32(0x14)==0)s.waitAnimation(slot);return 2;}
    const auto flags=(state&~0x20000000U)|(finalHP<=a.i32(0x2c)/8?0x20000000U:0);a.put32(0xb8,flags);if(flags!=state)s.waitAnimation(slot);
    const int count=a.i32(0x1d4);a.put32(0x1d4,word(std::int64_t(count)-1));if(count>1){a.put32(0x1d0,period(b,4,6));return 0;}
    a.put32(0xb8,a.u32(0xb8)&~0x40U);return 1;
}
}
