#include "preview_buffer.h"
#include "preview_scale.h"
#include "preview_display.h"
#include "preview_clock.h"
#include "preview_ui.h"
#include <cstdint>
#include <vector>
#include <iostream>

namespace {
int checks=0,failures=0;
void check(bool ok,const char* label) {++checks;if(!ok) ++failures;std::cout<<(ok ? "PASS " : "FAIL ")<<label<<'\n';}
void framePacing() {
    using namespace std::chrono;
    using seraph::PreviewFrameClock;
    const PreviewFrameClock::Clock::time_point start{};
    const auto period=PreviewFrameClock::period;
    PreviewFrameClock clock(start);
    check(!clock.due(start)&&clock.due(start+period+milliseconds(1))&&
        clock.deadline()==start+2*period,"Desktop frame clock corrects ordinary wake-up jitter");
    const auto overrun=start+seconds(2);
    check(clock.due(overrun)&&!clock.due(overrun)&&clock.deadline()==overrun+period,
        "Desktop frame clock resumes after an overrun with one frame");

    unsigned frames=0;
    const auto began=PreviewFrameClock::Clock::now();
    seraph::runPreviewLoop([&]{if(++frames==60)PostQuitMessage(0);});
    const auto elapsed=duration<double>(PreviewFrameClock::Clock::now()-began).count();
    std::cout<<"Desktop timer probe: "<<frames<<" frames in "<<elapsed<<" s ("<<frames/elapsed<<" Hz)\n";
    check(frames==60&&elapsed>=1.95&&elapsed<4,"Windows pump delivers the scheduled frames and receives quit");
}
void fill(HDC dc,int w,int h,COLORREF color) {
    SetDCBrushColor(dc,color);RECT rect{0,0,w,h};
    if(!FillRect(dc,&rect,static_cast<HBRUSH>(GetStockObject(DC_BRUSH)))) throw std::runtime_error("Test fill failed");
}
struct Surface {
    HDC dc=nullptr;HBITMAP bitmap=nullptr;HGDIOBJ previous=nullptr;
    std::uint32_t* pixels=nullptr;
    Surface(int width=64,int height=64) {
        dc=CreateCompatibleDC(nullptr);BITMAPINFO info{};
        info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);info.bmiHeader.biWidth=width;info.bmiHeader.biHeight=-height;
        info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;info.bmiHeader.biCompression=BI_RGB;void* bits=nullptr;
        bitmap=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&bits,nullptr,0);pixels=static_cast<std::uint32_t*>(bits);
        if(!dc || !bitmap) {if(bitmap) DeleteObject(bitmap);if(dc) DeleteDC(dc);throw std::runtime_error("Test surface unavailable");}
        previous=SelectObject(dc,bitmap);
    }
    ~Surface() {SelectObject(dc,previous);DeleteObject(bitmap);DeleteDC(dc);}
};
void integerPixels() {
    Gdiplus::GdiplusStartupInput startup;ULONG_PTR token=0;
    if(Gdiplus::GdiplusStartup(&token,&startup,nullptr)!=Gdiplus::Ok)throw std::runtime_error("Test GDI+ unavailable");
    struct Shutdown {ULONG_PTR token;~Shutdown(){Gdiplus::GdiplusShutdown(token);}} shutdown{token};
    {
        seraph::PreviewDisplay display;display.debug=false;
        const auto v=display.viewport(1919,1081,736);const auto a=seraph::expandedPreviewArea(v,true);
        check(v.scale==2 && a.width==959 && a.height==540,"Expanded odd-size window keeps fixed-view scale with subpixel strips black");
        HWND window=CreateWindowW(L"STATIC",L"Display contract",WS_OVERLAPPEDWINDOW,100,100,960,736,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
        if(!window)throw std::runtime_error("Test window unavailable");
        RECT before{},after{};GetWindowRect(window,&before);const auto style=GetWindowLongPtrW(window,GWL_STYLE);
        display.key(window,VK_F11);check(display.fullscreen && !display.debug && !(GetWindowLongPtrW(window,GWL_STYLE)&WS_CAPTION),"Fullscreen removes frame independently of debug visibility");
        display.key(window,VK_F9);check(display.debug && display.fullscreen,"Debug toggle leaves fullscreen active");
        display.key(window,VK_F11);GetWindowRect(window,&after);
        check(EqualRect(&before,&after) && GetWindowLongPtrW(window,GWL_STYLE)==style,"Leaving fullscreen restores original window frame and bounds");
        DestroyWindow(window);
    }
    {
        Surface a(640,384),b(640,384);
        const auto draw=[&](Surface& surface,Gdiplus::Color background){Gdiplus::Graphics g(surface.dc);g.Clear(background);seraph::previewWindow(g,110,276,420,100);seraph::previewSelection(g,120,294,396,32);g.Flush(Gdiplus::FlushIntentionSync);};
        draw(a,Gdiplus::Color(255,255,0,255));draw(b,Gdiplus::Color(255,0,255,0));
        bool opaque=true;for(int y=276;y<376;++y)for(int x=110;x<530;++x)if((a.pixels[y*640+x]&0xffffffU)!=(b.pixels[y*640+x]&0xffffffU))opaque=false;
        check(opaque,"framed windows and selections remain opaque over different game backgrounds");
        check((a.pixels[275*640+110]&0xffffffU)==0xff00ffU && (b.pixels[275*640+110]&0xffffffU)==0x00ff00U,"shared skin stays inside its window rectangle");
    }
    constexpr std::uint32_t colors[]{0xffff0000U,0xff00ff00U,0xff0000ffU,0xffffffffU};
    std::vector<std::uint32_t> pixels(640*384);
    for(int y=0;y<384;++y)for(int x=0;x<640;++x)pixels[y*640+x]=colors[(x&1)+2*(y&1)];
    Gdiplus::Bitmap image(640,384,640*4,PixelFormat32bppARGB,reinterpret_cast<BYTE*>(pixels.data()));
    const int sizes[][4]={{960,736,736,1},{1280,1000,736,2},{2000,1500,736,3},{1919,1080,736,2},{640,491,736,1},{960,704,704,1},{1280,940,704,2},{639,490,736,1}};
    for(const auto& size:sizes) {
        const int width=size[0],height=size[1];const auto v=seraph::integerPreviewViewport(width,height,size[2]);
        check(v.scale==size[3],"whole-number scale selected at default, resized, odd and native-size windows");
        Surface target(width,height);
        {
            Gdiplus::Graphics g(target.dc);g.Clear(Gdiplus::Color(255,12,18,27));
            // Simulate the preexisting chrome transform. The game must reset it.
            g.TranslateTransform(3.25f,7.5f);g.ScaleTransform(1.5f,1.5f);
            seraph::integerPreviewTransform(g,v);g.DrawImage(&image,Gdiplus::Rect(0,0,640,384),0,0,640,384,Gdiplus::UnitPixel);
            g.Flush(Gdiplus::FlushIntentionSync);
        }
        bool exact=true;
        for(int y=0;y<height && exact;++y)for(int x=0;x<width;++x) {
            std::uint32_t wanted=0x0c121bU;
            if(x>=v.left && x<v.left+v.width && y>=v.top && y<v.top+v.height && x>=v.x && x<v.x+640*v.scale && y>=v.y && y<v.y+384*v.scale)
                wanted=colors[(((x-v.x)/v.scale)&1)+2*(((y-v.y)/v.scale)&1)]&0xffffffU;
            if((target.pixels[y*width+x]&0xffffffU)!=wanted){exact=false;break;}
        }
        check(exact,"every game pixel forms an exact 1x/2x/3x block; borders stay clear without interpolation");
        if(width>=640)check(v.x>=v.left && v.y>=v.top && v.x+640*v.scale<=v.left+v.width && v.y+384*v.scale<=v.top+v.height,"full native raster fits inside the reserved game area");
    }
}
}
int main() {
    try {
        check(AreDpiAwarenessContextsEqual(GetThreadDpiAwarenessContext(),DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2),"embedded per-monitor V2 awareness prevents Windows bitmap stretching");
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
        integerPixels();
        framePacing();
    } catch(const std::exception& e) {++failures;std::cout<<"ERROR "<<e.what()<<'\n';}
    std::cout<<checks<<" Windows presentation checks, "<<failures<<" failures\n";return failures ? 1 : 0;
}
