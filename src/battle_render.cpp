#include "battle_render.h"
#include "artwork_overlay.h"
#include "battle_disappearance.h"
#include "battle_control_draw.h"
#include "effect_sine_table.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace seraph {
namespace {
// An effect can shrink a visible actor through zero. Such a frame has
// no drawable area at our inverse sampler's precision. Leave the effect
// state alone so the actor can expand again on a later tick.
double drawableDeterminant(const std::array<float,6>& m) {
    const double det=double(m[0])*m[3]-double(m[1])*m[2];
    return std::abs(det)<1e-12?0.0:det;
}
}
std::array<float,6> battleActorTransform(float degrees,unsigned facing,std::array<float,2> anchor) {
    if(!std::isfinite(degrees)||std::abs(degrees)>1000000)throw Unsupported("Battle actor rotation outside supported source range");
    if(facing>7)facing=0;
    // MtxAnmCtrl::Draw: Translate, Flip, RotateRad about the original Z axis.
    // matrix44::RotateRad quantizes both sine and cosine through the retail table.
    const float radians=degrees*0.017453292f,angle=radians*57.29578f;
    const auto sine=[](float value){int n=int(value*8.f)%2880;if(n<0)n+=2880;
        if(n<=1440)return originalEffectSineTable[std::size_t(n<=720?n:1440-n)];
        return -originalEffectSineTable[std::size_t(n<2160?n-1440:2880-n)];};
    const float s=sine(angle),c=sine(90.f-angle),fx=facing&1?-1.f:1.f,fy=facing&2?-1.f:1.f;
    if(facing<4)return {fx*c,fy*s,-fx*s,fy*c,anchor[0],anchor[1]};
    const auto f=battleBoostEffectOrientation(int(facing));return {float(f[0])*c+float(f[2])*s,float(f[1])*c+float(f[3])*s,-float(f[0])*s+float(f[2])*c,-float(f[1])*s+float(f[3])*c,anchor[0],anchor[1]};
}
std::array<float,6> battleActorTransform(float degrees,unsigned facing,std::array<float,2> anchor,
    std::array<float,3> scale) {
    for(float value:scale) if(!std::isfinite(value)||std::abs(value)>1000000)
        throw Unsupported("Battle actor scale outside supported source range");
    if(scale[2]!=1)throw Unsupported("Battle actor Z-axis scale is not a supported native 2D transform");
    if(!std::isfinite(anchor[0])||!std::isfinite(anchor[1])||
       std::abs(anchor[0])>1000000||std::abs(anchor[1])>1000000)
        throw Unsupported("Battle actor anchor outside supported source range");
    auto transform=battleActorTransform(degrees,facing,anchor);
    if(scale==std::array<float,3>{1,1,1})return transform;
    // Native Scale is applied after Flip and Z Rotate: premultiply the
    // presentation scale into the rotated/flipped basis columns.
    const double sx=scale[0],sy=scale[1];
    transform[0]=float(double(transform[0])*sx);transform[1]=float(double(transform[1])*sx);
    transform[2]=float(double(transform[2])*sy);transform[3]=float(double(transform[3])*sy);
    if(!std::isfinite(transform[0])||!std::isfinite(transform[1])||
       !std::isfinite(transform[2])||!std::isfinite(transform[3]))
        throw Unsupported("Battle actor affine transform is nonfinite");
    return transform;
}
BattleDrawCommand battleBackgroundDraw(int width,int height,int phase,int timer,std::array<int,2> shake) {
    if(width<=0 || height<=0 || width>32767 || height>32767 || timer<0 || timer>32767)
        throw Unsupported("Battle background extent/timer outside supported source range");
    const float zoom=phase==1?1+std::max(0.0f,std::min(0.25f,float(10-timer)*0.25f/10)):1;
    const auto alpha=phase==1?unsigned(std::min(255,(timer*128)/10+128)):255U;
    const float w=zoom*float(width+4),h=zoom*float(height);
    return {12,-1,0,0,{0,0,width,height},
        {float(int(float(shake[0])+(640-w)*0.5f)),float(int(float(shake[1])+(384-h)*0.5f)),w,h},0xffffff00U|alpha};
}
static void rasterBattleRectangle(ImagePixels& dst,const ImagePixels& src,const BattleDrawCommand& c,
                                  const PaletteColor& palette,bool opaqueSource) {
    if(src.width==0 || src.height==0) return;
    const auto [sx,sy,sw,sh]=c.source;const auto [x,y,w,h]=c.destination;
    if(dst.width<=0 || dst.height<=0 || dst.rgba.size()!=std::size_t(dst.width)*dst.height*4
       || src.width<0 || src.height<0 || src.rgba.size()!=std::size_t(src.width)*src.height*4
       || sx<0 || sy<0 || sw<0 || sh<0 || sx>src.width-sw || sy>src.height-sh || c.flip<0 || c.flip>3)
        throw Unsupported("Battle rectangle exceeds its owned raster");
    for(float n:c.destination) if(!std::isfinite(n) || std::abs(n)>1000000)
        throw Unsupported("Battle rectangle has an unsupported transform");
    if(c.sourceUV){const auto& uv=*c.sourceUV;for(float n:uv)if(!std::isfinite(n))throw Unsupported("Particle texture rectangle has nonfinite coordinates");
        if(uv[0]<0||uv[1]<0||uv[2]<0||uv[3]<0||
           (!c.clampSource&&(uv[0]+uv[2]>float(src.width)||uv[1]+uv[3]>float(src.height))))
            throw Unsupported("Particle texture rectangle exceeds its owned raster");}
    if(w<=0 || h<=0 || (c.sourceUV?((*c.sourceUV)[2]==0||(*c.sourceUV)[3]==0):(sw==0||sh==0))) return;
    const bool flash=palette.blend==0xbe2 && palette.multiply==std::array<float,4>{1,1,1,1}
        && palette.add[3]==1 && (palette.add[0]==0 || palette.add[0]==1)
        && palette.add[1]==palette.add[0] && palette.add[2]==palette.add[0];
    const bool disappearance=palette.blend==0xbe2&&(palette.staticDisappearance||palette.eventBlend);
    if(disappearance)for(unsigned k=0;k<4;++k)if(!std::isfinite(palette.multiply[k])||!std::isfinite(palette.add[k])||palette.multiply[k]<0||palette.multiply[k]>1||palette.add[k]<0||palette.add[k]>1)
        throw Unsupported("Disappearance palette is outside its verified color range");
    if(palette.blend!=0x2100 && !flash && !disappearance) throw Unsupported("Battle raster requires an unported palette blend mode");
    double minx=x,miny=y,maxx=x+w,maxy=y+h,det=1;
    if(c.transform){const auto& m=*c.transform;for(float n:m)if(!std::isfinite(n)||std::abs(n)>1000000)throw Unsupported("Battle actor affine transform outside supported range");
        det=drawableDeterminant(m);
        if(!det)return;
        minx=miny=1e30;maxx=maxy=-1e30;
        for(float px:{x,x+w})for(float py:{y,y+h}){const double xx=double(m[0])*px+double(m[2])*py+m[4],yy=double(m[1])*px+double(m[3])*py+m[5];minx=std::min(minx,xx);maxx=std::max(maxx,xx);miny=std::min(miny,yy);maxy=std::max(maxy,yy);}}
    const int left=int(std::clamp(std::ceil(minx-0.5),0.,double(dst.width))),top=int(std::clamp(std::ceil(miny-0.5),0.,double(dst.height)));
    const int right=int(std::clamp(std::ceil(maxx-0.5),0.,double(dst.width))),bottom=int(std::clamp(std::ceil(maxy-0.5),0.,double(dst.height)));
    if(left>=right||top>=bottom)return;
    if(!(c.color&255U))return;
    // The battlefield tint is one white texel over the complete image.
    // Avoid re-sampling it and repeating three floating point operations
    // per component. Preserve the integer rounding and destination alpha.
    if(!c.transform&&!c.sourceUV&&sw==1&&sh==1&&palette.blend==0x2100&&
       palette.multiply==std::array<float,4>{1,1,1,1}&&
       palette.add[0]==0&&palette.add[1]==0&&palette.add[2]==0){
        const auto* sample=src.rgba.data()+(std::size_t(sy)*src.width+sx)*4;
        const unsigned a=sample[3]*(c.color&255U)/255;
        if(!a)return;
        std::uint8_t ink[4]={0,0,0,255};
        for(unsigned k=0;k<3;++k)ink[k]=std::uint8_t(sample[k]*((c.color>>(24-8*k))&255U)/255);
        auto* first=dst.rgba.data()+(std::size_t(top)*dst.width+left)*4;
        const std::size_t pitch=std::size_t(dst.width)*4,bytes=std::size_t(right-left)*4;
        if(a==255){
            std::memcpy(first,ink,4);
            for(std::size_t filled=4;filled<bytes;filled*=2)
                std::memcpy(first+filled,first,std::min(filled,bytes-filled));
            for(int j=1;j<bottom-top;++j)std::memcpy(first+j*pitch,first,bytes);
        }else{
            unsigned base[4];
            for(unsigned k=0;k<4;++k)base[k]=ink[k]*a+127;
            for(int j=0;j<bottom-top;++j){
                auto* p=first+j*pitch;
                for(std::size_t i=0;i<bytes;i+=4)
                    for(unsigned k=0;k<4;++k)p[i+k]=std::uint8_t((base[k]+p[i+k]*(255-a))/255);
            }
        }
        return;
    }
    // Axis-aligned, untinted draws (including ordinary battle backgrounds)
    // reuse the same horizontal samples on every row.
    if(!c.transform&&!c.sourceUV&&(c.color>>8)==0xffffffU&&palette.blend==0x2100&&
        palette.multiply==std::array<float,4>{1,1,1,1}&&palette.add[0]==0&&palette.add[1]==0&&palette.add[2]==0){
        std::vector<std::size_t> columns(right-left);
        for(int column=left;column<right;++column){
            const int u=std::clamp(int((float(column)+0.5f-x)*float(sw)/w),0,sw-1);
            columns[column-left]=std::size_t(sx+(c.flip&1?sw-1-u:u))*4;
        }
        const unsigned opacity=c.color&255U;
        if(opaqueSource&&opacity==255&&!(c.flip&1)){
            // Battle backgrounds normally stretch only four pixels. Coalesce
            // consecutive source samples and copy those spans whole.
            struct Span {std::size_t source,output,size;};
            std::vector<Span> spans;
            for(std::size_t i=0;i<columns.size();++i){
                if(!spans.empty()&&columns[i]==spans.back().source+spans.back().size)spans.back().size+=4;
                else spans.push_back({columns[i],i*4,4});
            }
            if(spans.size()*4<columns.size()){
                for(int row=top;row<bottom;++row){
                    const int v=std::clamp(int((float(row)+0.5f-y)*float(sh)/h),0,sh-1);
                    const auto* source=src.rgba.data()+std::size_t(sy+(c.flip&2?sh-1-v:v))*src.width*4;
                    auto* pixel=dst.rgba.data()+(std::size_t(row)*dst.width+left)*4;
                    for(const auto& span:spans)std::memcpy(pixel+span.output,source+span.source,span.size);
                }
                return;
            }
        }
        for(int row=top;row<bottom;++row){
            const int v=std::clamp(int((float(row)+0.5f-y)*float(sh)/h),0,sh-1);
            const auto* source=src.rgba.data()+std::size_t(sy+(c.flip&2?sh-1-v:v))*src.width*4;
            auto* pixel=dst.rgba.data()+(std::size_t(row)*dst.width+left)*4;
            for(const auto offset:columns){
                const auto* sample=source+offset;
                if(sample[3]==255&&opacity==255){
                    std::memcpy(pixel,sample,4);
                    pixel+=4;
                    continue;
                }
                const unsigned alpha=unsigned(sample[3])*opacity/255;
                if(alpha){
                    const unsigned inverse=255-alpha;
                    for(unsigned k=0;k<3;++k)pixel[k]=std::uint8_t((sample[k]*alpha+pixel[k]*inverse+127)/255);
                    pixel[3]=std::uint8_t(alpha+(unsigned(pixel[3])*inverse+127)/255);
                }
                pixel+=4;
            }
        }
        return;
    }
    const auto inkFor=[&](unsigned value,unsigned k){
        const unsigned tint=(c.color>>(24-8*k))&255U;
        // BindTexture puts multiply*tint in the GL_BLEND environment color
        // and add in the primary color: add*(1-texel)+multiply*tint*texel.
        return disappearance?unsigned(std::clamp(float(255-value)*palette.add[k]+float(value)*palette.multiply[k]*(float(tint)/255.f),0.f,255.f))
            : flash ? unsigned((255-value)*palette.add[k])+unsigned(value)*tint/255
            : unsigned(std::clamp(float(value)*palette.multiply[k]+255*palette.add[k],0.0f,255.0f))*tint/255;
    };
    // Large scaled enemies and palette effects. Keep the original operation
    // order even for inverse sampling at fractional pixel boundaries.
    if(!c.sourceUV&&(!c.transform||((*c.transform)[1]==0&&(*c.transform)[2]==0))&&
       std::size_t(right-left)*(bottom-top)>=1024){
        std::uint16_t table[4][256];
        for(unsigned i=0;i<256;++i){
            table[3][i]=std::uint16_t(unsigned(std::clamp(float(i)*palette.multiply[3],0.f,255.f))*(c.color&255U)/255);
            for(unsigned k=0;k<3;++k)table[k][i]=std::uint16_t(inkFor(i,k));
        }
        const auto sample=[&](int p,int axis){
            float local=float(p)+0.5f;
            const float start=c.destination[axis],extent=c.destination[axis+2];
            if(c.transform){
                const auto& m=*c.transform;
                local=float(m[axis?0:3]*double(local-m[4+axis])/det);
                if(local<start||local>=start+extent)return -1;
            }
            const int length=c.source[axis+2];
            const int index=std::clamp(int((local-start)*float(length)/extent),0,length-1);
            return c.source[axis]+((c.flip&(1<<axis))?length-1-index:index);
        };
        std::vector<int> columns(right-left);
        for(int i=left;i<right;++i)columns[i-left]=sample(i,0);
        for(int j=top;j<bottom;++j){
            const int v=sample(j,1);if(v<0)continue;
            const auto* row=src.rgba.data()+std::size_t(v)*src.width*4;
            auto* p=dst.rgba.data()+(std::size_t(j)*dst.width+left)*4;
            if(opaqueSource&&!c.transform&&table[3][255]==255){
                for(int u:columns){
                    const auto* t=row+std::size_t(u)*4;
                    for(unsigned k=0;k<3;++k)p[k]=std::uint8_t(table[k][t[k]]);
                    p[3]=255;p+=4;
                }
                continue;
            }
            for(int u:columns){
                if(u>=0){
                    const auto* t=row+std::size_t(u)*4;
                    const unsigned a=table[3][t[3]];
                    if(a){
                        for(unsigned k=0;k<3;++k)p[k]=std::uint8_t((table[k][t[k]]*a+p[k]*(255-a)+127)/255);
                        p[3]=std::uint8_t(a+(p[3]*(255-a)+127)/255);
                    }
                }
                p+=4;
            }
        }
        return;
    }
    for(int row=top;row<bottom;++row) for(int column=left;column<right;++column) {
        float localx=float(column)+0.5f,localy=float(row)+0.5f;
        if(c.transform){const auto& m=*c.transform;const double dx=localx-m[4],dy=localy-m[5];localx=float((m[3]*dx-m[2]*dy)/det);localy=float((-m[1]*dx+m[0]*dy)/det);
            if(localx<x||localy<y||localx>=x+w||localy>=y+h)continue;}
        int u,v;
        if(c.sourceUV){const auto& uv=*c.sourceUV;float px=(localx-x)*uv[2]/w,py=(localy-y)*uv[3]/h;
            if(c.flip&1)px=uv[2]-px;if(c.flip&2)py=uv[3]-py;
            u=int(std::clamp(uv[0]+px,0.f,float(src.width-1)));v=int(std::clamp(uv[1]+py,0.f,float(src.height-1)));
        }else{u=std::clamp(int((localx-x)*float(sw)/w),0,sw-1);v=std::clamp(int((localy-y)*float(sh)/h),0,sh-1);
            if(c.flip&1)u=sw-1-u;if(c.flip&2)v=sh-1-v;u+=sx;v+=sy;}
        const auto from=(std::size_t(v)*src.width+u)*4,to=(std::size_t(row)*dst.width+column)*4;
        const unsigned alpha=unsigned(std::clamp(float(src.rgba[from+3])*palette.multiply[3],0.0f,255.0f))*(c.color&255U)/255;
        for(unsigned k=0;k<3;++k) {
            const auto ink=inkFor(src.rgba[from+k],k);
            dst.rgba[to+k]=std::uint8_t((ink*alpha+dst.rgba[to+k]*(255-alpha)+127)/255);
        }
        dst.rgba[to+3]=std::uint8_t(alpha+(unsigned(dst.rgba[to+3])*(255-alpha)+127)/255);
    }
}
void drawBattleRectangle(ImagePixels& dst,const ImagePixels& src,const BattleDrawCommand& c,const PaletteColor& palette) {
    rasterBattleRectangle(dst,src,c,palette,false);
}
std::optional<BattleDrawCommand> battleParticleDraw(const ParticleImage& image,bool clampSource){
    const auto p=image.view();const auto texture=p.u64(0x1a8);if(p.i32(0x20)<1||p.i32(0x1c)!=1||!texture)return {};
    if(texture<20||texture>35)throw Unsupported("Particle drawing requires its original monster image owner");
    const float width=particleReal(p,0x1c0),height=particleReal(p,0x1c4);std::uint32_t color=0;
    for(unsigned k=0;k<4;++k){const float value=particleReal(p,0xfc+24*k);if(!std::isfinite(value)||value<0||value>1)throw Unsupported("Particle color exceeds its verified finite range");color|=std::uint32_t(value*255.f)<<(24-8*k);}
    BattleDrawCommand command{int(texture-1),-1,0,0,{}, {particleReal(p,0x24)-width*0.5f,particleReal(p,0x3c)-height*0.5f,width,height},color};
    command.sourceUV=std::array<float,4>{particleReal(p,0x1b8),particleReal(p,0x1bc),particleReal(p,0x1b0),particleReal(p,0x1b4)};
    command.clampSource=clampSource;return command;
}
std::vector<BattleDrawCommand> battleModelDraw(const BattlePlayerModel& model,std::array<float,2> anchor,std::uint32_t facing) {
    std::vector<BattleDrawCommand> out;if(!model.visible) return out;
    if(model.disintegration)anchor[0]+=model.disintegration->offsetX;
    // Original Flip transforms only1..7. Effect-facing8/9 are identity.
    if(facing>7) facing=0;
    const auto transform=battleActorTransform(model.presentation.rotation,facing,anchor,model.presentation.scale);
    if(!drawableDeterminant(transform))return out;
    const bool transformed=transform[0]!=(facing&1?-1.f:1.f)||transform[1]!=0||transform[2]!=0||transform[3]!=(facing&2?-1.f:1.f);
    const auto multiply=[&](std::uint32_t color) {
        std::uint32_t result=0;
        for(unsigned shift:{24U,16U,8U,0U}) result|=((color>>shift&255U)*(model.presentation.color>>shift&255U)/255U)<<shift;
        return result;
    };
    if(model.singleImage) {
        if(model.textures.empty() || model.textures[0]<0) return out;
        for(float n:model.box) if(!std::isfinite(n) || n<=0 || n>32767)
            throw Unsupported("Battle static model has an unsupported box");
        const float height=model.disintegration?model.disintegration->height:model.box[1];
        if(height<=0)return out;
        const int w=int(model.box[0]),h=int(height);
        out.push_back({model.textures[0],-1,model.objectPriority,int(facing),{0,0,w,h},
            {anchor[0]-model.box[0]*0.5f,anchor[1]-height*0.5f,model.box[0],height},model.presentation.color});
        if(model.disintegration)out.back().source[1]=int(model.disintegration->top);
        if(transformed){auto& c=out.back();c.destination[0]=-model.box[0]*.5f;c.destination[1]=-height*.5f;c.flip=0;c.transform=transform;}
        return out;
    }
    if(!model.data || model.clock.sequence<0 || std::size_t(model.clock.sequence)>=model.data->sequences.size()) return out;
    const auto& sequence=model.data->sequences[std::size_t(model.clock.sequence)];
    const auto& key=sequence.keys.at(animationKeyAt(sequence,model.clock.tick()));
    for(const auto& part:key.parts) {
        if(part.sprite<0 || std::size_t(part.sprite)>=model.data->frames.size()) continue;
        if(part.rotation!=0) throw Unsupported("Battle raster requires rotated animation parts");
        const auto& r=model.data->frames[std::size_t(part.sprite)];
        if(r.texture>=model.textures.size()) throw Unsupported("Battle sprite texture has no controller binding");
        if(part.flip<0 || part.flip>3) throw Unsupported("Battle sprite has an unsupported flip");
        float x=float(part.x),y=float(part.y);
        if(facing&1) x=-x-float(r.width);
        if(facing&2) y=-y-float(r.height);
        out.push_back({model.textures[r.texture],-1,model.objectPriority,part.flip^int(facing),
            {int(r.x),int(r.y),int(r.width),int(r.height)},
            {anchor[0]+x,anchor[1]+y,float(r.width),float(r.height)},multiply(part.color)});
        if(transformed){auto& c=out.back();c.destination[0]=float(part.x);c.destination[1]=float(part.y);c.flip=part.flip;c.transform=transform;}
    }
    return out;
}
BattleRenderAssets prepareBattleRenderAssets(const std::filesystem::path& root,const BattleState& battle) {
    const int id=battle.view().i32(0x7dc8),palette=battle.view().i32(0x7dcc);
    // This is UI-owned preparation, not InitBtl's later texture12 load.
    return {id,palette,loadFieldImage(root,"btlbg",id,palette)};
}
BattleRenderAssets prepareBattleRenderAssets(const FieldStoryRuntime& s) {
    const std::array<int,2> key{s.battle.view().i32(0x7dc8),s.battle.view().i32(0x7dcc)};
    if(!s.battleInit.backgroundCompleted || !s.resources.battleBackground()
       || (s.resources.battleBackgroundKey()!=key && !s.resources.battleBackgroundFromScript()) || !s.resources.palette.controllers.texture(12).valid)
        throw Unsupported("Battle art needs the installed native background owner");
    return {key[0],key[1],*s.resources.battleBackground()};
}
static BattleRenderImage renderBattleScene(const FieldStoryRuntime& s,const BattleRenderAssets* assets,BattleRenderMode mode,
                                          BattleRenderImage out={}) {
    const std::array<int,2> key{s.battle.view().i32(0x7dc8),s.battle.view().i32(0x7dcc)};
    if(s.battleGame.current!=4 || !s.battleScene.initialized || !s.scene.effects
       || (assets && key!=std::array<int,2>{assets->background,assets->palette}))
        throw Unsupported("Battle drawing requires the real matching encounter owners");
    out.actors.clear();
    out.commands.clear();
    out.pixels.width=640;
    out.pixels.height=384;
    out.pixels.rgba.resize(640*384*4);
    if(s.battleEnd.completed) {
        // The frame is retained after disposal, before ChangeMainFunc/MainDraw.
        // Preserve the completed opaque ending layer without borrowing freed
        // images or claiming that a destination field has already been drawn.
        const auto color=battleScreenColor(s.battle,0xa8);
        if(!color || (*color&255U)!=255U) throw Unsupported("Retained battle ending requires its previous presentation frame");
        for(std::size_t i=0;i<out.pixels.rgba.size();i+=4) {
            out.pixels.rgba[i]=std::uint8_t(*color>>24);out.pixels.rgba[i+1]=std::uint8_t(*color>>16);
            out.pixels.rgba[i+2]=std::uint8_t(*color>>8);out.pixels.rgba[i+3]=255;
        }
        return out;
    }
    if(mode==BattleRenderMode::sceneVisibility && s.battle.view().i32(0x6de8)==0) {
        // Original BattleSceneDraw state0 only fills white. Setup inspection is
        // separately labelled and may inspect the already active model owners.
        std::fill(out.pixels.rgba.begin(),out.pixels.rgba.end(),255);return out;
    }
    if(mode==BattleRenderMode::sceneVisibility)
        throw Unsupported("BattleSceneDraw requires original battle HUD/menu/status presentation");
    const FieldImage* background=assets?&assets->image:nullptr;
    if(s.battleInit.backgroundCompleted) {
        if(!s.resources.battleBackground() || !s.resources.palette.controllers.texture(12).valid
           || (s.resources.battleBackgroundKey()!=key && !s.resources.battleBackgroundFromScript()))
            throw Unsupported("Battle drawing lost native background ownership");
        background=&*s.resources.battleBackground();
    }
    if(!background)throw Unsupported("Battle drawing requires the installed native background");
    const auto size=background->logicalSize.value_or(std::array<int,2>{background->pixels.width,background->pixels.height});
    // Converted PNGs supply desktop presentation extents, not recovered ICP metadata.
    auto bg=battleBackgroundDraw(size[0],size[1],s.battle.view().i32(0x6de8),s.battle.view().i32(0x6df0),
        s.battle.view().u32(0xe4)&1?std::array<int,2>{s.battle.view().i32(0xe8),s.battle.view().i32(0xec)}:std::array<int,2>{});
    const auto& pixels=artworkPixels(*background);
    const bool opaque=s.battleInit.backgroundCompleted&&s.resources.battleBackgroundOpaque()&&(&pixels==&background->pixels);
    const auto& palette=s.resources.palette.controllers.texture(12).color;
    const auto& bounds=bg.destination;
    // The usual full-coverage background overwrites the entire canvas.
    // Shakes, translucent entrances and alternate art still need opaque black.
    if(!opaque||palette.multiply[3]!=1||(bg.color&255U)!=255||
       bounds[0]>0||bounds[1]>0||bounds[0]+bounds[2]<640||bounds[1]+bounds[3]<384){
        auto& bytes=out.pixels.rgba;
        bytes[0]=bytes[1]=bytes[2]=0;bytes[3]=255;
        for(std::size_t n=4;n<bytes.size();n*=2)
            std::memcpy(bytes.data()+n,bytes.data(),std::min(n,bytes.size()-n));
    }
    rasterBattleRectangle(out.pixels,pixels,bg,palette,opaque);
    out.commands.push_back(bg);
    // DrawBtlBg draws both direct controllers in slot order, before its tint
    // and before BattleDraw installs the back-attack matrix.
    for(const auto offset:{0x28U,0x30U}) if(const auto handle=s.battle.view().u64(offset)) {
        if(handle>s.scene.effects->controllers.size())
            throw Unsupported("Invalid battle background effect draw controller");
        const int id=int(handle-1);
        const auto binding=s.battleEffects.bindings.find(id);
        if(binding==s.battleEffects.bindings.end()||binding->second.managerExec||!s.scene.effects->controllers.at(id).data)
            throw Unsupported("Battle background drawing requires its direct effect owner");
        s.battleEffects.draw(id,out.pixels,*s.scene.effects,s.resources);
    }
    // DrawBtlBg owns the magic screen layer at+50 before any actors/effects.
    // It must not tint the later party UI or be applied a second time there.
    if(const auto rgba=battleScreenColor(s.battle,0x50)){
        const ImagePixels white{1,1,{255,255,255,255}};
        const BattleDrawCommand tint{-1,-1,0,0,{0,0,1,1},{0,0,640,384},*rgba};
        drawBattleRectangle(out.pixels,white,tint);out.commands.push_back(tint);
    }
    validateBattleParticles(*s.scene.effects);
    for(int id:s.scene.effects->particlePool.used){
        const auto& particle=s.scene.effects->particles[id];
        auto command=battleParticleDraw(particle.image,particle.bossFragment);
        if(!command)continue;
        const auto& image=s.resources.battleEnemies().at(std::size_t(command->texture-19));
        if(!image||!s.resources.palette.controllers.texture(command->texture).valid)throw Unsupported("Disappearance particle lost its borrowed image owner");
        if(s.battle.view().u32(0x7de8)&4U){command->destination[0]=490-command->destination[0]-command->destination[2];command->flip^=1;}
        drawBattleRectangle(out.pixels,artworkPixels(*image),*command,s.resources.palette.controllers.texture(command->texture).color);out.commands.push_back(*command);
    }
    struct Actor {unsigned slot;int object,priority,effect=-1;};std::vector<Actor> order;
    for(int object:s.scene.effects->objectPool.used) for(unsigned slot=0;slot<13;++slot) {
        const auto a=s.battle.actor(slot);if(!a.u8(0) || a.u64(0x648)!=std::uint64_t(object)+1) continue;
        bool complete=false,active=false;
        if(slot<5) {
            const auto& p=s.battleInit.object(slot);
            if(p && p->actorSlot==int(slot) && p->index==object) {complete=p->complete;active=p->active;}
        } else {
            const auto& e=s.battleEnemies.objects[slot-5];
            if(e && e->actorSlot==int(slot) && e->index==object) {complete=e->complete;active=e->active;}
        }
        if(!complete) throw Unsupported("Battle drawing has an incomplete native object binding");
        if(active) order.push_back({slot,object,s.battleModels[slot].objectPriority});
    }
    s.battleEffects.checkAnimations(*s.scene.effects);
    for(int id:s.scene.effects->active) {
        const auto& c=s.scene.effects->controllers.at(id);
        const auto binding=s.battleEffects.bindings.find(id);
        if(binding==s.battleEffects.bindings.end()) throw Unsupported("Battle drawing has an unconnected effect owner");
        if(c.active&&binding->second.managerExec) order.push_back({0,-1,c.drawOrder,id});
    }
    // MtxSpriteManager uses strict less-than: preserve pool order on equal priorities.
    std::stable_sort(order.begin(),order.end(),[](const auto& a,const auto& b){return a.priority<b.priority;});
    for(const auto& entry:order) {
        if(entry.effect>=0) {
            // BattleDraw (libjniproxy c:65470) draws effects inside the same back-attack matrix as the actors.
            s.battleEffects.draw(entry.effect,out.pixels,*s.scene.effects,s.resources,(s.battle.view().u32(0x7de8)&4U)!=0);continue;
        }
        const auto a=s.battle.actor(entry.slot);const auto& object=s.scene.effects->objects.at(std::size_t(entry.object));
        std::array<float,2> anchor{object.x,object.y};
        if(s.battleModels[entry.slot].presentation.valid) {
            const auto& position=s.battleModels[entry.slot].presentation.position;anchor={position[0],position[1]};
        }
        if(mode==BattleRenderMode::setupInspection && !s.battleAppearance.completed) {
            anchor={float(a.i32(0x63c)),float(a.i32(0x640))};
            // Stationary preview of the FFL base layout. Does not execute
            // SetPlayerBasePos/AppearBtlCharacter or assume script1000 has run.
            if(a.i32(0x14)==0) anchor[0]=float((a.i32(0xa0)?412:400)+int(entry.slot)*12);
        }
        const auto& model=s.battleModels[entry.slot];
        const auto facing=model.presentation.valid?model.presentation.flip:
            s.battleAppearance.completed?model.placement.flip:std::uint32_t((a.u32(0xbc)&0x8000)!=0);
        auto commands=battleModelDraw(model,anchor,facing);
        bool drawn=false;
        for(auto& cmd:commands) {
            cmd.actor=int(entry.slot);
            if(s.battle.view().u32(0x7de8)&4) {if(cmd.transform){auto& m=*cmd.transform;m[0]=-m[0];m[2]=-m[2];m[4]=490-m[4];}else{cmd.destination[0]=490-cmd.destination[0]-cmd.destination[2];cmd.flip^=1;}}
            const FieldImage* image=nullptr;
            if(cmd.texture>=14 && cmd.texture<19) {const auto& p=s.resources.battleCharacters()[std::size_t(cmd.texture-14)];if(p) image=&*p;}
            else if(cmd.texture>=19 && cmd.texture<35) {const auto& p=s.resources.battleEnemies()[std::size_t(cmd.texture-19)];if(p) image=&*p;}
            else throw Unsupported("Battle drawing has an unsupported texture owner");
            if(image && s.resources.palette.controllers.texture(cmd.texture).valid) {
                drawBattleRectangle(out.pixels,artworkPixels(*image),cmd,s.resources.palette.controllers.texture(cmd.texture).color);drawn=true;
            }
            out.commands.push_back(cmd);
        }
        if(drawn) out.actors.push_back(entry.slot);
    }
    if(s.resources.systemNumberImage())for(unsigned slot=0;slot<13;++slot){const auto& model=s.battleModels[slot];
        const auto a=s.battle.actor(slot);const auto handle=a.u64(0x648);if(!a.u8(0)||!handle||handle>s.scene.effects->objects.size())continue;
        const auto& object=s.scene.effects->objects[std::size_t(handle-1)];const auto position=model.presentation.valid?std::array<float,2>{model.presentation.position[0],model.presentation.position[1]}:std::array<float,2>{object.x,object.y};
        for(auto cmd:battleDoomNumberDraw(a,s.battle.view().u32(0x7de8),model.visible,position,model.box,model.statusOffsetY)){
            drawBattleRectangle(out.pixels,artworkPixels(*s.resources.systemNumberImage()),cmd,s.resources.palette.controllers.texture(2).color);out.commands.push_back(cmd);}
    }
    if(mode==BattleRenderMode::startupInspection) {
        const unsigned alpha=battleFadeWhiteAlpha(s.battle);
        if(alpha) {
            const ImagePixels white{1,1,{255,255,255,255}};
            const BattleDrawCommand fade{-1,-1,0,0,{0,0,1,1},{0,0,640,384},0xffffff00U|alpha};
            drawBattleRectangle(out.pixels,white,fade);out.commands.push_back(fade);
        }
    }
    return out;
}
BattleRenderImage renderBattleStory(const FieldStoryRuntime& s,const BattleRenderAssets& assets,BattleRenderMode mode) {
    return renderBattleScene(s,&assets,mode);
}
BattleRenderImage renderBattleStory(const FieldStoryRuntime& s,BattleRenderMode mode) {
    return renderBattleScene(s,nullptr,mode);
}
BattleRenderImage renderBattleStory(const FieldStoryRuntime& s,BattleRenderMode mode,BattleRenderImage previous) {
    return renderBattleScene(s,nullptr,mode,std::move(previous));
}
}
