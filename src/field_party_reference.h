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
}
