#pragma once
#include "battle_state.h"
#include <memory>

namespace seraph {
// Borrow persistent GameClass records; field actors are a separate owner.
struct FieldMemberReferences {
    std::function<const MemberStatusImage&(int)> member;
    std::function<std::array<int,8>()> party;
    std::function<const std::array<std::uint8_t,16>&()> sharedAbilities;
    unsigned diagnostics=0;
};
struct FieldItemReferences {
    std::function<const BattleItemImage&(int)> item;
    unsigned diagnostics=0;
};
std::int32_t fieldMemberReference(FieldMemberReferences&,int member,int type,std::int32_t index);
std::int32_t fieldItemReference(FieldItemReferences&,int item,int type,std::int32_t index);
}
