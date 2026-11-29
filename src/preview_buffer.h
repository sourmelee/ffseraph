#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <stdexcept>

namespace seraph {
// Windows presentation only. Build the complete frame in a reusable memory DC;
// the window never receives the intermediate clear/background/text drawing.
class PreviewBuffer {
public:
    PreviewBuffer()=default;
    PreviewBuffer(const PreviewBuffer&)=delete;
    PreviewBuffer& operator=(const PreviewBuffer&)=delete;
    ~PreviewBuffer() {reset();}
    int width() const {return width_;}
    int height() const {return height_;}
    void copyTo(HDC target) const {
        if(!dc_||!BitBlt(target,0,0,width_,height_,dc_,0,0,SRCCOPY))
            throw std::runtime_error("Cannot present completed preview frame");
    }
    void reset() noexcept {
        if(dc_) {
            SelectObject(dc_,original_);
            DeleteObject(bitmap_);
            DeleteDC(dc_);
        }
        dc_=nullptr;bitmap_=nullptr;original_=nullptr;width_=height_=0;
    }
    template<class Draw> void present(HDC target,int width,int height,Draw draw) {
        if(width<=0 || height<=0) return; // Minimized/empty client area.
        resize(target,width,height);
        // Restore selected objects, clipping and mapping even if drawing fails.
        struct SavedDC {
            HDC dc;int state;
            explicit SavedDC(HDC value):dc(value),state(SaveDC(value)) {
                if(!state) throw std::runtime_error("Cannot save preview drawing state");
            }
            ~SavedDC() {RestoreDC(dc,state);}
        };
        {
            SavedDC saved(dc_);
            draw(dc_,width,height);
        }
        // GDI+ Graphics instances in draw have been destroyed before presentation.
        copyTo(target);
    }
private:
    HDC dc_=nullptr;
    HBITMAP bitmap_=nullptr;
    HGDIOBJ original_=nullptr;
    int width_=0,height_=0;
    void resize(HDC target,int width,int height) {
        if(dc_ && width_==width && height_==height) return;
        // Allocate the replacement first so failure preserves the existing buffer.
        const auto nextDC=CreateCompatibleDC(target);
        if(!nextDC) throw std::runtime_error("Cannot create preview memory DC");
        const auto nextBitmap=CreateCompatibleBitmap(target,width,height);
        if(!nextBitmap) {DeleteDC(nextDC);throw std::runtime_error("Cannot create preview frame bitmap");}
        const auto nextOriginal=SelectObject(nextDC,nextBitmap);
        if(!nextOriginal || nextOriginal==HGDI_ERROR) {
            DeleteObject(nextBitmap);DeleteDC(nextDC);throw std::runtime_error("Cannot select preview frame bitmap");
        }
        reset();dc_=nextDC;bitmap_=nextBitmap;original_=nextOriginal;width_=width;height_=height;
    }
};

template<class Draw> bool paintPreview(HWND window,PreviewBuffer& buffer,Draw draw) {
    struct Paint {
        HWND window;PAINTSTRUCT state{};HDC dc;
        explicit Paint(HWND value):window(value),dc(BeginPaint(value,&state)) {}
        ~Paint() {EndPaint(window,&state);}
    } paint(window);
    RECT client{};
    if(!paint.dc || !GetClientRect(window,&client)) throw std::runtime_error("Cannot begin preview repaint");
    if(client.right<=client.left||client.bottom<=client.top)return false;
    buffer.present(paint.dc,client.right-client.left,client.bottom-client.top,draw);
    return true;
}
}
