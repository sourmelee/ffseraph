#include "field_story_render.h"
#include <algorithm>
#include <cmath>

namespace seraph {
namespace {
using A=FieldActor;
constexpr std::uint32_t terrainFlags[]{0,1,2,8,4,64,128,16,32,1280,256,512,0,0,1024,0,2048,4096,8192};
int floorTile(int n) {return n>=0?n/32:-int((-std::int64_t(n)+31)/32);}
int repeat(int n,int period) {return (n+period)%period;} // Original signed remainder.
void blit(ImagePixels& dst,const ImagePixels& src,int sx,int sy,int w,int h,int x,int y,
          int flip,const PaletteColor& color,std::uint32_t tint=0xffffffffU,unsigned opacity=255) {
    if(src.width==0 || src.height==0) return; // Original absent texture draws nothing.
    if(sx<0 || sy<0 || w<0 || h<0 || sx>src.width-w || sy>src.height-h || flip<0 || flip>3)
        throw Unsupported("Live field presentation rectangle exceeds owned texture");
    for(int j=std::max(0,-y);j<std::min(h,dst.height-y);++j)
        for(int i=std::max(0,-x);i<std::min(w,dst.width-x);++i) {
            const auto at=(std::size_t(sy+((flip&2)?h-1-j:j))*src.width+sx+((flip&1)?w-1-i:i))*4;
            const auto to=(std::size_t(y+j)*dst.width+x+i)*4;
            const unsigned alpha=unsigned(std::clamp(float(src.rgba.at(at+3))*color.multiply[3],0.0f,255.0f))
                *(tint&255U)*opacity/65025;
            for(unsigned k=0;k<3;++k) {
                const auto ink=unsigned(std::clamp(float(src.rgba.at(at+k))*color.multiply[k]+255*color.add[k],0.0f,255.0f))
                    *((tint>>(24-8*k))&255U)/255;
                dst.rgba[to+k]=std::uint8_t((ink*alpha+dst.rgba[to+k]*(255-alpha)+127)/255);
            }
        }
}
const ImagePixels* texture(const FieldStoryRuntime& s,int slot) {
    if(slot>=44 && slot<108) {const auto& v=s.resources.characters().at(std::size_t(slot-44));return v.asset?&v.asset->pixels:nullptr;}
    if(slot>=108 && slot<110) {const auto& v=s.resources.chips().at(std::size_t(slot-108));return v?&v->pixels:nullptr;}
    if(slot>=111 && slot<127) {const auto& v=s.resources.resourceImages().at(std::size_t(slot-111));return v.asset?&v.asset->pixels:nullptr;}
    throw Unsupported("Live field animation has an unsupported texture owner");
}
bool animation(ImagePixels& dst,const FieldStoryRuntime& s,const FieldAnimationBinding& b,int x,int y,unsigned opacity=255) {
    if(!b.data || opacity==0) return false;
    if(b.clock.sequence<0 || std::size_t(b.clock.sequence)>=b.data->sequences.size())
        return false; // Original MtxAnmData::Draw rejects an out-of-range sequence.
    const auto& sequence=b.data->sequences.at(std::size_t(b.clock.sequence));
    const auto& key=sequence.keys.at(animationKeyAt(sequence,b.clock.tick()));
    bool drawn=false;
    for(const auto& part:key.parts) if(part.sprite>=0) {
        if(std::size_t(part.sprite)>=b.data->frames.size()) continue; // MtxAnm's invalid sprite guard.
        if(part.rotation!=0) throw Unsupported("Live field presentation needs rotated animation parts");
        const auto& rect=b.data->frames.at(std::size_t(part.sprite));
        if(rect.texture>=b.textures.size()) throw Unsupported("Field draw sprite "+std::to_string(part.sprite)+" texture "+std::to_string(rect.texture)+" outside "+std::to_string(b.textures.size())+" bindings");
        const auto slot=b.textures.at(rect.texture);const auto* image=texture(s,slot);if(!image) continue;
        blit(dst,*image,int(rect.x),int(rect.y),int(rect.width),int(rect.height),x+part.x,y+part.y,part.flip,
             s.resources.palette.controllers.texture(slot).color,part.color,opacity);
        drawn|=rect.width>0 && rect.height>0;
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
void actor(FieldStoryImage& out,const FieldStoryRuntime& s,const Bytes& c,unsigned slot) {
    const auto& a=s.actors->at(slot);if(a[A::image]<0) return;
    const auto& plane=s.map.layers.at(std::size_t(a[A::layer]));const auto& scroll=s.scroll.at(std::size_t(a[A::layer])).presented;
    const int shakeX=shaken(s,slot)?s.work.shake[6]:0,shakeY=shaken(s,slot)?s.work.shake[7]:0;
    int x=a[A::pixelX]+a[A::offsetX]+shakeX-scroll[0],ground=a[A::pixelY]+16+shakeY-scroll[1];
    if(plane.wrapX) x=repeat(x,s.map.start.width*32);
    if(plane.wrapY) ground=repeat(ground,s.map.start.height*32);
    const unsigned alpha=c.u8(0x58)?unsigned(std::clamp(a[A::alpha]*255/int(c.u8(0x58)),0,255)):0;
    if(a[A::flags]&8) animation(out.pixels,s,s.shadows[slot],x,ground,alpha/2);
    if(animation(out.pixels,s,s.characterAnimations[slot],x,ground+a[A::offsetY]-a[A::z],alpha)) out.actors.push_back(slot);
}
void layer(FieldStoryImage& out,const FieldStoryRuntime& s,const Bytes& c,unsigned index) {
    const auto& plane=s.map.layers.at(index);const auto& scroll=s.scroll.at(index).presented;
    for(int y=floorTile(scroll[1]);y<=floorTile(scroll[1]+383);++y)
        for(int x=floorTile(scroll[0]);x<=floorTile(scroll[0]+639);++x) {
            const int tx=plane.wrapX?repeat(x,s.map.start.width):x,ty=plane.wrapY?repeat(y,s.map.start.height):y;
            const bool inside=tx>=0 && ty>=0 && tx<s.map.start.width && ty<s.map.start.height;
            const unsigned tile=inside?plane.tiles.at(std::size_t(ty)*s.map.start.width+tx):index==0?unsigned(s.map.outsideTile):0U;
            if(!tile) continue;
            const auto& chip=s.chipAttributes.at(tile>>8).at(tile&255);
            const int frame=fieldChipFrame(chip,int(tile),s.modeWork.mainFrames,c);
            if(frame<0 || unsigned(frame)>>8!=tile>>8) throw Unsupported("Live field animated chip crossed its sheet");
            const auto* image=texture(s,108+(frame>>8));if(!image) continue;
            blit(out.pixels,*image,(frame&15)*32,((frame&255)>>4)*32,32,32,x*32-scroll[0],y*32-scroll[1],0,
                 s.resources.palette.controllers.texture(108+(frame>>8)).color);
        }
    out.layers.push_back(index);
}
void far(FieldStoryImage& out,const FieldStoryRuntime& s,const Bytes& c) {
    if(!s.map.images.farEnabled) return;
    const auto& first=s.farAnimations[0];if(!first || !first->data) throw Unsupported("Live far drawing has no owned controller");
    animation(out.pixels,s,*first,0,0);++out.farBindings;
    const int width=s.work.farWork[4],height=s.work.farWork[5];int factor=int(first->data->sequences.size())*c.u8(0x98);
    for(unsigned i=1;i<first->data->sequences.size();++i) {
        factor/=2;const auto& binding=s.farAnimations.at(i);if(!binding || !binding->data) throw Unsupported("Live far foreground binding missing");
        if(width==0 || height==0) continue;
        const int dx=repeat(factor?s.work.farWork[6+i]/factor:0,width);
        const int dy=repeat(factor?s.work.farWork[9+i]/(factor*2):0,height);
        for(int row=-1;row<=1;++row) for(int column=0;column<3;++column) {
            const int x=-dx+column*width,y=dy+row*height;
            if(x+width>=0 && x<width*2 && y+height>=0 && y<height*2) animation(out.pixels,s,*binding,x,y);
        }
        ++out.farBindings;
    }
}
void overlay(ImagePixels& dst,std::uint32_t rgba,unsigned alpha) {
    alpha=std::min(alpha,255U);
    for(std::size_t i=0;i<dst.rgba.size();i+=4) for(unsigned k=0;k<3;++k)
        dst.rgba[i+k]=std::uint8_t((((rgba>>(24-8*k))&255U)*alpha+dst.rgba[i+k]*(255-alpha)+127)/255);
}
}
FieldStoryImage renderFieldStory(const FieldStoryRuntime& s,const Bytes& c) {
    if(s.fieldSceneReleased && s.battleGame.current==3) {
        FieldStoryImage out;out.pixels={640,384,std::vector<std::uint8_t>(640*384*4)};
        for(std::size_t i=3;i<out.pixels.rgba.size();i+=4) out.pixels.rgba[i]=255;
        return out; // No map/image owners until the requested reload completes.
    }
    if(s.battleOpeningStage) return *s.battleOpeningStage;
    try {
    FieldStoryImage out;out.pixels={640,384,std::vector<std::uint8_t>(640*384*4)};
    // LoadMapInfo converts serialized ARGB through GameClass::GetColor.
    // Composite its fill over the PC viewport's black clear colour.
    const unsigned alpha=s.map.images.farEnabled?0U:s.map.color>>24;
    for(std::size_t i=0;i<out.pixels.rgba.size();i+=4) {
        out.pixels.rgba[i]=std::uint8_t(((s.map.color>>16)&255U)*alpha/255);out.pixels.rgba[i+1]=std::uint8_t(((s.map.color>>8)&255U)*alpha/255);
        out.pixels.rgba[i+2]=std::uint8_t((s.map.color&255U)*alpha/255);out.pixels.rgba[i+3]=255;
    }
    if(s.map.layers.size()!=s.scroll.size()) throw Unsupported("Live field drawing has mismatched map/scroll owners");
    far(out,s,c);
    if(s.background && s.background->data) throw Unsupported("Live field background animation drawing is not connected");
    struct Entry {int key;unsigned index;bool character;};std::vector<Entry> entries;
    const int count=int(s.map.layers.size());
    for(unsigned l=0;l<s.map.layers.size();++l) if(s.map.layers[l].enabled)
        entries.push_back({int(l)+(l<=s.map.overhead?0:int(l)*0x30000)-count,l,false});
    for(unsigned slot=0;slot<64;++slot) {
        const auto& a=s.actors->at(slot);if((a[A::flags]&0xc00)!=0xc00) continue;
        const auto flags=terrain(s,a);if(flags&64U) continue;
        if(a[A::layer]<0 || std::size_t(a[A::layer])>=s.map.layers.size()) throw Unsupported("Visible actor has no presentation layer");
        const auto bias=c.u8(0x52+std::size_t(a.words[10]));
        const int depth=a[A::pixelY]+16+(bias<128?int(bias):int(bias)-256)+(shaken(s,slot)?s.work.shake[7]:0);
        // BootSceneInit selects edition0 for ver.txt "FFL". Only FF5/edition1
        // assigns layer*3+1; Dimensions normally sorts every actor by ground Y.
        int group=1;if(flags&4096U) group=7;else if(flags&128U) group=4;
        entries.push_back({group*65536+depth,slot,true});
    }
    // Original IndexSort compares every later entry and swaps on equality.
    for(std::size_t i=0;i<entries.size();++i) for(std::size_t j=i+1;j<entries.size();++j)
        if(entries[i].key>=entries[j].key) std::swap(entries[i],entries[j]);
    for(const auto& e:entries) {if(e.character) actor(out,s,c,e.index);else layer(out,s,c,e.index);}
    s.effectPlayer.draw(out.pixels);
    return out;
    } catch(const std::exception& e) {throw Unsupported("Field presentation frame "+std::to_string(s.frame)+" Map "+std::to_string(s.mapId)+": "+e.what());}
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
    auto out=renderFieldStory(s,c);
    if(s.work.miniMapMode==1 && !s.fieldSceneReleased && !s.battleOpeningStage)
        out.pixels=fieldZoomPixels(out.pixels,int(s.work.selection[17]));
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
