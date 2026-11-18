#pragma once
#include "seraph.h"
#include <functional>
namespace seraph {
struct FieldActor;
// Borrow live field owners. Game queries require their actual provider; an
// absent learning/memory owner must never be interpreted as an empty result.
struct FieldPartyReferences {
    const FieldActor* player=nullptr;
    const int* map=nullptr;
    std::optional<std::array<std::int32_t,4>> game25348;
    const std::optional<std::array<std::int32_t,4>>* dungeon=nullptr;
    std::function<std::int32_t(const std::string&,int)> game;
    std::uint32_t diagnostics=0;
};
std::int32_t fieldPartyReference(FieldPartyReferences&,int parameter,int type,std::int32_t index);
// GameClass::IsLearnMagicGlobal (libjniproxy_c.c 143581): bit `magic` of the active side's
// 32-byte shared bank; ids above 255 are not learned. A negative id reads before the bank in
// the original and has no owner here.
bool fieldSharedMagicLearned(const std::array<std::uint8_t,32>& sideBank,int magic);
// Archived stop from before the query had an owner (0.1.246 and earlier).
inline constexpr char fieldSharedMagicLegacyPrefix[]="Live party reference requires GameClass::IsLearnMagicGlobal owner";
}
