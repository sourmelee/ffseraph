// What the neutral core draws of a story field: the map with everybody on it,
// as Final Fantasy Dimensions' own core draws it flat (src/field_story_render.cpp,
// which is sealed), for the neutral core's own field. Effects are not drawn
// yet (docs/MODULES.md, "The story on the shared event machine").
#include "story_field.h"
#include "../field_effect_player.h"
#include "../tile_palette.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace seraph::neutral {
namespace {
using A=FieldActor;
constexpr std::uint32_t terrainFlags[]{0,1,2,8,4,64,128,16,32,1280,256,512,0,0,1024,0,2048,4096,8192};
struct Shade {int x=0,endX=0;std::uint32_t startColor=0,endColor=0;};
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
inline void blendOver(std::uint8_t* out,const std::uint8_t* pixel) {
    const unsigned alpha=pixel[3];
    if(alpha==255){out[0]=pixel[0];out[1]=pixel[1];out[2]=pixel[2];}
    else if(alpha)for(unsigned k=0;k<3;++k)out[k]=std::uint8_t((pixel[k]*alpha+out[k]*(255-alpha)+127)/255);
}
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
const ImagePixels* texture(const StoryField& s,int slot) {
    if(slot>=44 && slot<108) {const auto& v=s.resources.characters().at(std::size_t(slot-44));return v.asset?&v.asset->pixels:nullptr;}
    if(slot>=108 && slot<110) {const auto& v=s.resources.chips().at(std::size_t(slot-108));return v?&v->pixels:nullptr;}
    if(slot>=111 && slot<127) {const auto& v=s.resources.resourceImages().at(std::size_t(slot-111));return v.asset?&v.asset->pixels:nullptr;}
    throw Unsupported("Live field animation has an unsupported texture owner");
}
struct FieldBillboard {double x=0,y=0,scaleX=1,scaleY=1;};
bool animation(ImagePixels& dst,const StoryField& s,const StoryAnimation& b,int x,int y,unsigned opacity=255,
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
std::uint32_t terrain(const StoryField& s,const A& a) {
    const int l=a[A::layer],x=a[A::x],y=a[A::y];unsigned tile=0,flags=0;
    if(l>=0 && std::size_t(l)<s.map.layers.size() && x>=0 && y>=0 && x<s.map.start.width && y<s.map.start.height) {
        const auto& plane=s.map.layers[std::size_t(l)];const auto at=std::size_t(y)*s.map.start.width+x;
        if(plane.enabled) tile=plane.tiles.at(at);
        if(!plane.effects.empty()) {const auto id=plane.effects.at(at);if(id>=std::size(terrainFlags)) throw Unsupported("Field drawing terrain effect outside original table");flags=terrainFlags[id];}
    }
    if(flags) return flags;
    return s.chipAttributes.at(tile>>8).empty()?0:s.chipAttributes.at(tile>>8).at(tile&255).b;
}
bool shaken(const StoryField& s,unsigned slot) {
    return (s.work.shake[2]&2)!=0 || (std::uint32_t(s.work.shake[13+slot/32])&(1U<<(slot%32)))!=0;
}
void actor(ImagePixels& out,const StoryField& s,const Bytes& c,unsigned slot,unsigned cellFlags,StoryArea area) {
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
    const bool wading=(cellFlags&0x100U)&&a[A::z]<16;
    for(int iy=firstY;iy<=lastY;++iy)for(int ix=firstX;ix<=lastX;++ix){
        const int dx=x+ix*periodX-area.x,dy=ground+iy*periodY-area.y;
        if(a[A::flags]&8)animation(out,s,s.shadows[slot],dx,dy,alpha/2);
        const int bodyY=dy+a[A::offsetY]-a[A::z];
        animation(out,s,s.characterAnimations[slot],dx,bodyY,alpha,nullptr,wading?bodyY-16.:INFINITY);
    }
}
void layer(ImagePixels& out,const StoryField& s,const Bytes& c,unsigned index,StoryArea area) {
    const auto& plane=s.map.layers.at(index);const auto& scroll=s.scroll.at(index).presented;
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
                cached=&asset->pixels;
                if(!identityColor(color))palettes[sheet].emplace(color);
            }
            const auto& image=*cached;
            const int dx=x*32-scroll[0],dy=y*32-scroll[1];
            // The map's outside tile also fills an expanded view beyond the
            // 640x384 frame, as the original draws it around a small map
            // (the opening narration's blue). The frame itself is unchanged.
            blit(out,image,(frame&15)*32,((frame&255)>>4)*32,32,32,dx-area.x,dy-area.y,0,
                 color,0xffffffffU,255,false,INFINITY,
                 &image==&asset->pixels&&s.resources.opaqueChip(sheet,unsigned(frame)&255),
                 palettes[sheet]?&*palettes[sheet]:nullptr);
        }
}
void far(ImagePixels& out,const StoryField& s,const Bytes& c,StoryArea area) {
    if(!s.map.images.farEnabled) return;
    const auto& first=s.farAnimations[0];if(!first || !first->data) throw Unsupported("Live far drawing has no owned controller");
    animation(out,s,*first,-area.x,-area.y);
    const int width=s.work.farWork[4],height=s.work.farWork[5];int factor=int(first->data->sequences.size())*c.u8(0x98);
    for(unsigned i=1;i<first->data->sequences.size();++i) {
        factor/=2;const auto& binding=s.farAnimations.at(i);if(!binding || !binding->data) throw Unsupported("Live far foreground binding missing");
        if(width==0 || height==0) continue;
        const int dx=repeat(factor?s.work.farWork[6+i]/factor:0,width);
        const int dy=repeat(factor?s.work.farWork[9+i]/(factor*2):0,height);
        for(int row=int(std::floor(double(area.y+dy)/height))-1;row<=int(std::ceil(double(area.y+area.height+dy)/height));++row)
          for(int column=int(std::floor(double(area.x+dx)/width))-1;column<=int(std::ceil(double(area.x+area.width+dx)/width));++column) {
            const int x=-dx+column*width,y=dy+row*height;
            if(x+width>=area.x && x<area.x+area.width && y+height>=area.y && y<area.y+area.height) animation(out,s,*binding,x-area.x,y-area.y);
        }
    }
}
void background(ImagePixels& out,const StoryField& s,StoryArea area) {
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
            animation(out,s,*s.background,0,0,255,&copy);
        }
}
std::vector<Shade> shades(const FieldScreenFilter& filter) {
    std::vector<Shade> result;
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
void filter_(ImagePixels& pixels,const FieldScreenFilter& filter,StoryArea area) {
    // Expanded presentation (area beyond the original 640x384 frame): the
    // screen-anchored filter continues with its edge colour over the extra
    // scenery. Pixels inside the original frame are computed exactly as before;
    // the original-area render (area 0,0,640,384) is unchanged.
    const auto outside=[&](int x,int y){return x<0||y<0||x>=640||y>=384;};
    for(const auto& draw:shades(filter)) {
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
void world(ImagePixels& out,const StoryField& s,const Bytes& c,StoryArea area) {
    if(area.width<1||area.height<1||area.width>16384||area.height>16384)throw Unsupported("The story field cannot be drawn that large");
    out.width=area.width;out.height=area.height;out.rgba.resize(std::size_t(area.width)*std::size_t(area.height)*4);
    const unsigned alpha=s.map.images.farEnabled?0U:s.map.color>>24;
    const std::array<std::uint8_t,4> color{std::uint8_t(((s.map.color>>16)&255U)*alpha/255),std::uint8_t(((s.map.color>>8)&255U)*alpha/255),std::uint8_t((s.map.color&255U)*alpha/255),255};
    for(std::size_t i=0;i<out.rgba.size();i+=4)std::memcpy(out.rgba.data()+i,color.data(),4);
    if(s.map.layers.size()!=s.scroll.size())return; // between two maps
    far(out,s,c,area);
    background(out,s,area);
    struct Entry {int key;unsigned index;bool layer;unsigned terrain=0;};
    std::vector<Entry> entries;
    const int count=int(s.map.layers.size());
    for(unsigned l=0;l<s.map.layers.size();++l)if(s.map.layers[l].enabled)
        entries.push_back({int(l)+(l<=s.map.overhead?0:int(l)*0x30000)-count,l,true});
    for(unsigned slot=0;slot<64;++slot){
        const auto& a=s.actors->at(slot);
        if((a[A::flags]&0xc00)!=0xc00)continue;
        const auto flags=terrain(s,a);
        if((flags&64U)||a[A::layer]<0||std::size_t(a[A::layer])>=s.map.layers.size())continue;
        const auto bias=c.u8(0x52+std::size_t(a.words[10]));
        const int depth=a[A::pixelY]+16+(bias<128?int(bias):int(bias)-256)+(shaken(s,slot)?s.work.shake[7]:0);
        entries.push_back({(flags&4096U?7:flags&128U?4:1)*65536+depth,slot,false,flags});
    }
    // The original sorts by exchange, also of equals: so who stands on one height comes in its order [HIGH: src/field_story_render.cpp].
    for(std::size_t i=0;i<entries.size();++i)for(std::size_t j=i+1;j<entries.size();++j)
        if(entries[i].key>=entries[j].key)std::swap(entries[i],entries[j]);
    for(const auto& e:entries){
        if(e.layer)layer(out,s,c,e.index,area);else actor(out,s,c,e.index,e.terrain,area);
    }
}
}
ImagePixels StoryField::draw(StoryArea area) const {
    ImagePixels out;
    int scale=1;
    // The whole world seen from above: drawn at whole numbers only, around the middle of the original's window.
    if(work.miniMapMode==1&&int(work.selection[17])>0)scale=std::max(1,int(std::lround(4096.0/int(work.selection[17]))));
    if(scale==1)world(out,*this,constants_,area);
    else{
        const auto sample=[scale](int pixel,int center){const int relative=pixel-center;return center+(relative>=0?relative/scale:(relative+1)/scale-1);};
        const int left=sample(area.x,320),right=sample(area.x+area.width-1,320),top=sample(area.y,192),bottom=sample(area.y+area.height-1,192);
        ImagePixels small;
        world(small,*this,constants_,{left,top,right-left+1,bottom-top+1});
        out={area.width,area.height,std::vector<std::uint8_t>(std::size_t(area.width)*std::size_t(area.height)*4)};
        for(int y=0;y<area.height;++y)for(int x=0;x<area.width;++x)
            std::memcpy(out.rgba.data()+(std::size_t(y)*std::size_t(area.width)+std::size_t(x))*4,
                small.rgba.data()+(std::size_t(sample(y+area.y,192)-top)*std::size_t(small.width)+std::size_t(sample(x+area.x,320)-left))*4,4);
    }
    if(scene.screenFilter)filter_(out,*scene.screenFilter,area);
    return out;
}
std::vector<std::uint32_t> StoryField::fades() const {
    const auto& fade=scene.fade;const auto& c=constants_;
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
