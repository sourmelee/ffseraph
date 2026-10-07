#include "battle_field_param.h"

namespace seraph {
void calcBattleFieldParam(BattleState& b,const BattlePersistentState& persistent) {
    auto v=b.view();
    // Preserve the original stores before GetMgcData: even an unavailable song
    // record retains these clears rather than restoring a pre-call image.
    for(unsigned offset:{0x134U,0x12cU,0x144U,0x13cU,0x124U,0x11cU,
            0x168U,0x160U,0x178U,0x170U,0x188U,0x180U}) v.put64(offset,0);
    for(unsigned slot=0;slot<BattleState::actorCount;++slot) {
        const auto actor=b.actor(slot);
        if(!actor.u8(0) || !(actor.u32(0xb8)&0x200000U)) continue;
        const auto id=actor.i32(0x500);
        const auto found=persistent.magic.find(id);
        if(found==persistent.magic.end())
            throw Unsupported("CalcBattleFieldParam requires persistent GetMgcData record "+std::to_string(id));
        const auto magic=found->second.view();
        const auto mask=std::uint32_t(std::int32_t(magic.i16(0x2e)));
        const auto amount=magic.i16(0x2a),regen=magic.i16(0x2c);
        const bool negate=magic.i16(0x24)==1,opposite=magic.i16(0x26)==2;
        const unsigned table=magic.u16(0x42)&0x800U?0x160U:0x11cU;
        for(unsigned k=0;k<6;++k) {
            if(!(mask&(1U<<k))) continue;
            const auto side=opposite?(~actor.u32(0x14)&1U):actor.u32(0x14);
            if(side>1) throw Unsupported("CalcBattleFieldParam side indexes outside native song tables");
            const unsigned offset=table+(side*6+k)*4;
            const auto value=(k==1 || k==2) && regen>=1?regen:amount;
            const auto old=std::int64_t(v.i32(offset));
            const auto magnitude=old<0?-old:old;
            // The original compares abs(old) with the signed incoming amount,
            // not abs(amount). Equal magnitudes keep the first indexed actor.
            if(magnitude<value) v.put32(offset,std::uint32_t(negate?-value:value));
        }
    }
    for(unsigned k=0;k<12;++k)
        v.put32(0x11c+4*k,v.u32(0x11c+4*k)+v.u32(0x160+4*k));
    const auto period=v.u32(0x7de0)<<2;
    if(!v.u32(0x120) && !v.u32(0x138)) v.put32(0x14c,period);
    if(!v.u32(0x124) && !v.u32(0x13c)) v.put32(0x150,period);
}
}
