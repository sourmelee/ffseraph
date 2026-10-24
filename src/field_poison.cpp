#include "field_poison.h"
#include <algorithm>
#include <cstring>
namespace seraph {
namespace {
bool eligible(const MemberStatusImage* member){return member&&(member->view().u32(0x120)&0xc1U)==1;}
std::int32_t word(std::uint32_t value){std::int32_t result;std::memcpy(&result,&value,4);return result;}
}
bool fieldPoisonDue(std::int32_t steps,std::uint8_t period,const FieldPartyMembers& party){
    if(steps<int(period)||steps!=(period?steps/period:0)*period)return false;
    if(!party.member)throw Unsupported("Walking Poison requires persistent party members");
    for(unsigned slot=0;slot<8;++slot)if(eligible(party.member(slot)))return true;
    return false;
}
unsigned damageFieldPoison(const FieldPartyMembers& party,std::uint8_t divisor,const std::function<void(int)>& reserveSound){
    if(!party.member)throw Unsupported("Walking Poison requires persistent party members");
    unsigned requests=0;
    for(unsigned slot=0;slot<8;++slot){
        auto* member=party.member(slot);if(!eligible(member))continue;
        if(!reserveSound)throw Unsupported("Walking Poison requires its sound reservation owner");
        reserveSound(12);++requests;
        auto v=member->view();const auto maximum=v.i32(0x1f0);
        const int damage=std::max(divisor?maximum/divisor:0,1);
        const auto remaining=word(v.u32(0x118)-std::uint32_t(damage));
        v.put32(0x118,std::min(std::max(remaining,1),maximum));
    }
    return requests;
}
}
