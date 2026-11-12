#pragma once
// Portable software compositor for the Adaptive presentation. Pixels are
// 32-bit 0xAARRGGBB words (the little-endian memory order of GDI+ 32bppARGB
// and of the BGRA-swapped scene rasters). Sampling is explicit nearest
// neighbour at pixel centres, so integer scales produce exact s x s blocks
// and the result does not depend on a GDI+ implementation's resampler.
#include "presentation.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

namespace seraph {
struct PresentationFrame {
    PixelRect bounds;                 // physical rectangle covered by `pixels`
    std::vector<std::uint32_t> pixels;// opaque 0xffRRGGBB, row-major
    void reset(const PixelRect& r,std::uint32_t color=0xff000000U) {
        bounds=r;pixels.assign(std::size_t(std::max(0,r.width))*std::size_t(std::max(0,r.height)),color);
    }
    std::uint32_t at(int x,int y)const{return pixels[std::size_t(y-bounds.y)*bounds.width+std::size_t(x-bounds.x)];}
};
namespace compose_detail {
// Source-over with straight alpha, rounded like GDI+ (dst' = src*a + dst*(1-a)).
inline std::uint32_t blend(std::uint32_t dst,std::uint32_t src) {
    const std::uint32_t a=src>>24;
    if(a==255)return src|0xff000000U;
    if(a==0)return dst;
    const std::uint32_t ia=255-a;
    const auto ch=[&](int shift){return ((((src>>shift)&255U)*a+((dst>>shift)&255U)*ia+127U)/255U)<<shift;};
    return 0xff000000U|ch(16)|ch(8)|ch(0);
}
}
// Composite `source` (srcWidth x srcHeight words, scene rectangle `area`) with
// transform `t` into `frame`, clipped to t.clip. Opaque copy.
inline void composeScene(PresentationFrame& frame,const std::uint32_t* source,int srcWidth,int srcHeight,const PixelRect& area,const SceneTransform& t) {
    const auto clip=intersectRect(intersectRect(frame.bounds,t.clip),
        PixelRect{int(std::floor(t.physicalX(area.x))),int(std::floor(t.physicalY(area.y))),
                  int(std::ceil(t.physicalX(area.right())))-int(std::floor(t.physicalX(area.x))),
                  int(std::ceil(t.physicalY(area.bottom())))-int(std::floor(t.physicalY(area.y)))});
    if(clip.empty()||srcWidth<=0||srcHeight<=0)return;
    // Column map once per call: physical x -> source column (or -1).
    std::vector<int> columns(std::size_t(clip.width));
    for(int x=clip.x;x<clip.right();++x){
        const int sx=int(std::floor((x+0.5-t.originX)/t.scale))-area.x;
        columns[std::size_t(x-clip.x)]=sx>=0&&sx<srcWidth?sx:-1;
    }
    for(int y=clip.y;y<clip.bottom();++y) {
        const int sy=int(std::floor((y+0.5-t.originY)/t.scale))-area.y;
        if(sy<0||sy>=srcHeight)continue;
        const std::uint32_t* row=source+std::size_t(sy)*srcWidth;
        std::uint32_t* out=frame.pixels.data()+std::size_t(y-frame.bounds.y)*frame.bounds.width+std::size_t(clip.x-frame.bounds.x);
        for(int i=0;i<clip.width;++i){const int sx=columns[std::size_t(i)];if(sx>=0)out[i]=row[sx]|0xff000000U;}
    }
}
// Composite a transparent logical UI layer (straight alpha) with its UI space.
inline void composeLayer(PresentationFrame& frame,const std::uint32_t* layer,int stride,int width,int height,const UiSpace& u) {
    const auto c=u.physicalCanvas();
    const auto clip=intersectRect(intersectRect(frame.bounds,u.clip),
        PixelRect{int(std::floor(c[0])),int(std::floor(c[1])),int(std::ceil(c[0]+c[2]))-int(std::floor(c[0])),int(std::ceil(c[1]+c[3]))-int(std::floor(c[1]))});
    if(clip.empty())return;
    std::vector<int> columns(std::size_t(clip.width));
    for(int x=clip.x;x<clip.right();++x){const int sx=int(std::floor((x+0.5-u.originX)/u.scale));columns[std::size_t(x-clip.x)]=sx>=0&&sx<width?sx:-1;}
    int lastRow=-2;bool rowEmpty=true;
    for(int y=clip.y;y<clip.bottom();++y) {
        const int sy=int(std::floor((y+0.5-u.originY)/u.scale));
        if(sy<0||sy>=height)continue;
        const std::uint32_t* row=reinterpret_cast<const std::uint32_t*>(reinterpret_cast<const std::uint8_t*>(layer)+std::size_t(sy)*stride);
        if(sy!=lastRow){lastRow=sy;rowEmpty=true;for(int x=0;x<width;++x)if(row[x]>>24){rowEmpty=false;break;}}
        if(rowEmpty)continue;
        std::uint32_t* out=frame.pixels.data()+std::size_t(y-frame.bounds.y)*frame.bounds.width+std::size_t(clip.x-frame.bounds.x);
        for(int i=0;i<clip.width;++i){const int sx=columns[std::size_t(i)];if(sx>=0){const auto p=row[sx];if(p>>24)out[i]=compose_detail::blend(out[i],p);}}
    }
}
// Screen-wide effect or unused-space fill (straight-alpha colour).
inline void composeFill(PresentationFrame& frame,const PixelRect& r,std::uint32_t argb) {
    const auto clip=intersectRect(frame.bounds,r);if(clip.empty()||(argb>>24)==0)return;
    for(int y=clip.y;y<clip.bottom();++y){
        std::uint32_t* out=frame.pixels.data()+std::size_t(y-frame.bounds.y)*frame.bounds.width+std::size_t(clip.x-frame.bounds.x);
        if((argb>>24)==255)std::fill(out,out+clip.width,argb);
        else for(int i=0;i<clip.width;++i)out[i]=compose_detail::blend(out[i],argb);
    }
}
}
