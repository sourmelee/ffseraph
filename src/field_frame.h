#pragma once
#include "field_story_render.h"
#include <algorithm>
#include <cmath>

namespace seraph {
// SDL nearest sampling at 640x384 -> 400x240 visits these five pixels
// in every group of eight on both axes.
inline constexpr int compactSamples[]{0,2,3,5,7};
// The flat world map also has its own scripted zoom. A snapped 1x view
// can use the same visible crop as a town or dungeon.
inline int fieldViewZoom(int zoom){
    if(zoom<=0)throw Unsupported("World-map zoom must be positive");
    return std::max(1,int(std::lround(4096.0/zoom)));
}
// Reuse the preceding raster, including when switching map dimensions.
FieldStoryImage renderFieldFrame(const FieldStoryRuntime&,const Bytes&,FieldRenderArea,
                                 FieldStoryImage previous);
}
