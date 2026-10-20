#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <gdiplus.h>
#include <algorithm>
#include <cmath>

namespace seraph {
struct PreviewViewport {
    int left,top,width,height,x,y,scale;
};
// The desktop chrome has a 960-wide layout; the game's 640x384 raster is
// independently fitted in its (0,48,960,576) area using whole device pixels.
inline PreviewViewport integerPreviewViewport(int width,int height,int canvasHeight) {
    const double ui=std::min(double(std::max(width,0))/960,double(std::max(height,0))/canvasHeight);
    const int left=int(std::lround((width-960*ui)/2)),top=int(std::lround((height-canvasHeight*ui)/2+48*ui));
    const int w=int(std::floor(960*ui+0.000001)),h=int(std::floor(576*ui+0.000001));
    const int scale=std::max(1,std::min(w/640,h/384));
    return {left,top,w,h,left+(w-640*scale)/2,top+(h-384*scale)/2,scale};
}
inline void integerPreviewTransform(Gdiplus::Graphics& g,const PreviewViewport& v) {
    g.ResetTransform();g.SetClip(Gdiplus::Rect(v.left,v.top,v.width,v.height));
    g.TranslateTransform(float(v.x),float(v.y));g.ScaleTransform(float(v.scale),float(v.scale));
    g.SetClip(Gdiplus::Rect(0,0,640,384),Gdiplus::CombineModeIntersect);
    g.SetInterpolationMode(Gdiplus::InterpolationModeNearestNeighbor);
    g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
}
inline void minimumPreviewTrack(HWND window,MINMAXINFO& info,int canvasHeight) {
    // Allow the complete native raster at 1x; never shrink it fractionally.
    RECT rect{0,0,640,(canvasHeight*2+2)/3};
    const auto dpi=GetDpiForWindow(window);
    AdjustWindowRectExForDpi(&rect,DWORD(GetWindowLongPtrW(window,GWL_STYLE)),FALSE,DWORD(GetWindowLongPtrW(window,GWL_EXSTYLE)),dpi?dpi:96);
    info.ptMinTrackSize={rect.right-rect.left,rect.bottom-rect.top};
}
inline void resizePreviewForDpi(HWND window,const RECT& rect) {
    SetWindowPos(window,nullptr,rect.left,rect.top,rect.right-rect.left,rect.bottom-rect.top,SWP_NOZORDER|SWP_NOACTIVATE);
}
}
