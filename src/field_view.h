#pragma once
#include "seraph.h"

namespace seraph {
class FieldActors;
struct FieldTileMap;
struct FieldService;
inline constexpr char fieldMapFlagsLegacyBoundary[]="Map flag selection requires unsupported field owners";
// Borrowed live owners. Camera selection is separate from control ownership.
// Map options control the overhead layer threshold, minimap and camera offsets.
struct FieldViewServices {
    FieldActors* actors=nullptr;
    FieldTileMap* map=nullptr;
    int* lookActorSlot=nullptr;
    std::array<std::uint32_t,22>* selectionWork=nullptr;
    const Bytes* constants=nullptr;
    int* currentMode=nullptr;
    int* nextMode=nullptr;
    bool retainLegacyOverheadBoundary=false;
    bool retainLegacyTimedOblique=false; // Archived failed-state validation only.
    bool legacyOverheadBoundaryEncountered=false;
    std::optional<FieldMapReferences>* mapReferences=nullptr;
    bool legacyMapFlags=false,legacyMapFlagsEncountered=false;
    std::optional<bool> legacyCameraClamp;
    void useLegacyMapFlags(bool);
    bool apply(const FieldService&);
};
// MoveFarScroll: accumulate first-layer camera deltas, then original signed remainders.
void fieldFarScroll(std::array<int,12>&,int sequences,unsigned factor,
    const std::array<int,2>& mapCells,const std::array<int,2>& base,const std::array<int,2>& previousPresented);
}
