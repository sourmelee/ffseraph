#pragma once
#include "menu_canvas.h"
#include <fstream>

namespace seraph {
// Matched capture sizes for the Windows and SDL frontend regression drivers.
inline constexpr std::array<PixelRect,3> desktopParityRegions{{{0,0,1280,720},{0,0,1280,960},{0,0,1280,1024}}};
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
