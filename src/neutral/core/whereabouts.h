#pragma once
// Where the party stands, for a saved game: the maps by their names, so that a
// module built again with its maps in another order still knows them.
#include <string>
#include <vector>

namespace seraph::neutral {
struct Whereabouts {
    struct Square {std::string map;int x=0,y=0,level=0;};
    std::string map;            // empty: nothing is known
    int x=0,y=0;
    unsigned facing=1;          // 0 up, 1 down, 2 left, 3 right
    std::vector<Square> behind; // the squares one can come back to, the last one first to come back to
    int level=0;                // of the map one stands on (core/map.h)
};
}
