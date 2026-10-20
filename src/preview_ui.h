#pragma once
#include <gdiplus.h>
#include <algorithm>

// Shared desktop window skin. All dimensions are logical pixels; the caller
// applies the game's existing integer transform once to the complete scene.
namespace seraph {
inline void previewWindow(Gdiplus::Graphics& g,int x,int y,int w,int h) {
    using namespace Gdiplus;
    if(w<8 || h<8)return;
    const auto saved=g.Save();g.SetSmoothingMode(SmoothingModeNone);
    SolidBrush outline(Color(255,7,12,25)),silver(Color(255,189,205,223)),edge(Color(255,84,110,153));
    g.FillRectangle(&outline,x,y,w,h);g.FillRectangle(&silver,x+1,y+1,w-2,h-2);
    g.FillRectangle(&edge,x+2,y+2,w-4,h-4);g.FillRectangle(&outline,x+3,y+3,w-6,h-6);
    LinearGradientBrush body(Rect(x+4,y+4,w-8,h-8),Color(255,31,57,108),Color(255,12,24,58),LinearGradientModeVertical);
    g.FillRectangle(&body,x+4,y+4,w-8,h-8);g.Restore(saved);
}
inline void previewSelection(Gdiplus::Graphics& g,int x,int y,int w,int h) {
    using namespace Gdiplus;if(w<8 || h<8)return;
    const auto saved=g.Save();g.SetSmoothingMode(SmoothingModeNone);
    SolidBrush rim(Color(255,133,173,223));g.FillRectangle(&rim,x,y,w,h);
    LinearGradientBrush fill(Rect(x+1,y+1,w-2,h-2),Color(255,64,103,162),Color(255,35,66,122),LinearGradientModeVertical);
    g.FillRectangle(&fill,x+1,y+1,w-2,h-2);
    SolidBrush arrow(Color(255,255,232,169));Point p[]{{x+5,y+h/2-4},{x+10,y+h/2},{x+5,y+h/2+4}};g.FillPolygon(&arrow,p,3);
    g.Restore(saved);
}
inline void previewScroll(Gdiplus::Graphics& g,int x,int y,int height,int content,int offset,int viewport) {
    using namespace Gdiplus;if(height<8 || content<=viewport || viewport<1)return;
    SolidBrush rail(Color(255,7,16,38)),thumb(Color(255,161,187,219));g.FillRectangle(&rail,x,y,4,height);
    const int size=std::max(8,height*viewport/content),travel=height-size;
    const int top=std::clamp(offset,0,content-viewport)*travel/(content-viewport);
    g.FillRectangle(&thumb,x,y+top,4,size);
}
inline void previewContinue(Gdiplus::Graphics& g,int x,int y) {
    using namespace Gdiplus;SolidBrush ink(Color(255,255,232,169));Point p[]{{x-4,y-2},{x+4,y-2},{x,y+2}};g.FillPolygon(&ink,p,3);
}
}
