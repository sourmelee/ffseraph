#include "battle_script_formula.h"
#include "battle_physical.h"
#include <algorithm>

namespace seraph {
namespace {
std::int32_t signedWord(std::uint32_t value) {
    return value<=INT32_MAX?std::int32_t(value):std::int32_t(std::int64_t(value)-0x100000000LL);
}
}
void applyBattleScriptFormula(BattleState& b,BattleRandom& random,int selected,const BattleScriptFormula& formula,
    const std::function<std::int32_t(int)>& value) {
    const auto v=b.view();const int count=v.i32(0x7e9c);
    if(count<0||count>13)throw Unsupported("ATK_FORMULA resolved target count exceeds its owner");
    std::array<unsigned,13> targets{};
    for(int i=0;i<count;++i){
        const auto slot=battleActorSlot(v.u64(0x7ea0+8*unsigned(i)));
        if(!slot||*slot<0||*slot>=13)throw Unsupported("ATK_FORMULA requires a nonnull original resolved actor");
        targets[i]=unsigned(*slot);
    }
    const bool hasSelected=std::uint32_t(selected)<13;
    for(int i=0;i<count;++i) {
        auto target=b.actor(targets[i]);
        if(hasSelected && (((b.actor(unsigned(selected)).u32(0xc0)&0x2000U)&&target.i32(0xa4)) ||
            (target.u8(0xb9)&0xcU) || (target.u8(0xb4)&0xc0U))){
            target.put32(0xbc,target.u32(0xbc)|2U);
            continue;
        }
        const auto base=signedWord(std::uint32_t(value(target.i32(4)))*std::uint32_t(formula.power))/100;
        const auto spread=random.rand((formula.spreadHigh-formula.spreadLow)*100)+formula.spreadLow*100;
        const auto amount=std::uint32_t(base)+std::uint32_t(signedWord(std::uint32_t(spread)*std::uint32_t(base))/10000);
        const auto delta=formula.healing?amount:0U-amount;
        if(formula.stat==0) {
            target.put32(0xbc,target.u32(0xbc)|0x19U);
            target.put32(0xc8,clampBattleHPDelta(b,signedWord(target.u32(0xc8)+delta)));
        }else if(formula.stat==1) {
            target.put32(0xbc,target.u32(0xbc)|0x29U);
            target.put32(0xd0,std::clamp(signedWord(target.u32(0xd0)+delta),-999,999));
        }
    }
}
}
