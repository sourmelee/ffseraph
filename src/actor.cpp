#include "seraph.h"

namespace seraph {
namespace {
std::int32_t signedBits(std::uint32_t bits) {
    return bits<=0x7fffffffU ? std::int32_t(bits) : std::int32_t(std::int64_t(bits)-0x100000000LL);
}
std::int32_t percentage(std::int32_t current,std::int32_t maximum) {
    // ARM64 mul w8,w8,w9; sdiv w0,w8,w10 at ELF VA 0x3ab6c8/0x3ab6cc.
    auto numerator=signedBits(std::uint32_t(current)*100U);
    return maximum ? signedBits(std::uint32_t(std::int64_t(numerator)/maximum)) : 0;
}
}
Actor enemyVitals(int slot,int id,const Monster& m,std::uint8_t flags) {
    if(slot<5 || slot>12 || id<0 || m.maxHp<0) throw std::runtime_error("Invalid enemy initialization");
    // SetBtlEnemyParam ends by applying these statuses; recover their effects first.
    if(m.initialStatus & 0x3ffffU) throw Unsupported("Enemy initial-status application not reconstructed");
    Actor actor{slot,2,id,true,{}};
    // SetBtlEnemyParam c:79729-79759, c:79833: flag bit 0 zeroes current HP.
    actor.vitals=Vitals{m.level,m.maxHp,(flags&1) ? 0 : m.maxHp,m.maxHp/8,m.maxHp/8};
    return actor;
}
std::int32_t actorParameter(const Actor& actor,std::uint32_t key) {
    // Parameter IDs verified from the binary's 113-byte jump table at ELF 0x3186cc.
    if(key<2 || key>10) throw Unsupported("Actor parameter " + std::to_string(key));
    if(!actor.vitals) throw Unsupported("Actor life stats not initialized for slot " + std::to_string(actor.slot));
    const auto& v=*actor.vitals;
    switch(key) {
    case 2:return v.level;
    case 3:return v.maxHp;
    case 4:return v.maxMp;
    case 5:return v.hp;
    case 6:return v.mp;
    case 7:return signedBits(std::uint32_t(v.maxHp)-std::uint32_t(v.hp));
    case 8:return signedBits(std::uint32_t(v.maxMp)-std::uint32_t(v.mp));
    case 9:return percentage(v.hp,v.maxHp);
    case 10:return percentage(v.mp,v.maxMp);
    }
    throw Unsupported("Unreachable actor parameter");
}
}
