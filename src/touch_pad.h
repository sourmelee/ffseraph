#pragma once
// On-screen pad for touch screens (phones; G7). Pure layout and hit testing in
// physical (screen) pixels, so every frontend and its tests share it. The
// frontend turns a touched control into the same actions a keyboard or
// controller gives; nothing here changes gameplay rules.
//
//   bottom-left:  D-pad (3 x 3 cells, the centre is a dead zone)
//   bottom-right: Confirm (A), Cancel (B) to its left, Menu above Confirm
//   top-left:     Pause (the minimap keeps the top-right corner)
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
// `game` is the game picture on screen. When the bars beside it are wide
// enough, the pad sits in them and never covers the game; otherwise it is
// laid over the screen corners.
inline TouchPadLayout touchPadLayout(int width,int height,const PixelRect& game={}) {
    TouchPadLayout l;
    const int shorter=std::max(1,std::min(width,height));
    l.cell=std::max(40,shorter/7/4*4);
    int c=l.cell,margin=c/2;
    const int side=game.width>0?std::min(game.x,width-game.x-game.width):0;
    if(side>0){
        // Side bars: shrink the cells (whole multiples of 4) until the D-pad fits a bar.
        // In bars the pad is smaller (about a ninth of the shorter side), but
        // never below that comfortable size: narrower bars put a full-size
        // pad over the picture instead (owner decision, 15 December).
        const int comfortable=std::max(40,shorter/9/4*4),fit=(side-16)/3/4*4;
        if(fit>=comfortable){c=l.cell=std::min(c,comfortable);margin=std::max(8,(side-3*c)/2);}
    }
    const bool bars=side>0&&3*c+2*margin<=side;
    l.dpad={margin,height-margin-3*c,3*c,3*c};
    if(bars){
        // Centred in each bar: D-pad left; A, B and Menu as a diamond right.
        const int right=width-side,centre=right+side/2;
        l.confirm={centre+c/4,height-margin-2*c,c,c};
        l.cancel={centre-c-c/4,height-margin-c,c,c};
        l.menu={centre-c-c/4,height-margin-3*c-c/4,c,c};
        if(l.menu.y+l.menu.height>l.confirm.y)l.menu.y=l.confirm.y-c-4;
        l.pause={(side-c)/2,margin,c,c*2/3};
        return l;
    }
    l.confirm={width-margin-c,height-margin-c-c/2,c,c};
    l.cancel={l.confirm.x-c-c/2,l.confirm.y+c/2,c,c};
    l.menu={l.confirm.x,l.confirm.y-c-c/2,c,c};
    l.pause={margin,margin,c,c*2/3};
    // Portrait: the game picture is at the top, so II joins the pad, above B.
    if(height>width)l.pause={l.cancel.x,l.dpad.y,c,c*2/3};
    return l;
}
// In a narrow landscape viewport the message can span both bottom corners.
// Keep the full-size targets together above it for both drawing and input.
inline TouchPadLayout aboveDialogue(TouchPadLayout pad,int top){
    const int shift=std::clamp(pad.dpad.y+pad.dpad.height+4-top,0,std::max(0,pad.dpad.y));
    if(!shift)return pad;
    pad.dpad.y-=shift;
    pad.confirm.y-=shift;
    pad.cancel.y-=shift;
    pad.menu.y-=shift;
    if(pad.pause.y+pad.pause.height>pad.dpad.y){
        pad.pause.y=0;
        if(pad.pause.height>pad.dpad.y)pad.pause.x=pad.dpad.x+pad.dpad.width+4;
    }
    return pad;
}
// The first screen row the pad uses.
inline int touchPadTop(const TouchPadLayout& l) {
    return std::min({l.dpad.y,l.confirm.y,l.cancel.y,l.menu.y,l.pause.y});
}
// True when the pad fits beside the game instead of over it.
inline bool touchPadBeside(const TouchPadLayout& l,const PixelRect& game) {
    return game.width>0&&l.dpad.x+l.dpad.width<=game.x&&l.confirm.x>=game.x+game.width&&l.cancel.x>=game.x+game.width;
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
