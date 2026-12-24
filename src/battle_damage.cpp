#include "battle_damage.h"
#include <algorithm>
namespace seraph {
namespace {
template<class F,class... A> auto call(const F& f,const char* name,A... args) {
    if(!f) throw Unsupported(std::string("DamageActionExec requires ")+name);
    return f(args...);
}
void flag(BattleImageView a,unsigned p,unsigned bits) {a.put32(p,a.u32(p)|bits);}
}
void applyBattleDamageBoosts(BattleState& b,const StoryBoosts& boosts) {
    const bool safe=boosts.on(StoryBoosts::noDamage),strong=boosts.on(StoryBoosts::oneHit);
    if((!safe&&!strong)||!b.view().u8(0x7db0))return;
    for(unsigned k=0;k<13;++k) {
        auto a=b.actor(k);if(!a.u8(0)||!(a.u32(0xbc)&3)||a.i32(0xc8)>=0)continue;
        if(safe&&a.i32(0x14)==0)a.put32(0xc8,0);
        // HP already committed this action (+0xcc) counts, so a second hit of
        // the same action shows its own number.
        else if(strong&&a.i32(0x14)==1){
            const auto left=std::int64_t(a.i32(0x30))+a.i32(0xcc);
            if(left>0&&a.i32(0xc8)>-left)a.put32(0xc8,std::uint32_t(-left));
        }
    }
}
bool execBattleDamageAction(BattleState& b,const BattleDamageServices& s) {
    auto v=b.view();if(!v.u8(0x7db0)) return false;
    bool hold=false;
    if(v.u8(0x7db1)) for(unsigned k=0;k<5;++k) {
        const auto a=b.actor(k);
        if(a.u8(0) && !(a.u32(0xbc)&0x800) && (a.i32(0xc8) || a.i32(0xd0))) hold=true;
    }
    if(v.u8(0x6e7d)) {v.put8(0x6e7d,0);hold=true;}
    bool busy=hold;
    for(unsigned k=0;k<13;++k) {
        auto a=b.actor(k);if(!a.u8(0) || (a.u32(0xbc)&0x800)) continue;
        bool shown=false;int duration=0,wait=0;
        if((a.u32(0xbc)&8) && (a.i32(0xc8)<0 || a.i32(0xd0)<0) && !(a.u32(0xb8)&2)) {
            call(s.hideStatus,"SetChrStatusNoDisp",k);a.put8(0x629,1);
            call(s.reaction,"hurt EffectPlay",k);shown=true;v.put8(0x7db6,1);
        }
        if(!(a.u32(0xbc)&0x20000000) && (a.u32(0xbc)&3) && !(a.u8(0xb4)&0xc0) && !(a.u8(0xe0)&0x80) && !(a.u8(0xe4)&0x80)) {
            if(a.u32(0xbc)&0x10) {
                shown=true;const auto e=call(s.number,"PlayDamageEfc HP",k,true);
                if(e.controller>=0) {call(s.configure,"number controller flags",e.controller,std::optional<float>{});duration=e.duration;if(hold) wait=std::max(0,duration/2);}
            } else if((a.u32(0xbc)&2) || !(a.u32(0xbc)&0x3f0)) {
                shown=true;const auto e=call(s.miss,"PlayMissEfc",k);
                if(e.controller>=0) {call(s.configure,"miss controller flags",e.controller,std::optional<float>{});if(hold) wait=std::max(0,e.duration/2);}
            }
            if(a.u32(0xbc)&0x20) {
                shown=true;const auto e=call(s.number,"PlayDamageEfc MP",k,false);
                if(e.controller>=0) {call(s.configure,"MP controller flags/delay",e.controller,std::optional<float>{float(-duration)});if(hold) wait=std::max(wait,duration+e.duration/2);duration+=e.duration;}
            }
        }
        if((a.u32(0xbc)&0x60000000)==0x40000000) {
            const auto e=call(s.stun,"PlayStanEfc",k);
            if(e.controller>=0) {shown=true;call(s.configure,"stun controller flags/delay",e.controller,std::optional<float>{float(-duration)});if(hold) wait=std::max(wait,duration+e.duration/2);}
        }
        if(shown && a.u8(0x504)) busy=true;
        if(wait>0) {flag(v,0x7df4,2);v.put32(0x7df8,std::uint32_t(std::max(v.i32(0x7df8),wait)));}
    }
    const auto flags=v.u32(0x7df0);
    for(unsigned k=0;k<13;++k) {
        auto a=b.actor(k);if(!a.u8(0)) continue;
        if(a.u32(0xbc)&3) {
            for(unsigned p:{0xc8U,0xd0U}) {a.put32(p+4,a.u32(p+4)+a.u32(p));a.put32(p,0);}
            for(unsigned p:{0xd8U,0xe0U}) {a.put32(p+4,a.u32(p+4)|a.u32(p));a.put32(p,0);}
            a.put32(0xbc,(a.u32(0xbc)&0x9ffff000)|0x400|((flags&3)?0:0x800000));
        }
        auto act=a.u32(0xc0);
        if(act&0x80000000) {act&=0x7fffffff;a.put32(0xc0,act);a.put32(0x1fc,0);a.put32(0xb8,a.u32(0xb8)&~0x80000U);}
        if(act&0x100000) {a.put32(0xc0,act&~0x100000U);a.put32(0xb8,a.u32(0xb8)&~0x10000000U);}
    }
    v.put32(0x7df0,flags&~2U);if(busy) flag(v,0x7df4,8);
    v.put8(0x7db0,0);v.put16(0x7db2,0);return v.u8(0x7db1) && busy;
}
}
