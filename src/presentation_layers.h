#pragma once
// Windows/GDI+ side of the presentation layers.
//
// Original compatibility: scene and UI share one logical GDI+ surface exactly
// as before (one integer transform for the complete game image). Screen-wide
// effects now cover the complete rendered surface, including Expanded View.
//
// Adaptive: the scene and the UI are composed by the portable software
// compositor (presentation_compose.h) into a physical frame. UI groups are
// rasterized by GDI+ at 1x in their original 640x384 design coordinates into a
// transparent logical layer (crisp pixel font and window skin), then enlarged
// by the UI scale. A screen-wide effect flushes the pending UI layer and fills
// the complete viewport, so the original draw order is preserved:
//   scene -> UI drawn before the effect -> effect -> UI drawn after it.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <gdiplus.h>
#include <array>
#include <memory>
#include <stdexcept>
#include "presentation.h"
#include "presentation_compose.h"
#include "preview_display.h"

namespace seraph {
inline std::uint32_t presentationArgb(const Gdiplus::Color& c){return std::uint32_t(c.GetValue());}
// Copy the composed physical frame to the target at 1:1 (exact, no resampling).
inline void presentFrame(Gdiplus::Graphics& target,const PresentationFrame& frame) {
    if(frame.bounds.empty())return;
    BITMAPINFO info{};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);info.bmiHeader.biWidth=frame.bounds.width;
    info.bmiHeader.biHeight=-frame.bounds.height;info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;info.bmiHeader.biCompression=BI_RGB;
    target.Flush(Gdiplus::FlushIntentionSync);
    const HDC dc=target.GetHDC();
    const int rows=SetDIBitsToDevice(dc,frame.bounds.x,frame.bounds.y,DWORD(frame.bounds.width),DWORD(frame.bounds.height),0,0,0,UINT(frame.bounds.height),
        frame.pixels.data(),&info,DIB_RGB_COLORS);
    target.ReleaseHDC(dc);
    if(rows!=frame.bounds.height)throw std::runtime_error("Cannot present the composed game frame");
}

