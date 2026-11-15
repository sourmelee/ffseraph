#pragma once
#include "field_party_ops.h"
namespace seraph {
inline constexpr const char* fieldDamageFloorLegacyBoundary="Live damage-floor effects are not integrated";
bool fieldPoisonDue(std::int32_t steps,std::uint8_t period,const FieldPartyMembers&);
bool fieldFloorDamageDue(std::uint32_t actorFlags,std::uint32_t cellEffects,const FieldPartyMembers&);
// Returns the number of original ReserveSE requests, preserving slot aliases.
unsigned damageFieldPoison(const FieldPartyMembers&,std::uint8_t divisor,const std::function<void(int)>& reserveSound);
// Floors use current HP and issue secondary sound reservations.
unsigned damageFieldFloor(const FieldPartyMembers&,std::uint8_t divisor,const std::function<void(int)>& reserveSound);
}
