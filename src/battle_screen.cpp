#include "battle_screen.h"

namespace seraph {
namespace {
void block(unsigned base,unsigned size) {
    if(base%4 || base>BattleState::size-size)
        throw Unsupported("Battle screen work lies outside its original word image");
}
}
void battleShakeExec(BattleState& b,unsigned base,BattleRandom& random) {
    block(base,28);auto v=b.view();const auto flags=v.u32(base);
    if(!(flags&1)) return;
    v.put32(base+20,v.u32(base+20)+1U);
    if(v.i32(base+20)<v.i32(base+24)) return;
    for(unsigned axis=1;axis<=2;++axis) {
        const int amplitude=v.i32(base+4*(axis+2));
        if(amplitude<=0) continue;
        const bool zero=v.i32(base+4*axis)==0;
        const auto value=std::uint32_t(random.rand(amplitude))+unsigned(zero);
        v.put32(base+4*axis,flags&2?0U-value:value);
    }
    v.put32(base+20,0);v.put32(base,flags^2U);
}
void battleScreenEffectExec(BattleState& b,unsigned base) {
    block(base,44);auto v=b.view();const auto initial=v.u32(base);auto mode=initial;
    if(initial&32) {
        if(v.i32(base+0x20)>0) v.put32(base+0x20,v.u32(base+0x20)-1U);
        else {
            const auto repeats=v.i32(base+0x28);bool done=true;
            if(repeats!=0) {
                v.put32(base+0x28,v.u32(base+0x28)-1U);
                v.put32(base+0x20,v.u32(base+0x24));
                if(v.i32(base+0x28)!=0 && repeats>0) done=false;
                else {
                    mode=initial&~16U;v.put32(base,mode);
                    done=v.i32(base+0x28)==0;
                }
            }
            if(done) {mode=initial&~48U;v.put32(base,mode);}
        }
    }
    if(!(mode&2)) return;
    if(v.i32(base+0x14)>0) {v.put32(base+0x14,v.u32(base+0x14)-1U);return;}
    if(!(mode&4)) mode&=~1U;
    else {
        if(mode&8) mode&=~1U;
        mode^=8U;v.put32(base+0x14,v.u32(base+0x18));
    }
    v.put32(base,mode);
}
void battleBackgroundExec(BattleState& b,BattleRandom& random) {
    battleShakeExec(b,0xe4,random);battleScreenEffectExec(b,0x50);
}
void battleMainScreen(BattleState& b,BattleRandom& random) {
    battleShakeExec(b,0x100,random);battleBackgroundExec(b,random);
    battleScreenEffectExec(b,0x7c);battleScreenEffectExec(b,0xa8);
}
}
