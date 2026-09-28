#pragma once
#include "seraph.h"

namespace seraph {
// GetScrollPosX/Y, for the original integer logical viewport (normally640x384).
int fieldCameraPosition(int mapCells,int viewportPixels,int lookCenter,int lookOffset,
                        unsigned scrollFactor,bool clampEdges,bool followOffset);
struct FieldScrollLayer {
    std::array<int,2> base{},previousBase{},speed4096{},phase4096{},previousPresented{},presented{};
};
// MoveScroll for one layer; caller supplies GetScrollPosX/Y results. Pixel offsets
// remain signed; the original remainder is not a positive modulo operation.
void fieldScrollStep(FieldScrollLayer&,const std::array<int,2>& base,
                     const std::array<int,2>& mapCells,bool shakeMap,const std::array<int,2>& shake);
}
