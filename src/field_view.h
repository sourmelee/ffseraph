#pragma once
#include "seraph.h"

namespace seraph {
class FieldActors;
struct FieldTileMap;
struct FieldService;
// Borrowed live owners. Camera selection is separate from control ownership.
// Immediate oblique, deferred minimap toggle and map options0x200/0x1000 are supported;
// timed view changes and other map flags retain their original boundaries.
struct FieldViewServices {
    FieldActors* actors=nullptr;
    FieldTileMap* map=nullptr;
    int* lookActorSlot=nullptr;
    std::array<std::uint32_t,22>* selectionWork=nullptr;
    const Bytes* constants=nullptr;
    int* currentMode=nullptr;
    int* nextMode=nullptr;
    bool apply(const FieldService&) const;
};
// MoveFarScroll: accumulate first-layer camera deltas, then original signed remainders.
void fieldFarScroll(std::array<int,12>&,int sequences,unsigned factor,
    const std::array<int,2>& mapCells,const std::array<int,2>& base,const std::array<int,2>& previousPresented);
}
