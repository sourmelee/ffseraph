#include "field_story_render.h"
#include "field_frame.h"
#include "tile_palette.h"
#include "artwork_overlay.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace seraph {
FieldPerspective fieldPerspective(double height,int oblique,int zoom4096,unsigned fogAngle,double viewScale) {
    constexpr double radians=0.017453292519943295;
    const double distance=192/std::tan(22.5*radians);
    const double angle=(90-0.75*oblique)*radians,sine=std::sin(angle),cosine=std::cos(angle);
    const double scale=viewScale*4096/zoom4096;
    const int fogSin=int(std::sin(float(fogAngle)*0.017453292f)*4096);
    const double farDepth=distance+256*scale*cosine+height*sine;
    return {distance,sine,cosine,scale,height,farDepth,distance+(192*fogSin>>12)};
}
std::array<double,3> FieldPerspective::project(double x,double y,double z)const {
    const double depth=distance-cosine*scale*(y-192)+sine*(scale*z+height);
    const double k=distance/depth;
    return {320+(x-320)*scale*k,192+(sine*scale*(y-192)+cosine*(z*scale+height))*k,depth};
}
std::array<double,3> FieldPerspective::groundAt(double x,double y)const {
    const double q=(y-192)/distance;
    const double relativeY=(q*(distance+sine*height)-cosine*height)/(sine+q*cosine);
    const double depth=distance-cosine*relativeY+sine*height;
    return {320+(x-320)*depth/(distance*scale),192+relativeY/scale,depth};
}
namespace {
using A=FieldActor;
constexpr std::uint32_t terrainFlags[]{0,1,2,8,4,64,128,16,32,1280,256,512,0,0,1024,0,2048,4096,8192};
int floorTile(int n) {return n>=0?n/32:-int((-std::int64_t(n)+31)/32);}
int repeat(int n,int period) {const int r=n%period;return r<0?r+period:r;}
void mixPixel(std::uint8_t* dst,const std::uint8_t* src,const PaletteColor& color,std::uint32_t tint,
              unsigned opacity,std::uint32_t fog=0,unsigned fogWeight=0) {
    const unsigned alpha=unsigned(std::clamp(float(src[3])*color.multiply[3],0.0f,255.0f))*(tint&255U)*opacity/65025;
    if(!alpha)return;
    for(unsigned k=0;k<3;++k) {
        const auto base=unsigned(std::clamp(float(src[k])*color.multiply[k]+255*color.add[k],0.0f,255.0f))*
            ((tint>>(24-8*k))&255U)/255;
        const auto ink=(base*(255-fogWeight)+((fog>>(24-8*k))&255U)*fogWeight+127)/255;
        dst[k]=std::uint8_t((ink*alpha+dst[k]*(255-alpha)+127)/255);
    }
}
bool identityColor(const PaletteColor& color) {
    return color.multiply==std::array<float,4>{1,1,1,1} && color.add[0]==0 && color.add[1]==0 && color.add[2]==0;
}
// mixPixel for an identity palette colour, in integers only. Every step is
// the same arithmetic as mixPixel once multiply is 1 and add is 0, so the
// result is byte-identical; alpha 0 leaves dst unchanged and alpha 255
// stores the ink, exactly as the general blend rounds them.
inline void mixPlainPixel(std::uint8_t* dst,const std::uint8_t* src,std::uint32_t tint,unsigned opacity,
                          std::uint32_t fog=0,unsigned fogWeight=0) {
    const unsigned alpha=unsigned(src[3])*(tint&255U)*opacity/65025;
    if(!alpha) return;
    for(unsigned k=0;k<3;++k) {
        const unsigned base=unsigned(src[k])*((tint>>(24-8*k))&255U)/255;
        const unsigned ink=(base*(255-fogWeight)+((fog>>(24-8*k))&255U)*fogWeight+127)/255;
        dst[k]=std::uint8_t(alpha==255?ink:(ink*alpha+dst[k]*(255-alpha)+127)/255);
    }
}
// mixPlainPixel with a white tint, full opacity and no fog: alpha is the
// source alpha and the ink is the source colour.
inline void blendOver(std::uint8_t* out,const std::uint8_t* pixel) {
    const unsigned alpha=pixel[3];
    if(alpha==255){out[0]=pixel[0];out[1]=pixel[1];out[2]=pixel[2];}
    else if(alpha)for(unsigned k=0;k<3;++k)out[k]=std::uint8_t((pixel[k]*alpha+out[k]*(255-alpha)+127)/255);
}
// blendOver for a run of n unflipped pixels. Four pixels that are all
// transparent are skipped and four that are all opaque copy their colour
// while keeping the destination alpha, as blendOver does per pixel.
inline void blendRow(std::uint8_t* out,const std::uint8_t* in,int n) {
    static constexpr std::uint8_t alphaBytes[8]{0,0,0,255,0,0,0,255};
    std::uint64_t alphas;std::memcpy(&alphas,alphaBytes,8);
    int i=0;
    for(;i+4<=n;i+=4,in+=16,out+=16) {
        std::uint64_t a,b;std::memcpy(&a,in,8);std::memcpy(&b,in+8,8);
        const std::uint64_t ma=a&alphas,mb=b&alphas;
        if((ma|mb)==0) continue;
        if(ma==alphas&&mb==alphas) {
            std::uint64_t c,d;std::memcpy(&c,out,8);std::memcpy(&d,out+8,8);
            c=(a&~alphas)|(c&alphas);d=(b&~alphas)|(d&alphas);
            std::memcpy(out,&c,8);std::memcpy(out+8,&d,8);
            continue;
        }
        for(int k=0;k<4;++k) blendOver(out+k*4,in+k*4);
    }
    for(;i<n;++i,in+=4,out+=4) blendOver(out,in);
}
inline void mixAnyPixel(bool plain,std::uint8_t* dst,const std::uint8_t* src,const PaletteColor& color,
                        std::uint32_t tint,unsigned opacity,std::uint32_t fog=0,unsigned fogWeight=0) {
    if(plain) mixPlainPixel(dst,src,tint,opacity,fog,fogWeight);
    else mixPixel(dst,src,color,tint,opacity,fog,fogWeight);
}
std::array<int,2> spriteSample(int u,int v,int w,int h,int flip) {
    if(flip<4)return {(flip&1)?w-1-u:u,(flip&2)?h-1-v:v};
    switch(flip) {
    case 4:return {w-1-v,u};
    case 5:return {v,u};
    case 6:return {w-1-v,h-1-u};
    default:return {v,h-1-u};
    }
}
void blit(ImagePixels& dst,const ImagePixels& src,int sx,int sy,int w,int h,int x,int y,
          int flip,const PaletteColor& color,std::uint32_t tint=0xffffffffU,unsigned opacity=255,
          bool clampTexture=false,double waterline=INFINITY,bool opaque=false,const TilePalette* palette=nullptr) {
    if(src.width==0 || src.height==0) return; // Original absent texture draws nothing.
    const bool outside=sx<0||sy<0||sx>src.width-w||sy>src.height-h;
    if(flip<0||flip>7)flip=0; // DrawImageEx uses identity geometry outside its eight cases.
    if(w<0||h<0||(outside&&!clampTexture))
        throw Unsupported("Live field presentation rectangle "+std::to_string(sx)+","+std::to_string(sy)
            +" "+std::to_string(w)+"x"+std::to_string(h)+" exceeds texture "+std::to_string(src.width)+"x"
            +std::to_string(src.height)+" (flip "+std::to_string(flip)+")");
    const int destWidth=flip&4?h:w,destHeight=flip&4?w:h;
    const int left=std::max(0,-x),right=std::min(destWidth,dst.width-x);
    const int top=std::max(0,-y),bottom=std::min(destHeight,dst.height-y);
    if(left>=right || top>=bottom)return;
    if(palette&&!outside&&flip==0&&tint==0xffffffffU&&opacity==255&&y+bottom<=waterline){
        for(int j=top;j<bottom;++j){
            const auto* row=src.rgba.data()+(std::size_t(sy+j)*src.width+sx+left)*4;
            auto* out=dst.rgba.data()+(std::size_t(y+j)*dst.width+x+left)*4;
            for(int i=left;i<right;++i,out+=4,row+=4)palette->blend(out,row);
        }
        return;
    }
    // Ordinary map tiles need no palette arithmetic. Preserve the general
    // blend below for fades/tints, and copy opaque pixels without float work.
    if(flip<4 && !outside && tint==0xffffffffU && opacity==255 && y+bottom<=waterline &&
       color.multiply==std::array<float,4>{1,1,1,1} &&
       color.add[0]==0 && color.add[1]==0 && color.add[2]==0){
        for(int j=top;j<bottom;++j){
            const auto* row=src.rgba.data()+(std::size_t(sy+((flip&2)?h-1-j:j))*src.width+sx)*4;
            auto* out=dst.rgba.data()+(std::size_t(y+j)*dst.width+x+left)*4;
            if(opaque&&!(flip&1)){
                std::memcpy(out,row+left*4,std::size_t(right-left)*4);
                continue;
            }
            if(flip&1) for(int i=left;i<right;++i,out+=4) blendOver(out,row+(w-1-i)*4);
            else blendRow(out,row+left*4,right-left);
        }
        return;
    }
    // The original animation quad uses physical texture UVs and
    // GL_CLAMP_TO_EDGE. The destination still covers the full frame.
    const bool plain=identityColor(color);
    for(int j=top;j<bottom;++j) {
        const unsigned rowOpacity=y+j+0.5>=waterline?opacity/2:opacity;
        auto* out=dst.rgba.data()+(std::size_t(y+j)*dst.width+x)*4;
        for(int i=left;i<right;++i) {
            const auto sample=spriteSample(i,j,w,h,flip);
            const auto row=std::clamp(sy+sample[1],0,src.height-1);
            const auto col=std::clamp(sx+sample[0],0,src.width-1);
            const auto at=(std::size_t(row)*src.width+col)*4;
            mixAnyPixel(plain,out+std::size_t(i)*4,src.rgba.data()+at,color,tint,rowOpacity);
        }
    }
}
const ImagePixels* texture(const FieldStoryRuntime& s,int slot) {
    if(slot>=44 && slot<108) {const auto& v=s.resources.characters().at(std::size_t(slot-44));return v.asset?&artworkPixels(*v.asset):nullptr;}
    if(slot>=108 && slot<110) {const auto& v=s.resources.chips().at(std::size_t(slot-108));return v?&artworkPixels(*v):nullptr;}
    if(slot>=111 && slot<127) {const auto& v=s.resources.resourceImages().at(std::size_t(slot-111));return v.asset?&artworkPixels(*v.asset):nullptr;}
    throw Unsupported("Live field animation has an unsupported texture owner");
}
struct FieldBillboard {double x=0,y=0,scaleX=1,scaleY=1;};
bool animation(ImagePixels& dst,const FieldStoryRuntime& s,const FieldAnimationBinding& b,int x,int y,unsigned opacity=255,
               const FieldBillboard* billboard=nullptr,double waterline=INFINITY) {
    if(!b.data || opacity==0) return false;
    if(b.clock.sequence<0 || std::size_t(b.clock.sequence)>=b.data->sequences.size())
        return false; // Original MtxAnmData::Draw rejects an out-of-range sequence.
    const auto& sequence=b.data->sequences.at(std::size_t(b.clock.sequence));
    const auto& key=sequence.keys.at(animationKeyAt(sequence,b.clock.tick()));
    bool drawn=false;
    for(const auto& part:key.parts) if(part.sprite>=0) {
        if(std::size_t(part.sprite)>=b.data->frames.size()) continue; // MtxAnm's invalid sprite guard.
        const auto& rect=b.data->frames.at(std::size_t(part.sprite));
        if(rect.texture>=b.textures.size()) throw Unsupported("Field draw sprite "+std::to_string(part.sprite)+" texture "+std::to_string(rect.texture)+" outside "+std::to_string(b.textures.size())+" bindings");
        const auto slot=b.textures.at(rect.texture);const auto* image=texture(s,slot);if(!image) continue;
        try {
            const auto& color=s.resources.palette.controllers.texture(slot).color;
            if(!billboard && part.rotation==0) {
                blit(dst,*image,int(rect.x),int(rect.y),int(rect.width),int(rect.height),x+part.x,y+part.y,part.flip,
                    color,part.color,opacity,true,waterline);
                drawn|=rect.width>0 && rect.height>0;
            } else {
                if(!rect.width||!rect.height||!image->width||!image->height)continue;
                const int flip=part.flip>=0&&part.flip<=7?part.flip:0;
                const FieldBillboard placement=billboard?*billboard:FieldBillboard{double(x),double(y)};
                const double sxScale=placement.scaleX,syScale=placement.scaleY;
                const double anchorX=placement.x+part.x*sxScale,anchorY=placement.y+part.y*syScale;
                const int destWidth=flip&4?rect.height:rect.width,destHeight=flip&4?rect.width:rect.height;
                // MtxAnmData::Draw translates by the part offset, then rotates around its origin.
                const float angle=float(part.rotation)*0.017453292f;
                const double cosine=std::cos(angle),sine=std::sin(angle);
                const double ax=destWidth*cosine,bx=-destHeight*sine;
                const double ay=destWidth*sine,by=destHeight*cosine;
                const auto minPixel=[](double origin,double scale,double a,double b,int limit){
                    return int(std::clamp(std::ceil(origin+(std::min(0.0,a)+std::min(0.0,b))*scale-0.5),0.0,double(limit)));
                };
                const auto maxPixel=[](double origin,double scale,double a,double b,int limit){
                    return int(std::clamp(std::ceil(origin+(std::max(0.0,a)+std::max(0.0,b))*scale-0.5),0.0,double(limit)));
                };
                const int x0=minPixel(anchorX,sxScale,ax,bx,dst.width),x1=maxPixel(anchorX,sxScale,ax,bx,dst.width);
                const int y0=minPixel(anchorY,syScale,ay,by,dst.height),y1=maxPixel(anchorY,syScale,ay,by,dst.height);
                const bool plain=identityColor(color);
                const auto mix=[&](int i,int j,int u,int v) {
                    const auto sample=spriteSample(u,v,rect.width,rect.height,flip);
                    const int sx=std::clamp(int(rect.x)+sample[0],0,image->width-1);
                    const int sy=std::clamp(int(rect.y)+sample[1],0,image->height-1);
                    mixAnyPixel(plain,dst.rgba.data()+(std::size_t(j)*dst.width+i)*4,
                                image->rgba.data()+(std::size_t(sy)*image->width+sx)*4,
                                color,part.color,j+0.5>=waterline?opacity/2:opacity);
                };
                if(cosine==1.0 && sine==0.0 && x0<x1) {
                    // Unrotated (scaled billboards, background copies): u
                    // depends only on the column and v only on the row, so
                    // compute each once. Same expressions, same samples.
                    std::vector<int> columns(std::size_t(x1-x0));
                    for(int i=x0;i<x1;++i) {
                        const double u=(i+0.5-anchorX)/sxScale;
                        columns[std::size_t(i-x0)]=u<0||u>=destWidth?-1:int(u);
                    }
                    if(flip<4) {
                        // spriteSample mirrors u by column and v by row:
                        // resolve the clamped texel column once as well.
                        for(auto& u:columns) if(u>=0)
                            u=std::clamp(int(rect.x)+((flip&1)?int(rect.width)-1-u:u),0,image->width-1);
                        const bool simple=plain && part.color==0xffffffffU;
                        // Background animation stretches a tile by just one
                        // pixel. Resolve contiguous runs once for all its rows.
                        struct Run{int start,source,count;};
                        std::vector<Run> runs;
                        if(simple&&opacity==255&&flip==0&&x1-x0>=32&&y1-y0>=4){
                            for(int i=x0;i<x1;++i){
                                const int u=columns[std::size_t(i-x0)];
                                if(u<0)continue;
                                if(!runs.empty()&&runs.back().start+runs.back().count==i&&
                                   runs.back().source+runs.back().count==u)++runs.back().count;
                                else runs.push_back({i,u,1});
                            }
                        }
                        for(int j=y0;j<y1;++j) {
                            const double v=(j+0.5-anchorY)/syScale;
                            if(v<0||v>=destHeight)continue;
                            const int texelRow=std::clamp(int(rect.y)+((flip&2)?int(rect.height)-1-int(v):int(v)),0,image->height-1);
                            const auto* row=image->rgba.data()+std::size_t(texelRow)*image->width*4;
                            auto* out=dst.rgba.data()+std::size_t(j)*dst.width*4;
                            const unsigned rowOpacity=j+0.5>=waterline?opacity/2:opacity;
                            if(!runs.empty()&&rowOpacity==255){
                                for(const auto& run:runs)blendRow(out+run.start*4,row+run.source*4,run.count);
                            }else if(simple && rowOpacity==255) {
                                for(int i=x0;i<x1;++i) if(const int u=columns[std::size_t(i-x0)];u>=0)
                                    blendOver(out+std::size_t(i)*4,row+std::size_t(u)*4);
                            } else for(int i=x0;i<x1;++i) if(const int u=columns[std::size_t(i-x0)];u>=0)
                                mixAnyPixel(plain,out+std::size_t(i)*4,row+std::size_t(u)*4,color,part.color,rowOpacity);
                        }
                    } else for(int j=y0;j<y1;++j) {
                        const double v=(j+0.5-anchorY)/syScale;
                        if(v<0||v>=destHeight)continue;
                        for(int i=x0;i<x1;++i) if(const int u=columns[std::size_t(i-x0)];u>=0) mix(i,j,u,int(v));
                    }
                } else for(int j=y0;j<y1;++j)for(int i=x0;i<x1;++i) {
                    const double dx=(i+0.5-anchorX)/sxScale,dy=(j+0.5-anchorY)/syScale;
                    const double u=cosine*dx+sine*dy,v=-sine*dx+cosine*dy;
                    if(u<0||v<0||u>=destWidth||v>=destHeight)continue;
                    mix(i,j,int(u),int(v));
                }
                drawn|=x0<x1&&y0<y1;
            }
        } catch(const Unsupported& error) {
            throw Unsupported("Animation sprite "+std::to_string(part.sprite)+" slot "+std::to_string(slot)+": "+error.what());
        }
    }
    return drawn;
}
std::uint32_t terrain(const FieldStoryRuntime& s,const A& a) {
    const int l=a[A::layer],x=a[A::x],y=a[A::y];unsigned tile=0,flags=0;
    if(l>=0 && std::size_t(l)<s.map.layers.size() && x>=0 && y>=0 && x<s.map.start.width && y<s.map.start.height) {
        const auto& plane=s.map.layers[std::size_t(l)];const auto at=std::size_t(y)*s.map.start.width+x;
        if(plane.enabled) tile=plane.tiles.at(at);
        if(!plane.effects.empty()) {const auto id=plane.effects.at(at);if(id>=std::size(terrainFlags)) throw Unsupported("Field drawing terrain effect outside original table");flags=terrainFlags[id];}
    }
    if(flags) return flags;
    return s.chipAttributes.at(tile>>8).empty()?0:s.chipAttributes.at(tile>>8).at(tile&255).b;
}
bool shaken(const FieldStoryRuntime& s,unsigned slot) {
    return (s.work.shake[2]&2)!=0 || (std::uint32_t(s.work.shake[13+slot/32])&(1U<<(slot%32)))!=0;
}
void actor(FieldStoryImage& out,const FieldStoryRuntime& s,const Bytes& c,unsigned slot,unsigned cellFlags,FieldRenderArea area,
           const FieldPerspective* camera) {
    const auto& a=s.actors->at(slot);if(a[A::image]<0) return;
    // DrawChara (libjniproxy_c.c 110217) subtracts the layer's scroll record +0 / +4, the
    // GetScrollPos base. The presented origin (+0x28 / +0x2c) adds the layer's automatic scroll
    // and the map shake, which move the chips only.
    const auto& plane=s.map.layers.at(std::size_t(a[A::layer]));const auto& scroll=s.scroll.at(std::size_t(a[A::layer])).base;
    const int shakeX=shaken(s,slot)?s.work.shake[6]:0,shakeY=shaken(s,slot)?s.work.shake[7]:0;
    int x=a[A::pixelX]+a[A::offsetX]+shakeX-scroll[0],ground=a[A::pixelY]+16+shakeY-scroll[1];
    if(plane.wrapX) x=repeat(x,s.map.start.width*32);
    if(plane.wrapY) ground=repeat(ground,s.map.start.height*32);
    const unsigned alpha=c.u8(0x58)?unsigned(std::clamp(a[A::alpha]*255/int(c.u8(0x58)),0,255)):0;
    const int periodX=s.map.start.width*32,periodY=s.map.start.height*32;
    const int firstX=plane.wrapX?int(std::floor(double(area.x-x-128)/periodX)):0;
    const int lastX=plane.wrapX?int(std::ceil(double(area.x+area.width-x+128)/periodX)):0;
    const int firstY=plane.wrapY?int(std::floor(double(area.y-ground-128)/periodY)):0;
    const int lastY=plane.wrapY?int(std::ceil(double(area.y+area.height-ground+128)/periodY)):0;
    bool drawn=false;
    const bool wading=(cellFlags&0x100U)&&a[A::z]<16;
    for(int iy=firstY;iy<=lastY;++iy)for(int ix=firstX;ix<=lastX;++ix){
        const int dx=x+ix*periodX-area.x,dy=ground+iy*periodY-area.y;
        if(!camera) {
            if(a[A::flags]&8) animation(out.pixels,s,s.shadows[slot],dx,dy,alpha/2);
            const int bodyY=dy+a[A::offsetY]-a[A::z];
            drawn|=animation(out.pixels,s,s.characterAnimations[slot],dx,bodyY,alpha,nullptr,wading?bodyY-16.:INFINITY);
            continue;
        }
        const auto groundPoint=camera->project(dx+area.x,dy+area.y,0);
        const double fadeEnd=(camera->fogEnd+camera->farDepth)*0.5,fadeStart=(fadeEnd+camera->distance)*0.5;
        const double fade=fadeEnd>fadeStart?std::clamp((groundPoint[2]-fadeStart)/(fadeEnd-fadeStart),0.0,1.0):0;
        const auto opacity=unsigned(alpha*(1-fade));
        if(!opacity)continue;
        if((a[A::flags]&8)&&groundPoint[2]>=1&&groundPoint[2]<=camera->farDepth) {
            const double scale=camera->distance/groundPoint[2];
            const FieldBillboard shadow{groundPoint[0]-area.x,groundPoint[1]-area.y,scale,scale};
            animation(out.pixels,s,s.shadows[slot],0,0,opacity/2,&shadow);
        }
        const auto point=camera->project(dx+area.x,dy+area.y+a[A::offsetY],-a[A::z]);
        if(point[2]<1||point[2]>camera->farDepth)continue;
        const double scale=((a[A::flags]&0x20)?camera->scale:1.0)*camera->distance/point[2];
        const FieldBillboard body{point[0]-area.x,point[1]-area.y,scale,scale};
        drawn|=animation(out.pixels,s,s.characterAnimations[slot],0,0,opacity,&body,wading?body.y-16*body.scaleY:INFINITY);
    }
    if(drawn)out.actors.push_back(slot);
}
struct PerspectiveScanline {
    double mapY=0,mapX=0,stepX=1;
    unsigned fogWeight=0;
    bool visible=false;
};
std::vector<PerspectiveScanline> perspectiveRows(FieldRenderArea area,const FieldPerspective& camera,int oblique,unsigned fogAngle) {
    const unsigned fogMax=fogAngle?std::min(unsigned(oblique)*254/fogAngle,254U):0;
    std::vector<PerspectiveScanline> rows;
    rows.reserve(std::size_t(area.height));
    for(int y=0;y<area.height;++y) {
        const auto p=camera.groundAt(area.x+0.5,y+area.y+0.5);
        const bool visible=p[2]>=1&&p[2]<=camera.farDepth&&p[1]>=-128&&p[1]<448;
        const double fog=camera.fogEnd>camera.distance?std::clamp((p[2]-camera.distance)/(camera.fogEnd-camera.distance),0.0,1.0):0;
        rows.push_back({p[1],p[0],p[2]/(camera.distance*camera.scale),unsigned(fog*fogMax),visible});
    }
    return rows;
}
void perspectiveLayer(FieldStoryImage& out,const FieldStoryRuntime& s,const Bytes& c,unsigned index,
                      const std::vector<PerspectiveScanline>& rows) {
    const auto& plane=s.map.layers.at(index);
    const auto& scroll=s.scroll.at(index).presented;
    // FieldClass::Set3DFog (libjniproxy_c.c:109534) colours with bytes 2 / 1 / 0 of FC+0xf9d0. InitFog
    // stores GetColor(r, g, b, 255) = r<<24 | g<<16 | b<<8 | 255 there, so the default fog is
    // (const[0xa6], const[0xa7], 255); SetFogColor scripts (op 0x6e) write 0x??RRGGBB.
    const auto word=s.work.selection[0];
    const auto fog=((word&0xffffffU)<<8)|255U;
    std::array<const ImagePixels*,2> resolved{};
    for(std::size_t y=0;y<rows.size();++y) {
        const auto& row=rows[y];if(!row.visible)continue;
        const int wy=int(std::floor(row.mapY))+scroll[1];
        const int ty=plane.wrapY?repeat(floorTile(wy),s.map.start.height):floorTile(wy);
        int lastTileX=INT32_MIN,sourceX=0,sourceY=0;
        const ImagePixels* image=nullptr;
        const PaletteColor* color=nullptr;
        bool plain=false;
        for(int x=0;x<out.pixels.width;++x) {
            const int wx=int(std::floor(row.mapX+x*row.stepX))+scroll[0],tileX=floorTile(wx);
            if(tileX!=lastTileX) {
                lastTileX=tileX;image=nullptr;
                const int tx=plane.wrapX?repeat(tileX,s.map.start.width):tileX;
                const bool inside=tx>=0&&tx<s.map.start.width&&ty>=0&&ty<s.map.start.height;
                const unsigned tile=inside?plane.tiles.at(std::size_t(ty)*s.map.start.width+tx):index==0?unsigned(s.map.outsideTile):0U;
                if(tile) {
                    const auto& chip=s.chipAttributes.at(tile>>8).at(tile&255);
                    const int frame=fieldChipFrame(chip,int(tile),s.modeWork.mainFrames,c);
                    if(frame<0||unsigned(frame)>>8!=tile>>8)throw Unsupported("Live field animated chip crossed its sheet");
                    auto& cached=resolved.at(unsigned(frame)>>8);
                    if(!cached)cached=texture(s,108+(frame>>8));
                    image=cached;
                    color=&s.resources.palette.controllers.texture(108+(frame>>8)).color;
                    plain=identityColor(*color);
                    sourceX=(frame&15)*32;sourceY=((frame&255)>>4)*32+repeat(wy,32);
                }
            }
            if(image&&sourceY<image->height&&sourceX+repeat(wx,32)<image->width)
                mixAnyPixel(plain,out.pixels.rgba.data()+(y*out.pixels.width+x)*4,
                    image->rgba.data()+(std::size_t(sourceY)*image->width+sourceX+repeat(wx,32))*4,
                    *color,0xffffffffU,255,fog,row.fogWeight);
        }
    }
    out.layers.push_back(index);
}
void layer(FieldStoryImage& out,const FieldStoryRuntime& s,const Bytes& c,unsigned index,FieldRenderArea area) {
    const auto& plane=s.map.layers.at(index);const auto& scroll=s.scroll.at(index).presented;
    // A wide field may reference the same texture hundreds of times. Resolve
    // its optional Mobile artwork once per layer. Do not retain it across frames.
    std::array<const ImagePixels*,2> resolved{};
    std::array<std::optional<TilePalette>,2> palettes;
    for(int y=floorTile(scroll[1]+area.y);y<=floorTile(scroll[1]+area.y+area.height-1);++y)
        for(int x=floorTile(scroll[0]+area.x);x<=floorTile(scroll[0]+area.x+area.width-1);++x) {
            const int tx=plane.wrapX?repeat(x,s.map.start.width):x,ty=plane.wrapY?repeat(y,s.map.start.height):y;
            const bool inside=tx>=0 && ty>=0 && tx<s.map.start.width && ty<s.map.start.height;
            const unsigned tile=inside?plane.tiles.at(std::size_t(ty)*s.map.start.width+tx):index==0?unsigned(s.map.outsideTile):0U;
            if(!tile) continue;
            const auto& chip=s.chipAttributes.at(tile>>8).at(tile&255);
            const int frame=fieldChipFrame(chip,int(tile),s.modeWork.mainFrames,c);
            if(frame<0 || unsigned(frame)>>8!=tile>>8) throw Unsupported("Live field animated chip crossed its sheet");
            const auto sheet=unsigned(frame)>>8;
            const auto& asset=s.resources.chips().at(sheet);if(!asset) continue;
            auto& cached=resolved.at(sheet);
            const auto& color=s.resources.palette.controllers.texture(108+sheet).color;
            if(!cached){
                cached=&artworkPixels(*asset);
                if(!identityColor(color))palettes[sheet].emplace(color);
            }
            const auto& image=*cached;
            const int dx=x*32-scroll[0],dy=y*32-scroll[1];
            // The map's outside tile also fills an expanded view beyond the
            // 640x384 frame, as the original draws it around a small map
            // (the opening narration's blue). The frame itself is unchanged.
            blit(out.pixels,image,(frame&15)*32,((frame&255)>>4)*32,32,32,dx-area.x,dy-area.y,0,
                 color,0xffffffffU,255,false,INFINITY,
                 &image==&asset->pixels&&s.resources.opaqueChip(sheet,unsigned(frame)&255),
                 palettes[sheet]?&*palettes[sheet]:nullptr);
        }
    out.layers.push_back(index);
}
void far(FieldStoryImage& out,const FieldStoryRuntime& s,const Bytes& c,FieldRenderArea area) {
    if(!s.map.images.farEnabled) return;
    const auto& first=s.farAnimations[0];if(!first || !first->data) throw Unsupported("Live far drawing has no owned controller");
    animation(out.pixels,s,*first,-area.x,-area.y);++out.farBindings;
    const int width=s.work.farWork[4],height=s.work.farWork[5];int factor=int(first->data->sequences.size())*c.u8(0x98);
    for(unsigned i=1;i<first->data->sequences.size();++i) {
        factor/=2;const auto& binding=s.farAnimations.at(i);if(!binding || !binding->data) throw Unsupported("Live far foreground binding missing");
        if(width==0 || height==0) continue;
        const int dx=repeat(factor?s.work.farWork[6+i]/factor:0,width);
        const int dy=repeat(factor?s.work.farWork[9+i]/(factor*2):0,height);
        for(int row=int(std::floor(double(area.y+dy)/height))-1;row<=int(std::ceil(double(area.y+area.height+dy)/height));++row)
          for(int column=int(std::floor(double(area.x+dx)/width))-1;column<=int(std::ceil(double(area.x+area.width+dx)/width));++column) {
            const int x=-dx+column*width,y=dy+row*height;
            if(x+width>=area.x && x<area.x+area.width && y+height>=area.y && y<area.y+area.height) animation(out.pixels,s,*binding,x-area.x,y-area.y);
        }
        ++out.farBindings;
    }
}
void background(FieldStoryImage& out,const FieldStoryRuntime& s,FieldRenderArea area) {
    if(!s.map.images.backgroundAnimationEnabled)return;
    if(!s.background || !s.background->data)throw Unsupported("Live field background has no owned animation");
    const auto& bg=s.work.background;
    const int w=bg[4],h=bg[5],x=320+bg[6],y=192+bg[7];
    const int firstRow=(y+area.y-192-h)/h,lastRow=(y+area.y+area.height-192+h)/h;
    const int firstColumn=(x+area.x-320-w)/w,lastColumn=(x+area.x+area.width-320+w)/w;
    for(int row=firstRow;row<lastRow;++row)
        for(int column=firstColumn;column<=lastColumn;++column) {
            // The 2D DrawBGLayerAnime instance scales each axis by
            // (extent + 1) / extent to overlap neighboring copies.
            const FieldBillboard copy{double(column*w-bg[6]-area.x),double(row*h-bg[7]-area.y),double(w+1)/w,double(h+1)/h};
            animation(out.pixels,s,*s.background,0,0,255,&copy);
        }
}
void overlay(ImagePixels& dst,std::uint32_t rgba,unsigned alpha) {
    alpha=std::min(alpha,255U);
    for(std::size_t i=0;i<dst.rgba.size();i+=4) for(unsigned k=0;k<3;++k)
        dst.rgba[i+k]=std::uint8_t((((rgba>>(24-8*k))&255U)*alpha+dst.rgba[i+k]*(255-alpha)+127)/255);
}
}
static FieldStoryImage renderFieldMap(const FieldStoryRuntime& s,const Bytes& c,FieldRenderArea area,
                                     const FieldPerspective* camera=nullptr,FieldStoryImage previous={}) {
    if(area.width<1 || area.height<1 || area.width>16384 || area.height>16384)throw Unsupported("Invalid field presentation area");
    if(s.fieldSceneReleased && s.battleGame.current==3) {
        FieldStoryImage out;out.pixels={640,384,std::vector<std::uint8_t>(640*384*4)};
        for(std::size_t i=3;i<out.pixels.rgba.size();i+=4) out.pixels.rgba[i]=255;
        return out; // No map/image owners until the requested reload completes.
    }
    if(s.battleOpeningStage) return *s.battleOpeningStage;
    try {
    FieldStoryImage out=std::move(previous);
    out.layers.clear();out.actors.clear();out.farBindings=0;
    out.pixels.width=area.width;out.pixels.height=area.height;
    out.pixels.rgba.resize(std::size_t(area.width)*area.height*4);
    // LoadMapInfo converts serialized ARGB through GameClass::GetColor.
    // Composite its fill over the PC viewport's black clear colour.
    const unsigned alpha=s.map.images.farEnabled?0U:s.map.color>>24;
    const std::array<std::uint8_t,4> color{std::uint8_t(((s.map.color>>16)&255U)*alpha/255),
        std::uint8_t(((s.map.color>>8)&255U)*alpha/255),std::uint8_t((s.map.color&255U)*alpha/255),255};
    auto& rgba=out.pixels.rgba;
    std::memcpy(rgba.data(),color.data(),color.size());
    // Replicate the solid color using bulk copies. The source and destination
    // spans are disjoint, including the final partial copy.
    for(std::size_t filled=color.size();filled<rgba.size();filled*=2)
        std::memcpy(rgba.data()+filled,rgba.data(),std::min(filled,rgba.size()-filled));
    if(s.map.layers.size()!=s.scroll.size()) throw Unsupported("Live field drawing has mismatched map/scroll owners");
    far(out,s,c,area);
    background(out,s,area);
    enum class Kind {effect,layer,character};
    struct Entry {int key;unsigned index;Kind kind;unsigned terrain=0;};std::vector<Entry> entries;
    for(int id:s.effectPlayer.runtime->active) {
        const auto& controller=s.effectPlayer.runtime->controllers.at(id);
        // The adaptive UI draws this backdrop together with its scripted text.
        if(!controller.externallyDriven&&!(area.screenCounterOnUi&&s.effectPlayer.isScreenCounter(id)))
            entries.push_back({controller.drawOrder*65536+65535,unsigned(id),Kind::effect});
    }
    const int count=int(s.map.layers.size());
    for(unsigned l=0;l<s.map.layers.size();++l) if(s.map.layers[l].enabled)
        entries.push_back({int(l)+(l<=s.map.overhead?0:int(l)*0x30000)-count,l,Kind::layer});
    for(unsigned slot=0;slot<64;++slot) {
        const auto& a=s.actors->at(slot);if((a[A::flags]&0xc00)!=0xc00) continue;
        const auto flags=terrain(s,a);if(flags&64U) continue;
        if(a[A::layer]<0 || std::size_t(a[A::layer])>=s.map.layers.size()) throw Unsupported("Visible actor has no presentation layer");
        const auto bias=c.u8(0x52+std::size_t(a.words[10]));
        const int depth=a[A::pixelY]+16+(bias<128?int(bias):int(bias)-256)+(shaken(s,slot)?s.work.shake[7]:0);
        // BootSceneInit selects edition0 for ver.txt "FFL". Only FF5/edition1
        // assigns layer*3+1; Dimensions normally sorts every actor by ground Y.
        int group=1;if(flags&4096U) group=7;else if(flags&128U) group=4;
        entries.push_back({group*65536+depth,slot,Kind::character,flags});
    }
    // Original IndexSort compares every later entry and swaps on equality.
    for(std::size_t i=0;i<entries.size();++i) for(std::size_t j=i+1;j<entries.size();++j)
        if(entries[i].key>=entries[j].key) std::swap(entries[i],entries[j]);
    const auto rows=camera?perspectiveRows(area,*camera,int(s.work.selection[12]),c.u8(0x9e)):std::vector<PerspectiveScanline>{};
    for(const auto& e:entries) switch(e.kind) {
    case Kind::effect:s.effectPlayer.drawEffect(int(e.index),out.pixels,area.x,area.y);break;
    case Kind::layer:if(camera)perspectiveLayer(out,s,c,e.index,rows);else layer(out,s,c,e.index,area);break;
    case Kind::character:actor(out,s,c,e.index,e.terrain,area,camera);break;
    }
    return out;
    } catch(const std::exception& e) {throw Unsupported("Field presentation frame "+std::to_string(s.frame)+" Map "+std::to_string(s.mapId)+": "+e.what());}
}
std::vector<FieldFilterDraw> fieldScreenFilterDraws(const FieldScreenFilter& filter) {
    std::vector<FieldFilterDraw> result;
    if(filter.kind!=1 && filter.kind!=2)return result;
    float strength=0;std::memcpy(&strength,&filter.strengthBits,sizeof(strength));
    const float first=strength<1.0f?strength:1.0f;
    const float remainder=strength-1.0f;
    const float second=std::min(1.0f,remainder>0.0f?remainder:0.0f);
    const auto trunc=[](float n)->int {
        if(std::isnan(n))return 0;
        if(double(n)>=INT32_MAX)return INT32_MAX;
        if(double(n)<=INT32_MIN)return INT32_MIN;
        return int(n);
    };
    const auto rgb=filter.color&0xffffff00U;
    const float alpha=float(filter.color&255);
    const int secondAlpha=trunc(second*alpha);
    if(filter.kind==2) {
        result.push_back({0,0,rgb,rgb|std::uint32_t(trunc(first*alpha))});
        if(secondAlpha>0)result.push_back({0,0,rgb,rgb|std::uint32_t(secondAlpha)});
    } else {
        const int reach=trunc(first*320.0f);
        const auto pair=[&](std::uint32_t color){
            result.push_back({-1,fieldCalculate(reach,1,1),color,rgb});
            result.push_back({fieldCalculate(639,2,reach),641,rgb,color});
        };
        pair(filter.color);
        if(secondAlpha>0)pair(rgb|std::uint32_t(secondAlpha));
    }
    return result;
}
void drawFieldScreenFilter(ImagePixels& pixels,const FieldScreenFilter& filter,FieldRenderArea area) {
    // Expanded presentation (area beyond the original 640x384 frame): the
    // screen-anchored filter continues with its edge colour over the extra
    // scenery. Pixels inside the original frame are computed exactly as before;
    // the original-area render (area 0,0,640,384) is unchanged.
    const auto outside=[&](int x,int y){return x<0||y<0||x>=640||y>=384;};
    for(const auto& draw:fieldScreenFilterDraws(filter)) {
        if(filter.kind==2) {
            drawFieldVignette(pixels,area.x,area.y,draw.startColor,draw.endColor);
            const double alpha=double(draw.endColor&255)/255.0;
            if(alpha>0.01)for(int y=area.y;y<area.y+pixels.height;++y)for(int x=area.x;x<area.x+pixels.width;++x) {
                if(!outside(x,y))continue;
                const auto offset=(std::size_t(y-area.y)*pixels.width+x-area.x)*4;
                for(unsigned c=0;c<3;++c)pixels.rgba[offset+c]=std::uint8_t(std::lround(double((draw.endColor>>(24-8*c))&255U)*alpha+pixels.rgba[offset+c]*(1-alpha)));
            }
            continue;
        }
        const int lo=std::min(draw.x,draw.endX),hi=std::max(draw.x,draw.endX);
        const int left=std::max({lo<=0?area.x:0,area.x,lo});
        const int right=std::min({hi>=640?area.x+pixels.width:640,area.x+pixels.width,hi>=640?area.x+pixels.width:hi});
        const int top=area.y,bottom=area.y+pixels.height;
        const double width=double(draw.endX)-draw.x;
        for(int x=left;x<right;++x) {
            const double t=std::clamp((double(x)+0.5-draw.x)/width,0.0,1.0);
            const double alpha=(double(draw.startColor&255)*(1-t)+double(draw.endColor&255)*t)/255.0;
            if(alpha<=0.01)continue;
            for(int y=top;y<bottom;++y) {
                const auto offset=(std::size_t(y-area.y)*pixels.width+x-area.x)*4;
                for(unsigned c=0;c<3;++c) {
                    const double source=(draw.startColor>>(24-8*c))&255U;
                    pixels.rgba[offset+c]=std::uint8_t(std::lround(source*alpha+pixels.rgba[offset+c]*(1-alpha)));
                }
            }
        }
    }
}
FieldStoryImage renderFieldStory(const FieldStoryRuntime& s,const Bytes& c) {
    return renderFieldStoryArea(s,c,{});
}
FieldStoryImage renderFieldStoryArea(const FieldStoryRuntime& s,const Bytes& c,FieldRenderArea area) {
    auto out=renderFieldMap(s,c,area);
    if(s.scene.screenFilter && !s.fieldSceneReleased && !s.battleOpeningStage)
        drawFieldScreenFilter(out.pixels,*s.scene.screenFilter,area);
    return out;
}
ImagePixels fieldZoomPixels(const ImagePixels& in,int zoom) {
    if(zoom<=0 || in.width<=0 || in.height<=0 || in.rgba.size()!=std::size_t(in.width)*in.height*4)
        throw Unsupported("Field zoom drawing requires a positive owned image and zoom");
    if(zoom==4096) return in;
    ImagePixels out{in.width,in.height,std::vector<std::uint8_t>(in.rgba.size())};
    const float scale=1.0f/(float(zoom)*0.000244140625f);
    const float cx=float(in.width)*0.5f,cy=float(in.height)*0.5f;
    for(int y=0;y<out.height;++y) for(int x=0;x<out.width;++x) {
        const int sx=int(std::floor((float(x)+0.5f-cx)/scale+cx));
        const int sy=int(std::floor((float(y)+0.5f-cy)/scale+cy));
        const auto to=(std::size_t(y)*out.width+x)*4;
        if(sx>=0 && sy>=0 && sx<in.width && sy<in.height) {
            const auto from=(std::size_t(sy)*in.width+sx)*4;std::copy_n(in.rgba.begin()+from,4,out.rgba.begin()+to);
        } else out.rgba[to+3]=255;
    }
    return out;
}
FieldStoryImage renderFieldView(const FieldStoryRuntime& s,const Bytes& c) {
    return renderFieldView(s,c,{});
}
FieldStoryImage renderFieldView(const FieldStoryRuntime& s,const Bytes& c,FieldRenderArea area) {
    return renderFieldFrame(s,c,area,{});
}
FieldStoryImage renderFieldFrame(const FieldStoryRuntime& s,const Bytes& c,FieldRenderArea area,
                                 FieldStoryImage previousFrame) {
    auto sourceArea=area;
    int scale=1;
    const auto sample=[](int pixel,int center,int zoom){
        const int relative=pixel-center;
        return center+(relative>=0?relative/zoom:(relative+1)/zoom-1);
    };
    if(s.work.miniMapMode==1 && !s.fieldSceneReleased && !s.battleOpeningStage) {
        // Desktop world-map presentation uses the closest whole-pixel zoom.
        // Preserve the original controller/camera values in the live owners.
        const int zoom=int(s.work.selection[17]);
        scale=fieldViewZoom(zoom);
        if(scale>1 && area.width>0 && area.height>0 && area.width<=16384 && area.height<=16384 &&
           !s.map.images.farEnabled && !s.map.images.backgroundAnimationEnabled && s.effectPlayer.runtime->active.empty()){
            const int left=sample(area.x,320,scale),right=sample(area.x+area.width-1,320,scale);
            const int top=sample(area.y,192,scale),bottom=sample(area.y+area.height-1,192,scale);
            if(left>=area.x && right<area.x+area.width && top>=area.y && bottom<area.y+area.height)
                sourceArea={left,top,right-left+1,bottom-top+1,area.screenCounterOnUi};
        }
    }
    auto out=renderFieldMap(s,c,sourceArea,nullptr,std::move(previousFrame));
    if(scale>1){
        const auto source=std::move(out.pixels);
        const bool cropped=sourceArea.width!=area.width || sourceArea.height!=area.height;
        out.pixels={area.width,area.height,cropped?std::vector<std::uint8_t>(std::size_t(area.width)*area.height*4):source.rgba};
        const auto stride=std::size_t(area.width)*4;
        std::vector<int> columns(area.width);
        for(int x=0;x<area.width;++x)columns[x]=sample(x+area.x,320,scale)-sourceArea.x;
        int previous=-1;
        for(int y=0;y<area.height;++y){
            const int sy=sample(y+area.y,192,scale)-sourceArea.y;
            if(sy<0||sy>=source.height)continue;
            auto* row=out.pixels.rgba.data()+y*stride;
            // Outside the source, retain the original pixels from this row.
            if(cropped&&sy==previous)std::memcpy(row,row-stride,stride);
            else{
                const auto* from=source.rgba.data()+std::size_t(sy)*source.width*4;
                for(int x=0;x<area.width;++x){
                    const int sx=columns[x];
                    if(sx>=0&&sx<source.width)std::memcpy(row+x*4,from+sx*4,4);
                }
            }
            previous=sy;
        }
    }
    if(s.scene.screenFilter && !s.fieldSceneReleased && !s.battleOpeningStage)
        drawFieldScreenFilter(out.pixels,*s.scene.screenFilter,area);
    return out;
}
bool fieldPerspectiveAvailable(const FieldStoryRuntime& s) {
    if(s.mapId<0||s.battleGame.current!=3||s.fieldSceneReleased||s.battleOpeningStage||s.map.images.backgroundAnimationEnabled||
        s.lookActorSlot<0||s.lookActorSlot>=64||!s.actors||int(s.work.selection[17])<=0||s.map.layers.empty()||s.fieldShopOpen())
        return false;
    // Field effects currently use a screen-space renderer. Keep their frames
    // wholly 2D until the desktop renderer owns their projected geometry.
    return s.effectPlayer.runtime&&s.effectPlayer.runtime->active.empty();
}
FieldStoryImage renderFieldPerspective(const FieldStoryRuntime& s,const Bytes& c,FieldRenderArea area) {
    if(!fieldPerspectiveAvailable(s))return renderFieldView(s,c,area);
    const auto& look=s.actors->at(unsigned(s.lookActorSlot));
    const auto camera=fieldPerspective(look[A::z],int(s.work.selection[12]),int(s.work.selection[17]),c.u8(0x9e));
    auto out=renderFieldMap(s,c,area,&camera);
    if(s.scene.screenFilter)drawFieldScreenFilter(out.pixels,*s.scene.screenFilter,area);
    return out;
}
void drawFieldFade(ImagePixels& out,const FieldFade& fade,const Bytes& c) {
    for(const auto rgba:fieldFadeLayers(fade,c)) overlay(out,rgba,rgba&255U);
}
std::vector<std::uint32_t> fieldFadeLayers(const FieldFade& fade,const Bytes& c) {
    std::vector<std::uint32_t> result;
    if(fade.state && fade.type==0 && fade.duration) {
        const auto alpha=std::int64_t(fade.color&255U)*fade.progress/fade.duration;
        if(alpha>0) result.push_back((fade.color&0xffffff00U)|unsigned(std::min<std::int64_t>(alpha,255)));
    }
    if(fade.flashCount>0 && (std::uint32_t(fade.flashCount)&c.u8(0x69))) result.push_back(fade.flashColor);
    // Other wipes and encounter event-layer drawing remain documented PC seams.
    return result;
}
}
