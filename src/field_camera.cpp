#include "field_camera.h"
#include <algorithm>
#include <limits>

namespace seraph {
namespace {
int originalInt(std::int64_t value) {
    if(value<std::numeric_limits<int>::min() || value>std::numeric_limits<int>::max())
        throw Unsupported("Field camera signed arithmetic overflow");
    return int(value);
}
int floor4096(int value) {
    // Portable equivalent of ARM ASR#12 (C++17 negative right shifts vary by host).
    const auto v=std::int64_t(value);
    return int(v<0 ? -((-v+4095)/4096) : v/4096);
}
}
int fieldCameraPosition(int mapCells,int viewportPixels,int lookCenter,int lookOffset,
                        unsigned scrollFactor,bool clampEdges,bool followOffset) {
    if(mapCells<=0 || mapCells>32767 || viewportPixels<=0 || viewportPixels>16384 || scrollFactor>255)
        throw Unsupported("Field camera dimensions/factor outside supported integer viewport");
    // The original rounds the viewport to whole tiles BEFORE computing its range.
    const int spareCells=mapCells-viewportPixels/32;
    if(!scrollFactor) return spareCells*16; // Frozen layer centers, ignores target.
    const int target=originalInt(std::int64_t(lookCenter)+(followOffset?lookOffset:0));
    int position;
    if(!clampEdges) position=originalInt(std::int64_t(target)-viewportPixels/2);
    else if(spareCells<1) position=spareCells*16;
    else position=std::clamp(originalInt(std::int64_t(target)-viewportPixels/2),0,spareCells*32);
    // Original multiply is32-bit, then division by16 truncates toward zero.
    return originalInt(std::int64_t(position)*scrollFactor)/16;
}
void fieldScrollStep(FieldScrollLayer& state,const std::array<int,2>& base,
                     const std::array<int,2>& mapCells,bool shakeMap,const std::array<int,2>& shake) {
    auto next=state;next.previousBase=state.base;next.base=base;
    next.previousPresented=state.presented;
    const bool autoScroll=state.speed4096[0]!=0 || state.speed4096[1]!=0;
    for(unsigned i=0;i<2;++i) {
        if(mapCells[i]<=0 || mapCells[i]>32767) throw Unsupported("Invalid field scroll dimensions");
        if(autoScroll) {
            const auto period=originalInt(std::int64_t(mapCells[i])*32*4096);
            const auto sum=originalInt(std::int64_t(state.phase4096[i])+period+state.speed4096[i]);
            next.phase4096[i]=sum%period;
        }
        auto current=originalInt(std::int64_t(base[i])-(shakeMap?shake[i]:0));
        if(autoScroll) current=originalInt(std::int64_t(current)+floor4096(next.phase4096[i]))%(mapCells[i]*32);
        next.presented[i]=current;
    }
    state=next; // Invalid unsupported arithmetic cannot partially update a layer.
}
}
