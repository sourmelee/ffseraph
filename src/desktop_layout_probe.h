#pragma once
#include "menu_canvas.h"
#include <fstream>

namespace seraph {
// Matched capture sizes for the Windows and SDL frontend regression drivers.
// 640x480: R36S-class handhelds. 960x544: PS Vita.
inline constexpr std::array<PixelRect,5> desktopParityRegions{{{0,0,1280,720},{0,0,1280,960},{0,0,1280,1024},{0,0,640,480},{0,0,960,544}}};
inline void writeDesktopLayoutProbe(std::ostream& out,const PresentationLayout& l,bool battle,
    unsigned frame,int map){
    const auto put=[&](PixelRect r){out<<' '<<r.x<<' '<<r.y<<' '<<r.width<<' '<<r.height;};
    const auto& s=battle?l.battle:l.field;
    out<<frame<<' '<<map;
    put(l.viewport);put(s.clip);put(s.logical);
    out<<' '<<s.scale<<' '<<s.originX<<' '<<s.originY;
    for(const auto& u:{l.overlay,l.panel})
        out<<' '<<u.scale<<' '<<u.originX<<' '<<u.originY<<' '<<u.width<<' '<<u.height<<' '<<u.clippedTop<<' '<<u.clippedBottom;
    put(menuPanelBounds(&l.panel));out<<'\n';
}
}
