#pragma once
// A module's map in the form the shared field walks (docs/MODULES.md, rule 1):
// the field's own map in memory, built from the module's file instead of from
// a map of Final Fantasy Dimensions. Walls become a layer of the field's own
// kind: a square's mark its effect (1 blocked, 2 open whatever the sides say),
// the sides it leaves open the pass bits of its chip. So the field's own rule
// of passing (CheckMovePass, src/field_walk.h) decides every step.
#include "../field_walk.h"
#include "core/map.h"
#include <array>
#include <vector>

namespace seraph::neutral {
// The field loads two sheets of tiles a map. A module's map may name more;
// until the field can hold them such a map is refused here by name.
inline constexpr unsigned fieldSheetLimit=2;
struct FieldMap {
    FieldTileMap map;
    // What each chip lets pass. A module's tiles say nothing of walls (all
    // free); the first sixteen of the first list are the chips of the walls'
    // own layer, the number of each the sides it leaves open.
    std::array<std::vector<FieldChip>,2> chips;
};
// Throws std::runtime_error with a sentence when the field cannot hold the map.
FieldMap fieldMap(const ModuleMap&);
// Whether a figure on x, y of the layer the figures walk on may step in
// `direction` (0 up, 1 down, 2 left, 3 right), by the field's own rule.
bool mayStep(const FieldMap&,int x,int y,unsigned direction);
}
