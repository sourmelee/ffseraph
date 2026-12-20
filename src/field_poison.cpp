#include "field_poison.h"
#include <algorithm>
#include <cstring>
namespace seraph {
namespace {
bool poisoned(const MemberStatusImage* member){return member&&(member->view().u32(0x120)&0xc1U)==1;}
bool grounded(const MemberStatusImage* member){return member&&(member->view().u32(0x120)&0x20c0U)==0;}
std::int32_t word(std::uint32_t value){std::int32_t result;std::memcpy(&result,&value,4);return result;}
using Eligible=bool(*)(const MemberStatusImage*);
bool anyEligible(const FieldPartyMembers& party,Eligible eligible,const char* missingParty){
    if(!party.member)throw Unsupported(missingParty);
    for(unsigned slot=0;slot<8;++slot)if(eligible(party.member(slot)))return true;
    return false;
}
unsigned damage(const FieldPartyMembers& party,std::uint8_t divisor,const std::function<void(int)>& reserveSound,
    Eligible eligible,unsigned hpOffset,const char* missingParty,const char* missingSound){
    if(!party.member)throw Unsupported(missingParty);
    unsigned requests=0;
    for(unsigned slot=0;slot<8;++slot){
        auto* member=party.member(slot);if(!eligible(member))continue;
        if(!reserveSound)throw Unsupported(missingSound);
        reserveSound(12);++requests;
        auto v=member->view();
        const int amount=std::max(divisor?v.i32(hpOffset)/divisor:0,1);
        const auto remaining=word(v.u32(0x118)-std::uint32_t(amount));
        v.put32(0x118,std::min(std::max<int>(remaining,1),v.i32(0x1f0)));
    }
    return requests;
}
}
bool fieldPoisonDue(std::int32_t steps,std::uint8_t period,const FieldPartyMembers& party){
    if(steps<int(period)||steps!=(period?steps/period:0)*period)return false;
    return anyEligible(party,poisoned,"Walking Poison requires persistent party members");
}
bool fieldFloorDamageDue(std::uint32_t actorFlags,std::uint32_t cellEffects,const FieldPartyMembers& party){
    return (actorFlags&0x40)&&(cellEffects&0x10)&&anyEligible(party,grounded,"Damage floors require persistent party members");
}
unsigned damageFieldPoison(const FieldPartyMembers& party,std::uint8_t divisor,const std::function<void(int)>& reserveSound){
    return damage(party,divisor,reserveSound,poisoned,0x1f0,"Walking Poison requires persistent party members",
        "Walking Poison requires its sound reservation owner");
}
unsigned damageFieldFloor(const FieldPartyMembers& party,std::uint8_t divisor,const std::function<void(int)>& reserveSound){
    return damage(party,divisor,reserveSound,grounded,0x118,"Damage floors require persistent party members",
        "Damage floors require their sound reservation owner");
}
}
