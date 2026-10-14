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
}
