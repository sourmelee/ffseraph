#pragma once
#include "seraph.h"

namespace seraph {
class FieldActors;
struct FieldTileMap;
struct FieldService;
// Borrowed live owners. Camera selection is separate from control ownership.
// Only immediate oblique changes and map option0x200 are supported here;
// timed view changes and other map flags retain their original boundaries.
struct FieldViewServices {
    FieldActors* actors=nullptr;
    FieldTileMap* map=nullptr;
    int* lookActorSlot=nullptr;
    std::array<std::uint32_t,22>* selectionWork=nullptr;
    const Bytes* constants=nullptr;
    bool apply(const FieldService&) const;
};
}
