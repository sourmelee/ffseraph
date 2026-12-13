// Windows/GDI+ presentation rendering contracts with synthetic images (no game
// data): integer-cover/fit/manual scene composition, exact pixel blocks, crop
// boundaries, black unused space, independent UI layers, screen-wide effect
// coverage, alpha and draw order, and original single-surface compatibility.
#define NOMINMAX
#include <windows.h>
#include <gdiplus.h>
#include "presentation_layers.h"
#include "preview_ui.h"
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

namespace {
int checks=0,failures=0;
void check(bool ok,const std::string& label) {++checks;if(!ok)++failures;std::cout<<(ok?"PASS ":"FAIL ")<<label<<'\n';}
using namespace seraph;
// Native 640x384 test pattern: every pixel unique (x, y, checker), opaque.
std::vector<std::uint32_t> pattern(int w,int h,int ox=0,int oy=0) {
    std::vector<std::uint32_t> p(std::size_t(w)*h);
    for(int y=0;y<h;++y)for(int x=0;x<w;++x){const int sx=x+ox,sy=y+oy;
        p[std::size_t(y)*w+x]=0xff000000U|std::uint32_t((sx*7)&255)<<16|std::uint32_t((sy*5)&255)<<8|std::uint32_t(((sx^sy)&1)?200:40)|std::uint32_t(((sx>>8)&1)<<0);}
    return p;
}
std::vector<std::uint32_t> read(Gdiplus::Bitmap& b) {
    std::vector<std::uint32_t> out(std::size_t(b.GetWidth())*b.GetHeight());Gdiplus::BitmapData data{};Gdiplus::Rect r(0,0,int(b.GetWidth()),int(b.GetHeight()));
    b.LockBits(&r,Gdiplus::ImageLockModeRead,PixelFormat32bppARGB,&data);
    for(UINT y=0;y<b.GetHeight();++y)memcpy(out.data()+std::size_t(y)*b.GetWidth(),static_cast<const std::uint8_t*>(data.Scan0)+std::size_t(y)*data.Stride,b.GetWidth()*4);
    b.UnlockBits(&data);return out;
}
// Compose the native pattern with `t` and present it through GDI at 1:1.
std::vector<std::uint32_t> composite(int w,int h,const SceneTransform& t,std::vector<std::uint32_t>& source,const PixelRect& area) {
    Gdiplus::Bitmap target(w,h,PixelFormat32bppARGB);Gdiplus::Graphics g(&target);g.Clear(Gdiplus::Color(255,90,90,90));
    g.TranslateTransform(3.25f,7.5f);g.ScaleTransform(1.5f,1.5f); // chrome transform must not matter
    PresentationFrame frame;frame.reset({0,0,w,h});
    composeScene(frame,source.data(),area.width,area.height,area,t);presentFrame(g,frame);
    return read(target);
}
bool exactMapping(const std::vector<std::uint32_t>& got,int w,int h,const SceneTransform& t,const std::vector<std::uint32_t>& source,const PixelRect& area,bool& blackOutside) {
    bool exact=true;blackOutside=true;
    for(int y=0;y<h;++y)for(int x=0;x<w;++x){
        const auto p=got[std::size_t(y)*w+x];
        const auto sc=t.toScene(x+0.5,y+0.5);const int sx=int(std::floor(sc[0])),sy=int(std::floor(sc[1]));
        const bool inside=t.clip.contains(x,y)&&sx>=area.x&&sy>=area.y&&sx<area.right()&&sy<area.bottom();
        if(!inside){if((p&0xffffffU)!=0)blackOutside=false;continue;}
        if(p!=source[std::size_t(sy-area.y)*area.width+(sx-area.x)])exact=false;
    }
    return exact;
}
void battleComposition() {
    auto source=pattern(640,384);const PixelRect area{0,0,640,384};
    struct Case {int w,h;BattleZoomMode mode;int scale;const char* name;};
    const Case cases[]{{640,384,BattleZoomMode::autoCover,1,"640x384 Auto Cover 1x"},{1280,720,BattleZoomMode::autoCover,2,"1280x720 Auto Cover 2x"},
        {1920,1080,BattleZoomMode::autoCover,3,"1920x1080 Auto Cover 3x"},{1280,960,BattleZoomMode::autoCover,3,"1280x960 Auto Cover 3x"},
        {1920,1080,BattleZoomMode::autoFit,2,"1920x1080 Auto Fit 2x"},{1920,1080,BattleZoomMode::manual,4,"1920x1080 Manual 4x"},
        {1920,1080,BattleZoomMode::manual,1,"1920x1080 Manual 1x"},{1919,1081,BattleZoomMode::autoCover,3,"1919x1081 Auto Cover 3x"},
        {3840,2160,BattleZoomMode::autoCover,6,"3840x2160 Auto Cover 6x"}};
    for(const auto& c:cases) {
        PresentationSettings s;s.battleZoom=c.mode;s.battleScale=c.scale;
        const auto t=battleSceneTransform({0,0,c.w,c.h},s);
        const auto got=composite(c.w,c.h,t,source,area);bool black=false;
        check(t.integerScale==c.scale&&exactMapping(got,c.w,c.h,t,source,area,black),std::string(c.name)+": every physical pixel is its exact source pixel (whole blocks, centred, cropped at the boundary)");
        check(black,std::string(c.name)+": unused space is black, no stretching");
    }
    // Crop boundary at 1920x1080 cover: rows 0..35 of the scaled field are hidden.
    PresentationSettings s;const auto t=battleSceneTransform({0,0,1920,1080},s);const auto got=composite(1920,1080,t,source,area);
    check(got[0]==source[std::size_t(12)*640+0] && got[std::size_t(1079)*1920+1919]==source[std::size_t(371)*640+639],"Cover crop: first visible native row 12, last 371");
    // Fractional: aspect preserved, nearest-neighbour samples only (no blending).
    s.battleZoom=BattleZoomMode::fractional;s.battleFraction=250;const auto f=battleSceneTransform({0,0,1920,1080},s);
    const auto fg=composite(1920,1080,f,source,area);bool sampled=true;
    for(int y=int(f.originY)+3;y<int(f.originY+384*2.5)-3;y+=11)for(int x=int(f.originX)+3;x<int(f.originX+640*2.5)-3;x+=13){
        const auto p=fg[std::size_t(y)*1920+x];bool found=false;
        const auto sc=f.toScene(x+0.5,y+0.5);
        for(int dy=-1;dy<=1&&!found;++dy)for(int dx=-1;dx<=1&&!found;++dx){const int sx=int(sc[0])+dx,sy=int(sc[1])+dy;
            if(sx>=0&&sy>=0&&sx<640&&sy<384&&source[std::size_t(sy)*640+sx]==p)found=true;}
        if(!found)sampled=false;
    }
    check(sampled,"Fractional 2.5x uses nearest-neighbour source pixels only");
}
void fieldComposition() {
    PresentationSettings s;
    for(const auto& size:{std::array<int,2>{1920,1080},std::array<int,2>{1280,960},std::array<int,2>{1919,1081}}) {
        const auto t=fieldSceneTransform({0,0,size[0],size[1]},s,true);
        auto source=pattern(t.logical.width,t.logical.height,t.logical.x,t.logical.y);
        const auto got=composite(size[0],size[1],t,source,t.logical);bool black=false;
        const bool exact=exactMapping(got,size[0],size[1],t,source,t.logical,black);
        check(exact&&black,"Expanded field "+std::to_string(size[0])+"x"+std::to_string(size[1])+": exact integer blocks, viewport fully covered by genuine logical pixels");
        bool covered=true;for(int y=0;y<size[1];y+=7)for(int x=0;x<size[0];x+=7)if((got[std::size_t(y)*size[0]+x]&0xffffffU)==0&&(source[0]&0xffffffU)!=0)covered=false;
        check(covered,"Expanded field "+std::to_string(size[0])+"x"+std::to_string(size[1])+": no black strips");
    }
}
void layers() {
    // Synthetic scene + UI groups + screen-wide effect between them.
    PresentationSettings s;const PixelRect client{0,0,1920,1080};
    const auto layout=computePresentationLayout(client,s,true);
    GameLayers::Cache cache;
    const auto run=[&](const PresentationLayout& l,auto&& draw){
        PresentationFrame frame;frame.reset(l.region);{GameLayers layers(frame,l,cache);draw(layers);layers.finish();}
        Gdiplus::Bitmap target(1920,1080,PixelFormat32bppARGB);Gdiplus::Graphics g(&target);g.Clear(Gdiplus::Color(255,0,0,0));presentFrame(g,frame);
        return read(target);
    };
    const auto p=run(layout,[&](GameLayers& l){
        Gdiplus::SolidBrush red(Gdiplus::Color(255,255,0,0)),blue(Gdiplus::Color(255,0,0,255));
        l.ui(UiFamily::overlay,UiAnchor::bottomRight).FillRectangle(&red,630,374,10,10); // before effect
        l.fullscreen(Gdiplus::Color(128,255,255,255));                                    // 50% white
        l.ui(UiFamily::overlay,UiAnchor::topLeft).FillRectangle(&blue,0,0,10,10);       // after effect
    });
    const auto at=[&](int x,int y){return p[std::size_t(y)*1920+x]&0xffffffU;};
    // Overlay at 1080p: 2x, canvas 960x540; bottom-right block offset (320,156).
    check(((at(1919,1079)>>16)&255)==255 && ((at(1919,1079)>>8)&255)==128 && (at(1919,1079)&255)==128 && at(1899,1059)==0x808080U,
        "UI drawn before the effect is tinted by it (order preserved); 10 UI px = 20 physical px");
    check(at(0,0)==0x0000ffU && at(19,19)==0x0000ffU && at(20,20)==0x808080U,"UI drawn after the effect is untouched");
    check(at(960,540)==0x808080U,"Effect alpha 128 is applied exactly once");
    // Consecutive groups of one family share the layer (party + enemy HUD).
    const auto two=run(layout,[&](GameLayers& l){Gdiplus::SolidBrush a(Gdiplus::Color(255,200,10,10)),b(Gdiplus::Color(255,10,10,200));
        l.ui(UiFamily::overlay,UiAnchor::bottomRight).FillRectangle(&a,168,275,472,109);
        l.ui(UiFamily::overlay,UiAnchor::bottomLeft).FillRectangle(&b,0,275,168,109);
        l.ui(UiFamily::panel,UiAnchor::center);});
    check((two[std::size_t(1079)*1920+1919]&0xffffffU)==0xc80a0aU && (two[std::size_t(1079)*1920]&0xffffffU)==0x0a0ac8U,"Consecutive UI groups of one family both survive");
    bool coverage=true;for(int y=0;y<1080;++y)for(int x=0;x<1920;++x){const auto c=at(x,y);if(c==0)coverage=false;}
    check(coverage,"Screen-wide effect covers every pixel of the 1920x1080 viewport");
    // Independent UI: same UI pixels with different battle zoom.
    std::vector<std::uint32_t> first;
    for(int zoom:{1,3,5}) {
        PresentationSettings z;z.battleZoom=BattleZoomMode::manual;z.battleScale=zoom;const auto lz=computePresentationLayout(client,z,true);
        const auto q=run(lz,[&](GameLayers& l){Gdiplus::SolidBrush ink(Gdiplus::Color(255,10,200,30));auto& u=l.ui(UiFamily::overlay,UiAnchor::bottomLeft);
            u.FillRectangle(&ink,0,275,168,109);previewWindow(u,4,280,160,100);});
        if(first.empty())first=q;else check(q==first,"UI layer identical at battle zoom "+std::to_string(zoom)+"x");
        if(zoom==1){bool block=true;for(int y=550;y<1080;y+=2)for(int x=0;x<336;x+=2){const auto v=q[std::size_t(y)*1920+x];
            if(q[std::size_t(y)*1920+x+1]!=v||q[std::size_t(y+1)*1920+x]!=v||q[std::size_t(y+1)*1920+x+1]!=v)block=false;}
            check(block,"UI pixels are exact 2x2 blocks at 1080p");}
    }
    check(cache.allocations==2,"UI layer bitmaps (overlay + panel) are allocated once and reused across frames ("+std::to_string(cache.allocations)+" allocations)");
    // 4:3 viewport on 16:9: effects confined to the viewport; pillarboxes stay black.
    PresentationSettings a;a.aspect=AspectPreset::standard4x3;const auto la=computePresentationLayout(client,a,true);
    const auto r=run(la,[&](GameLayers& l){l.fullscreen(Gdiplus::Color(255,255,255,255));});
    check((r[100]&0xffffffU)==0 && (r[std::size_t(500)*1920+239]&0xffffffU)==0 && (r[std::size_t(500)*1920+240]&0xffffffU)==0xffffffU && (r[std::size_t(500)*1920+1679]&0xffffffU)==0xffffffU && (r[std::size_t(500)*1920+1680]&0xffffffU)==0,
        "4:3 fade fills x 240..1679 exactly; pillarboxes untouched");
    // Panels clamp to the complete 640x384 block; overlays may be larger.
    PresentationSettings big;big.uiScalePercent=150;const auto lb=computePresentationLayout(client,big,true);
    const auto b=run(lb,[&](GameLayers& l){Gdiplus::SolidBrush ink(Gdiplus::Color(255,0,255,0));
        l.ui(UiFamily::panel,UiAnchor::center).FillRectangle(&ink,0,0,640,384);});
    check((b[std::size_t(156)*1920+320]&0xffffffU)==0x00ff00U && (b[std::size_t(155)*1920+320]&0xffffffU)==0 && (b[std::size_t(923)*1920+1599]&0xffffffU)==0x00ff00U,
        "150% UI: a full 640x384 panel stays completely visible (2x at 1080p)");
}
void windowColorRendering() {
    const auto saved=windowColors;
    const auto paint=[&](WindowPreset preset){
        windowColors.preset=preset;
        Gdiplus::Bitmap image(72,72,PixelFormat32bppARGB);
        {Gdiplus::Graphics g(&image);previewWindow(g,0,0,72,72);}
        return read(image);
    };
    windowColors.custom={0xff0000,0x00ff00,0x0000ff,0xffffff};
    const auto custom=paint(WindowPreset::custom);
    const auto pixel=[&](const auto& image,int x,int y){return image[y*72+x]&0xffffffU;};
    check(windowGradientColor(windowColors.custom,0,0,8)==0xff0000&&
        windowGradientColor(windowColors.custom,8,0,8)==0x00ff00&&
        windowGradientColor(windowColors.custom,0,8,8)==0x0000ff&&
        windowGradientColor(windowColors.custom,8,8,8)==0xffffff&&
        windowGradientColor(windowColors.custom,4,4,8)==0x808080,"Bilinear gradient preserves four independent RGB corners and the center");
    check(windowChannel(pixel(custom,8,8),0)>220&&windowChannel(pixel(custom,63,8),1)>220&&
        windowChannel(pixel(custom,8,63),2)>220&&pixel(custom,63,63)>0xd0d0d0,
        "Shared window skin renders the four gradient corners in the correct orientation");
    const auto android=paint(WindowPreset::android),mobile=paint(WindowPreset::mobile),seraph=paint(WindowPreset::seraph);
    check(pixel(android,36,36)<pixel(android,36,8)&&pixel(android,36,36)<pixel(android,36,63),
        "Android window uses the original darker midpoint");
    check(pixel(mobile,36,4)==0x3838a0&&pixel(mobile,36,11)==0x3838a0&&
        pixel(mobile,36,12)!=0x3838a0&&pixel(mobile,36,67)==0x101058,
        "Mobile window uses the original eight color bands");
    check(pixel(seraph,1,1)==pixel(custom,1,1)&&pixel(seraph,36,36)!=pixel(mobile,36,36),
        "Changing window colors preserves the frame and changes the body");
    windowColors=saved;
}
void original() {
    // Compatibility: a fade on the expanded logical surface covers all of it.
    const ExpandedViewport area{-160,-78,960,540};
    Gdiplus::Bitmap image(area.width,area.height,PixelFormat32bppARGB);Gdiplus::Graphics g(&image);g.Clear(Gdiplus::Color(255,0,0,0));
    {GameLayers l(g,area);Gdiplus::SolidBrush red(Gdiplus::Color(255,255,0,0));
     l.ui(UiFamily::overlay,UiAnchor::bottomRight).FillRectangle(&red,-100,-100,2000,2000); // clipped to the 640x384 UI area
     l.fullscreen(Gdiplus::Color(255,0,255,0));l.finish();}
    const auto p=read(image);
    check((p[0]&0xffffffU)==0x00ff00U && (p[p.size()-1]&0xffffffU)==0x00ff00U,"Original mode: Expanded View fades cover the complete expanded image");
    Gdiplus::Bitmap image2(area.width,area.height,PixelFormat32bppARGB);Gdiplus::Graphics g2(&image2);g2.Clear(Gdiplus::Color(255,0,0,0));
    {GameLayers l(g2,area);Gdiplus::SolidBrush red(Gdiplus::Color(255,255,0,0));l.ui(UiFamily::overlay,UiAnchor::bottomRight).FillRectangle(&red,-100,-100,2000,2000);}
    const auto q=read(image2);
    check((q[0]&0xffffffU)==0 && (q[std::size_t(78)*960+160]&0xffffffU)==0xff0000U && (q[std::size_t(78+383)*960+160+639]&0xffffffU)==0xff0000U && (q[std::size_t(78+384)*960+160]&0xffffffU)==0,
        "Original mode: UI stays in the centred 640x384 area");
}
}
int main() {
    Gdiplus::GdiplusStartupInput input;ULONG_PTR token=0;
    if(Gdiplus::GdiplusStartup(&token,&input,nullptr)!=Gdiplus::Ok){std::cout<<"GDI+ unavailable\n";return 1;}
    battleComposition();fieldComposition();layers();original();windowColorRendering();
    Gdiplus::GdiplusShutdown(token);
    std::cout<<checks-failures<<'/'<<checks<<" presentation rendering checks passed\n";
    return failures?1:0;
}
