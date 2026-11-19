#pragma once
#include "battle_state.h"

namespace seraph {
// Borrow the current side's eight slots and their persistent member records.
// A null member is an original empty/absent slot, not a newly created record.
struct FieldPartyMembers {
    std::function<std::array<int,8>()> ids;
    std::function<MemberStatusImage*(unsigned)> member;
    std::function<int()> controlPosition;
};
void fieldPartyCondition(const FieldPartyMembers&,unsigned flags,int character,std::uint32_t mask);
void fieldFullHeal(const FieldPartyMembers&,int character);
// Event ops 0x10 / 0x11 (SetMemberHp / SetMemberMp). flags bit0 every slot, bit1 absolute.
void fieldPartyVital(const FieldPartyMembers&,bool magicPoints,unsigned flags,int character,std::int32_t value);
struct FieldPartyTable {
    std::function<std::array<int,8>&()> slots;
    std::function<MemberStatusImage*(int)> member;
    std::function<void(int)> setControlMember;
    unsigned diagnostics=0;
};
void fieldPartyMember(FieldPartyTable&,unsigned flags,const std::array<std::int32_t,4>& operands);
// Original low-level setters. Unlike the event's PartyMemberAway wrapper,
// these never heal or clear status. Raw Swap resets the incoming rows to0;
// FormationFunc restores each member's row after the ordered four stores.
void fieldSetPartyMember(FieldPartyTable&,int slot,int character,int row);
// Event op 0x17: RemovePartyMember(0..7), SetPartyMember(i, chara s8, value) for i = 0..4, PartyMemberAway.
void fieldPartyLineup(FieldPartyTable&,const std::array<std::int32_t,10>& charaValuePairs);
void fieldSwapPartyMember(FieldPartyTable&,int first,int second);
}
