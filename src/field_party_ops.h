#pragma once
#include "battle_state.h"

namespace seraph {
// Borrow the current side's eight slots and their persistent member records.
// A null member is an original empty/absent slot, not a newly created record.
struct FieldPartyMembers {
    std::function<std::array<int,8>()> ids;
    std::function<MemberStatusImage*(unsigned)> member;
};
void fieldFullHeal(const FieldPartyMembers&,int character);
struct FieldPartyTable {
    std::function<std::array<int,8>&()> slots;
    std::function<MemberStatusImage*(int)> member;
    std::function<void(int)> setControlMember;
    unsigned diagnostics=0;
};
void fieldPartyMember(FieldPartyTable&,unsigned flags,const std::array<std::int32_t,4>& operands);
}
