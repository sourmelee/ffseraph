#pragma once
#include "field_party_ops.h"
namespace seraph {
bool fieldPoisonDue(std::int32_t steps,std::uint8_t period,const FieldPartyMembers&);
// Returns the number of original ReserveSE requests, preserving slot aliases.
unsigned damageFieldPoison(const FieldPartyMembers&,std::uint8_t divisor,const std::function<void(int)>& reserveSound);
}