class GameLayers {
public:
    // Persistent UI layer bitmaps; reallocated only when the canvas changes.
    struct Cache {
        std::array<std::unique_ptr<Gdiplus::Bitmap>,2> bitmap;
        std::array<std::unique_ptr<Gdiplus::Graphics>,2> graphics;
        std::array<bool,2> clean{false,false};
        unsigned allocations=0,flushes=0;
        void reset(){for(auto& g:graphics)g.reset();for(auto& b:bitmap)b.reset();clean={false,false};}
    };
    // Original compatibility (single logical surface already holding the scene).
    GameLayers(Gdiplus::Graphics& surface,const ExpandedViewport& area):surface_(&surface),area_(area) {}
    // Adaptive (physical frame already holding the composed scene).
    GameLayers(PresentationFrame& frame,const PresentationLayout& layout,Cache& cache):frame_(&frame),layout_(&layout),cache_(&cache) {}
    GameLayers(const GameLayers&)=delete;
    GameLayers& operator=(const GameLayers&)=delete;
    bool adaptive()const{return frame_!=nullptr;}
    // Begin a UI group in 640x384 design coordinates, anchored in the UI canvas.
    Gdiplus::Graphics& ui(UiFamily family,UiAnchor anchor) {
        anchor_=anchor;
        if(!adaptive()) {
            auto& g=*surface_;g.ResetTransform();g.TranslateTransform(float(-area_.x),float(-area_.y));
            g.SetClip(Gdiplus::Rect(0,0,presentationNativeWidth,presentationNativeHeight));return g;
        }
        const int index=family==UiFamily::panel?1:0;
        // Consecutive groups of one family accumulate in the same layer; only
        // switching family (or a screen-wide effect) composes it.
        if(current_!=index){if(current_>=0)flush();current_=index;prepare(index);}
        auto& g=*cache_->graphics[std::size_t(index)];cache_->clean[std::size_t(index)]=false;
        g.SetTextRenderingHint(Gdiplus::TextRenderingHintSingleBitPerPixelGridFit);
        g.SetCompositingMode(Gdiplus::CompositingModeSourceOver);
        g.ResetTransform();g.ResetClip();
        const auto o=space(index).offset(anchor);g.TranslateTransform(float(o[0]),float(o[1]));
        return g;
    }
    // Full-width band / complete canvas in the current group's design coordinates.
    PixelRect band(int y,int h)const{return adaptive()?space(current_<0?0:current_).band(anchor_,y,h):PixelRect{0,y,presentationNativeWidth,h};}
    PixelRect canvas()const{return adaptive()?space(current_<0?0:current_).canvas(anchor_):PixelRect{0,0,presentationNativeWidth,presentationNativeHeight};}
    // Screen-wide effect, preserving its place in the draw order.
    void fullscreen(const Gdiplus::Color& color) {
        if(!adaptive()) {
            auto& g=*surface_;g.ResetTransform();g.ResetClip();
            Gdiplus::SolidBrush brush(color);g.FillRectangle(&brush,0,0,area_.width,area_.height);
            g.TranslateTransform(float(-area_.x),float(-area_.y));g.SetClip(Gdiplus::Rect(0,0,presentationNativeWidth,presentationNativeHeight));
            ++fills_;return;
        }
        flush();composeFill(*frame_,layout_->effects,presentationArgb(color));++fills_;
    }
    void finish(){if(adaptive())flush();}
    unsigned fills()const{return fills_;}
    const UiSpace& space(int index)const{return index==1?layout_->panel:layout_->overlay;}
private:
    Gdiplus::Graphics* surface_=nullptr;ExpandedViewport area_{};
    PresentationFrame* frame_=nullptr;const PresentationLayout* layout_=nullptr;Cache* cache_=nullptr;
    int current_=-1;UiAnchor anchor_=UiAnchor::center;unsigned fills_=0;
    // Allocate (once per canvas size) and make sure the layer starts transparent.
    void prepare(int index) {
        const auto& s=space(index);auto& bitmap=cache_->bitmap[std::size_t(index)];auto& graphics=cache_->graphics[std::size_t(index)];
        if(!bitmap||int(bitmap->GetWidth())!=s.width||int(bitmap->GetHeight())!=s.height) {
            graphics.reset();bitmap=std::make_unique<Gdiplus::Bitmap>(s.width,s.height,PixelFormat32bppARGB);
            if(bitmap->GetLastStatus()!=Gdiplus::Ok)throw std::runtime_error("Cannot allocate the UI presentation layer");
            graphics=std::make_unique<Gdiplus::Graphics>(bitmap.get());cache_->clean[std::size_t(index)]=false;++cache_->allocations;
        }
        // A layer left dirty by an interrupted frame is cleared before reuse.
        if(!cache_->clean[std::size_t(index)]){auto& g=*graphics;g.ResetTransform();g.ResetClip();g.Clear(Gdiplus::Color(0,0,0,0));cache_->clean[std::size_t(index)]=true;}
    }
    void flush() {
        if(current_<0)return;
        const int index=current_;current_=-1;
        if(cache_->clean[std::size_t(index)])return;
        const auto& s=space(index);auto& bitmap=*cache_->bitmap[std::size_t(index)];auto& g=*cache_->graphics[std::size_t(index)];
        g.Flush(Gdiplus::FlushIntentionSync);
        Gdiplus::BitmapData data{};Gdiplus::Rect all(0,0,s.width,s.height);
        if(bitmap.LockBits(&all,Gdiplus::ImageLockModeRead,PixelFormat32bppARGB,&data)!=Gdiplus::Ok)throw std::runtime_error("Cannot read the UI presentation layer");
        composeLayer(*frame_,static_cast<const std::uint32_t*>(data.Scan0),data.Stride,s.width,s.height,s);
        bitmap.UnlockBits(&data);
        g.ResetTransform();g.ResetClip();g.Clear(Gdiplus::Color(0,0,0,0));
        cache_->clean[std::size_t(index)]=true;++cache_->flushes;
    }
};
}
