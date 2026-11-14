#pragma once
#include "image_assets.h"
#include <array>
#include <vector>

namespace seraph {
class FieldStoryRuntime;
struct FieldMiniMapImage;
struct FieldMiniMapView {
    std::array<int,2> start{},end{},size{};
    std::array<bool,2> wrap{};
};
struct FieldMiniMapMark {int color,x,y,width,height;};
FieldMiniMapView fieldMiniMapView(const FieldMiniMapImage&,int x,int y);
ImagePixels drawFieldMiniMap(const FieldMiniMapImage&,const FieldMiniMapView&,int opacity,
    const std::vector<FieldMiniMapMark>&,const Bytes& fieldConstants);
std::optional<ImagePixels> fieldMiniMapOverlay(const FieldStoryRuntime&,const Bytes& fieldConstants);
}
