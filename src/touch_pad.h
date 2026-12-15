#pragma once
// On-screen pad for touch screens (phones; G7). Pure layout and hit testing in
// physical (screen) pixels, so every frontend and its tests share it. The
// frontend turns a touched control into the same actions a keyboard or
// controller gives; nothing here changes gameplay rules.
//
//   bottom-left:  D-pad (3 x 3 cells, the centre is a dead zone)
//   bottom-right: Confirm (A), Cancel (B) to its left, Menu above Confirm
//   top-right:    Pause
#include "presentation.h"
#include <algorithm>
#include <array>
#include <cstdlib>

namespace seraph {
enum class TouchControl {none,up,down,left,right,confirm,cancel,menu,pause};
struct TouchPadLayout {
    int cell=0;            // D-pad cell and button size, in screen pixels
    PixelRect dpad,confirm,cancel,menu,pause;
};
// Cells are a whole multiple of 4 screen pixels, about a seventh of the
// shorter screen side, never below 40 px (a comfortable thumb target).
inline TouchPadLayout touchPadLayout(int width,int height) {
    TouchPadLayout l;
    const int shorter=std::max(1,std::min(width,height));
    l.cell=std::max(40,shorter/7/4*4);
    const int margin=l.cell/2,c=l.cell;
    l.dpad={margin,height-margin-3*c,3*c,3*c};
    l.confirm={width-margin-c,height-margin-c-c/2,c,c};
    l.cancel={l.confirm.x-c-c/2,l.confirm.y+c/2,c,c};
    l.menu={l.confirm.x,l.confirm.y-c-c/2,c,c};
    l.pause={width-margin-c,margin,c,c*2/3};
    return l;
}
inline bool touchInside(const PixelRect& r,int x,int y) {
    return x>=r.x&&y>=r.y&&x<r.x+r.width&&y<r.y+r.height;
}
// The control under a touch point. On the D-pad the direction is the
// dominant axis from its centre, outside a central dead zone.
inline TouchControl touchHit(const TouchPadLayout& l,int x,int y) {
    if(touchInside(l.dpad,x,y)){
        const int dx=x-(l.dpad.x+l.dpad.width/2),dy=y-(l.dpad.y+l.dpad.height/2);
        if(std::abs(dx)<l.cell/2&&std::abs(dy)<l.cell/2)return TouchControl::none;
        if(std::abs(dx)>=std::abs(dy))return dx<0?TouchControl::left:TouchControl::right;
        return dy<0?TouchControl::up:TouchControl::down;
    }
    if(touchInside(l.confirm,x,y))return TouchControl::confirm;
    if(touchInside(l.cancel,x,y))return TouchControl::cancel;
    if(touchInside(l.menu,x,y))return TouchControl::menu;
    if(touchInside(l.pause,x,y))return TouchControl::pause;
    return TouchControl::none;
}
inline bool touchDirection(TouchControl c) {
    return c==TouchControl::up||c==TouchControl::down||c==TouchControl::left||c==TouchControl::right;
}
}
