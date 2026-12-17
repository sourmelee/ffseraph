#pragma once
// Portrait phone layout (docs/PRESENTATION_DEFAULTS.md, owner decisions of
// 15 December). Top to bottom: the game picture, flush with the top edge, at
// a whole scale that shows at least 540 scene pixels across; the UI band for
// dialogue, battle windows and the status strip; then the touch pad.
// Pure geometry in screen pixels, shared by frontends and tests.
#include "presentation.h"
#include <algorithm>

namespace seraph {
constexpr int portraitMinimumWidth=540; // scene pixels across, around the original camera
constexpr int portraitFieldBand=176;    // UI pixels kept under a free field for dialogue/status
struct PortraitLayout {
    int scale=1;
    PixelRect picture,band;
};
inline bool portraitScreen(int width,int height){return height>width;}
// `bottom` is the first screen row the pad uses (the screen height without a pad).
inline PortraitLayout portraitLayout(int width,int height,int bottom) {
    PortraitLayout p;
    p.scale=std::max(1,width/portraitMinimumWidth);
    p.picture={0,0,width,std::min(height,presentationNativeHeight*p.scale)};
    const int top=p.picture.y+p.picture.height;
    p.band={0,top,width,std::max(0,std::min(bottom,height)-top)};
    return p;
}
// A UI space of a fixed whole scale over `r` (no fit to the 640x384 design):
// the canvas is r's size in UI pixels, anchored at r's top-left.
inline UiSpace fixedUiSpace(const PixelRect& r,int scale) {
    UiSpace u;u.clip=r;u.adaptive=true;u.integer=true;u.integerScale=std::max(1,scale);u.scale=u.integerScale;
    u.width=std::max(1,r.width/u.integerScale);u.height=std::max(1,r.height/u.integerScale);
    u.originX=r.x+presentationFloorDiv(r.width-u.width*u.integerScale,2);u.originY=r.y;
    u.marginX=0;u.marginY=0;
    return u;
}
// Battle settings for the portrait picture: the picture's whole scale and a
// pan that keeps every fighter visible.
inline PresentationSettings portraitSettings(PresentationSettings s,int scale) {
    s.fieldZoom=FieldZoomMode::manual;s.fieldScale=scale;
    s.battleZoom=BattleZoomMode::manual;s.battleScale=scale;s.battleVisibilitySafe=true;
    return s;
}
}
