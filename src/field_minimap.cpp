#include "field_minimap.h"
#include "field_story.h"
#include "field_motor.h"
#include <algorithm>
#include <cstring>

namespace seraph {
namespace {
constexpr int cells=60, pixels=2*cells;
using A=FieldActor;
int distance(const FieldMiniMapView& view,unsigned axis,int value) {
    const int lo=view.start[axis],hi=view.end[axis];
    if(!view.wrap[axis])return value-std::max(lo,lo-hi);
    const int size=view.size[axis];
    const int pos=(size+value+(size+lo)/size*size-(size+lo))%size;
    return pos<=hi-lo?pos:pos-size;
}
struct Sections {int first,second,source;};
Sections sections(int start,int end,int size) {
    if(start<0)return {-start,end,start+size};
    const int second=end<size?0:end%size;
    return {end-start-second,second,start};
}
// Drawing into the transparent overlay preserves the original backing alpha.
void fill(ImagePixels& out,int x,int y,int w,int h,const std::array<unsigned,3>& rgb,unsigned alpha) {
    if(w<=0||h<=0||!alpha)return;
    for(int iy=std::max(0,y);iy<std::min(pixels,y+h);++iy)
        for(int ix=std::max(0,x);ix<std::min(pixels,x+w);++ix) {
            auto* dst=out.rgba.data()+(iy*pixels+ix)*4;
            const unsigned prior=dst[3]*(255-alpha), combined=alpha*255+prior;
            for(unsigned k=0;k<3;++k)dst[k]=std::uint8_t((rgb[k]*alpha*255+dst[k]*prior+combined/2)/combined);
            dst[3]=std::uint8_t((combined+127)/255);
        }
}
}
FieldMiniMapView fieldMiniMapView(const FieldMiniMapImage& image,int x,int y) {
    FieldMiniMapView out;
    out.size={image.width,image.height};out.wrap={image.wrapX,image.wrapY};
    const int center[]{x,y};
    for(unsigned i=0;i<2;++i) {
        const int range=std::min(cells,out.size[i]);
        if(!out.wrap[i]&&range<cells)out.end[i]=range;
        else {out.start[i]=center[i]-range/2;out.end[i]=center[i]+range/2;}
    }
    return out;
}
ImagePixels drawFieldMiniMap(const FieldMiniMapImage& image,const FieldMiniMapView& view,int percent,
    const std::vector<FieldMiniMapMark>& marks,const Bytes& constants) {
    const auto& texture=image.pixels;
    ImagePixels out{pixels,pixels,std::vector<std::uint8_t>(pixels*pixels*4)};
    const unsigned alpha=unsigned(std::clamp(percent,0,100)*255/100);
    const unsigned backingAlpha=unsigned(float(alpha)*0.7f);
    for(std::size_t i=3;i<out.rgba.size();i+=4)out.rgba[i]=std::uint8_t(backingAlpha);
    if(image.width<=0||image.height<=0||texture.width<image.width||texture.height<image.height)return out;
    // LoadMiniMap emits opaque palette cells and transparent holes. The
    // opacity over the black backing is identical for every opaque cell.
    const unsigned opaqueForeground=alpha*255,opaqueCombined=opaqueForeground+backingAlpha*(255-alpha);
    std::array<std::uint8_t,256> opaqueChannel{};
    if(opaqueCombined)for(unsigned i=0;i<opaqueChannel.size();++i)
        opaqueChannel[i]=std::uint8_t((i*opaqueForeground+opaqueCombined/2)/opaqueCombined);
    const auto opaqueAlpha=std::uint8_t((opaqueCombined+127)/255);
    const auto [left,right,u]=sections(view.start[0],view.end[0],image.width);
    const auto [top,bottom,v]=sections(view.start[1],view.end[1],image.height);
    const auto [x0,y0]=view.start;
    const auto [x1,y1]=view.end;
    const auto [wrapX,wrapY]=view.wrap;
    const bool showTopLeft=(x0>=0||wrapX)&&(y0>=0||wrapY);
    const bool showTopRight=x0<0&&y0<0?wrapY:x1<image.width||(wrapX&&(y0>=0||wrapY));
    const bool showBottomLeft=x0<0&&y0<0?wrapX:y1<image.height||(wrapY&&(x0>=0||wrapX));
    const bool showBottomRight=x1>=image.width ?
        (y1>=image.height?wrapX&&wrapY:y0<0?wrapX:true) : (x0>=0||y1<image.height||wrapY);
    const int ox=std::max(cells-image.width,0)/2,oy=std::max(cells-image.height,0)/2;
    const auto floor=[&](bool shown,int x,int y,int w,int h,int sx,int sy) {
        if(!shown||!alpha)return;
        for(int row=0;row<h;++row)for(int col=0;col<w;++col) {
            const int tx=sx+col,ty=sy+row;
            if(tx<0||tx>=texture.width||ty<0||ty>=texture.height)continue;
            const auto at=(std::size_t(ty)*texture.width+tx)*4;
            const auto* rgba=texture.rgba.data()+at;
            const int dx=ox+2*(x+col),dy=oy+2*(y+row);
            if(dx>=pixels||dy>=pixels||dx+2<=0||dy+2<=0)continue;
            std::array<std::uint8_t,4> dot;
            if(rgba[3]==255)dot={opaqueChannel[rgba[0]],opaqueChannel[rgba[1]],opaqueChannel[rgba[2]],opaqueAlpha};
            else{
                const unsigned ink=rgba[3]*alpha/255;
                if(!ink)continue;
                const unsigned foreground=ink*255,combined=foreground+backingAlpha*(255-ink);
                dot={std::uint8_t((rgba[0]*foreground+combined/2)/combined),
                     std::uint8_t((rgba[1]*foreground+combined/2)/combined),
                     std::uint8_t((rgba[2]*foreground+combined/2)/combined),
                     std::uint8_t((combined+127)/255)};
            }
            if(dx>=0&&dx+2<=pixels&&dy>=0&&dy+2<=pixels){
                auto* to=out.rgba.data()+(dy*pixels+dx)*4;
                std::memcpy(to,dot.data(),4);
                std::memcpy(to+4,dot.data(),4);
                std::memcpy(to+pixels*4,to,8);
                continue;
            }
            for(int j=std::max(0,dy);j<std::min(pixels,dy+2);++j)
                for(int i=std::max(0,dx);i<std::min(pixels,dx+2);++i)
                    std::copy(dot.begin(),dot.end(),out.rgba.data()+(j*pixels+i)*4);
        }
    };
    floor(showTopLeft,0,0,left,top,u,v);
    floor(showTopRight,left,0,right,top,0,v);
    floor(showBottomLeft,0,top,left,bottom,u,0);
    floor(showBottomRight,left,top,right,bottom,0,0);
    for(const auto& mark:marks) {
        const int x=distance(view,0,mark.x),y=distance(view,1,mark.y);
        if(x+mark.width<1||y+mark.height<1||x>=x1-x0||y>=y1-y0)continue;
        const int w=std::min(cells,image.width),h=std::min(cells,image.height);
        const int a=std::clamp(x-1,0,w),b=std::clamp(y-1,0,h);
        const int r=std::clamp(x+mark.width,0,w),s=std::clamp(y+mark.height,0,h);
        const auto c=0xbf+std::size_t(mark.color)*3;
        fill(out,ox+2*a,oy+2*b,2*(r-a),2*(s-b),
            {constants.u8(c),constants.u8(c+1),constants.u8(c+2)},alpha);
    }
    return out;
}
std::optional<ImagePixels> fieldMiniMapOverlay(const FieldStoryRuntime& s,const Bytes& constants) {
    const auto& image=s.resources.miniMap();
    if(!s.map.optionDc33||!image||s.fieldSceneReleased||s.battleOpeningStage||s.battleGame.current!=3||
       s.fieldMenu.active()||s.fieldShopOpen()||!s.actors||s.lookActorSlot<0)return {};
    const auto& look=s.actors->at(unsigned(s.lookActorSlot));
    const auto& player=s.actors->at(0);
    const auto view=fieldMiniMapView(*image,look[A::x],look[A::y]);
    std::vector<FieldMiniMapMark> marks;
    for(const auto& event:s.local) {
        const auto& header=event.header;
        if(!header[47]||!fieldEventAppears(event,s.banks))continue;
        if(header[7])marks.push_back({header[47],header[2],header[3],header[4],header[5]});
        else if(const auto slot=s.actors->find(event.id())){
            const auto cell=fieldActorDestination(s.actors->at(*slot),s.map,s.chipAttributes);
            marks.push_back({header[47],cell.x&255,cell.y&255,1,1});
        }
    }
    if(player[A::flags]&0x800) {
        if(s.modeWork.fieldFrames/8%4<3) {
            const int base=constants.u8(0x127);
            for(int i=0;i<5;++i) {
                if(!constants.u8(0x128+i)||!s.banks.flag(0,constants.u8(0x126)+i))continue;
                const auto slot=s.actors->find(base+i);
                if(!slot)continue;
                const auto& actor=s.actors->at(*slot);
                if((actor[A::flags]&0xc00)!=0xc00)continue;
                if(s.banks.flag(0,constants.u8(0x125))&&s.banks.variable(0,constants.u8(0x30))==base+i)continue;
                marks.push_back({constants.u8(0x12d+i),actor[A::x],actor[A::y],1,1});
            }
        }
        marks.push_back({1,player[A::x],player[A::y],1,1});
    }
    return drawFieldMiniMap(*image,view,s.work.miniMap[0],marks,constants);
}
}
