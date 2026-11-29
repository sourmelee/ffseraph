#pragma once
#include "presentation.h"

namespace seraph {
// Map menu layout geometry into the available viewport. Fonts and sprites
// stay at the UI scale, so only their positions and containing boxes move.
struct MenuCanvas {
    PixelRect source{0,0,presentationNativeWidth,presentationNativeHeight};
    PixelRect target=source;

    double x(double value) const {return target.x+(value-source.x)*target.width/source.width;}
    double y(double value) const {return target.y+(value-source.y)*target.height/source.height;}
    PixelRect rect(int left,int top,int width,int height) const {
        const int x0=int(std::lround(x(left))),y0=int(std::lround(y(top)));
        return {x0,y0,int(std::lround(x(left+width)))-x0,int(std::lround(y(top+height)))-y0};
    }
    std::array<double,2> toSource(double px,double py) const {
        return {source.x+(px-target.x)*source.width/target.width,
            source.y+(py-target.y)*source.height/target.height};
    }
};

inline PixelRect menuPanelBounds(const UiSpace* panel) {
    if(!panel||!panel->adaptive)return {0,0,presentationNativeWidth,presentationNativeHeight};
    auto r=panel->canvas(UiAnchor::center);
    r.x+=panel->marginX;r.y+=panel->marginY;
    r.width-=2*panel->marginX;r.height-=2*panel->marginY;
    return r;
}
}
