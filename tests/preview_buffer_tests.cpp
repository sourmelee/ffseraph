#include "preview_buffer.h"
#include <iostream>

namespace {
int checks=0,failures=0;
void check(bool ok,const char* label) {++checks;if(!ok) ++failures;std::cout<<(ok ? "PASS " : "FAIL ")<<label<<'\n';}
void fill(HDC dc,int w,int h,COLORREF color) {
    SetDCBrushColor(dc,color);RECT rect{0,0,w,h};
    if(!FillRect(dc,&rect,static_cast<HBRUSH>(GetStockObject(DC_BRUSH)))) throw std::runtime_error("Test fill failed");
}
struct Surface {
    HDC dc=nullptr;HBITMAP bitmap=nullptr;HGDIOBJ previous=nullptr;
    Surface() {
        dc=CreateCompatibleDC(nullptr);BITMAPINFO info{};
        info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);info.bmiHeader.biWidth=64;info.bmiHeader.biHeight=-64;
        info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;info.bmiHeader.biCompression=BI_RGB;void* pixels=nullptr;
        bitmap=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&pixels,nullptr,0);
        if(!dc || !bitmap) {if(bitmap) DeleteObject(bitmap);if(dc) DeleteDC(dc);throw std::runtime_error("Test surface unavailable");}
        previous=SelectObject(dc,bitmap);
    }
    ~Surface() {SelectObject(dc,previous);DeleteObject(bitmap);DeleteDC(dc);}
};
}
int main() {
    try {
        Surface target;const auto oldColor=RGB(180,30,60),background=RGB(0,0,255),sprite=RGB(255,255,255);
        fill(target.dc,64,64,oldColor);
        const auto resources=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
        {
            seraph::PreviewBuffer buffer;
            buffer.present(target.dc,32,24,[&](HDC frame,int w,int h) {
                fill(frame,w,h,background);
                check(GetPixel(target.dc,0,0)==oldColor,"visible destination keeps previous frame during background clear");
                SetPixelV(frame,10,10,sprite);
                check(GetPixel(target.dc,10,10)==oldColor,"visible destination excludes partially composed sprite/text frame");
            });
            check(GetPixel(target.dc,0,0)==background && GetPixel(target.dc,10,10)==sprite,"completed background and foreground presented together");
            bool threw=false;
            try {buffer.present(target.dc,32,24,[&](HDC frame,int w,int h) {fill(frame,w,h,oldColor);throw std::runtime_error("Injected draw failure");});}
            catch(const std::runtime_error&) {threw=true;}
            check(threw && GetPixel(target.dc,0,0)==background && GetPixel(target.dc,10,10)==sprite,"failed drawing preserves last displayed frame");
            bool drew=false;
            buffer.present(target.dc,0,24,[&](HDC,int,int){drew=true;});
            buffer.present(target.dc,32,0,[&](HDC,int,int){drew=true;});
            check(!drew,"minimized client areas skip drawing");
            auto solid=[&](HDC dc,int w,int h){fill(dc,w,h,oldColor);};
            buffer.present(target.dc,48,40,solid);
            check(GetPixel(target.dc,47,39)==oldColor && GetPixel(target.dc,10,10)==oldColor,"resizing presents a complete frame without stale foreground");
            IntersectClipRect(target.dc,0,0,8,8);
            buffer.present(target.dc,48,40,[&](HDC dc,int w,int h){fill(dc,w,h,sprite);});
            SelectClipRgn(target.dc,nullptr);
            check(GetPixel(target.dc,7,7)==sprite && GetPixel(target.dc,8,8)==oldColor,"presentation respects window paint clipping");
            const auto allocated=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
            for(int i=0;i<200;++i) buffer.present(target.dc,48,40,solid);
            check(GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS)==allocated,"repeated repainting reuses GDI resources");
            for(int i=0;i<200;++i) buffer.present(target.dc,i%2 ? 48 : 32,i%2 ? 40 : 24,solid);
            check(GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS)==allocated,"repeated resizing does not leak GDI resources");
            buffer.reset();buffer.reset();
            check(GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS)==resources,"buffer release returns GDI handles and is repeatable");
            buffer.present(target.dc,32,24,solid);
        }
        check(GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS)==resources,"buffer destruction releases the rebuilt surface");
    } catch(const std::exception& e) {++failures;std::cout<<"ERROR "<<e.what()<<'\n';}
    std::cout<<checks<<" Windows presentation checks, "<<failures<<" failures\n";return failures ? 1 : 0;
}
