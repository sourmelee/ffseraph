#include "seraph.h"
#include <algorithm>

namespace seraph {
namespace {
std::int32_t signedWord(std::uint32_t n) {
    return n <= 0x7fffffffU ? static_cast<std::int32_t>(n)
        : static_cast<std::int32_t>(static_cast<std::int64_t>(n)-0x100000000LL);
}
std::int32_t add(std::int32_t a,std::int32_t b) {
    return signedWord(static_cast<std::uint32_t>(a)+static_cast<std::uint32_t>(b));
}
std::int32_t recover(std::int32_t current,std::int32_t maximum,std::int32_t rate) {
    if(rate<=0) return current;
    const auto product=signedWord(static_cast<std::uint32_t>(maximum)*static_cast<std::uint32_t>(rate));
    return add(current,std::max<std::int32_t>(1,product/100));
}
}
std::vector<CleanupMember> writeBackParty(const std::vector<CleanupMember>& input,
                                        std::uint32_t controlFlags) {
    // EndBattle c:63425; ELF 0x384b6c. ARM party writeback 0x384d4c..0x384e7c.
    if(input.size()>5) throw Unsupported("Party snapshot exceeds five player slots");
    std::int32_t hpRate=0,mpRate=0;
    for(const auto& member:input) {
        if(member.active && !(member.battleStatus & 0xc0)) {
            hpRate=add(hpRate,member.persistent.partyHpRecovery);
            mpRate=add(mpRate,member.persistent.partyMpRecovery);
        }
    }
    auto result=input;
    for(auto& member:result) {
        if(!member.active) continue;
        auto& p=member.persistent;
        p.hp=member.battle.hp;
        p.mp=member.battle.mp;
        if(!(member.battleStatus & 0xc0) && (controlFlags & 0x100)) {
            p.hp=recover(p.hp,member.battle.maxHp,add(p.ownHpRecovery,hpRate));
            p.mp=recover(p.mp,member.battle.maxMp,add(p.ownMpRecovery,mpRate));
        }
        // Source applies only an upper clamp, using persistent rather than battle maxima.
        p.hp=std::min(p.maxHp,p.hp);
        p.mp=std::min(p.maxMp,p.mp);
        if(member.battleStatus & 2) member.battleStatus=(member.battleStatus & ~3U)|1U;
        p.rawB0=0;
        p.status=member.battleStatus & 0x20ff;
    }
    return result;
}
}
