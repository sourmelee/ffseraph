#pragma once
// The canvas FFSeraph's pages are drawn on with SDL: windows in the three
// menu looks (ui_look.h), text in the fonts that lie beside the program with
// the pictures of keys and buttons in it, the pointing hand or the highlight
// bar, pictures and scenes. A platform header (docs/MODULES.md): it stood in
// the game shell (linux_desktop.cpp) and stands here so that the pages of
// game modules are drawn by the same code. It names nothing of a game.
//
// It lies in an unnamed namespace, as it did there: each of the two program
// files that include it (the shell, and the window of game modules) has its
// own copy, and the shell compiles to what it was.
#include "button_pictures.h"
#include "console_runtime.h"
#include "device_layout.h"
#include "field_frame.h"
#include "image_assets.h"
#include "menu_motion.h"
#include "pixel_text.h"
#include "presentation.h"
#include "preview_window_colors.h"
#include "text_fit.h"
#include "text_utf8.h"
#include "ui_look.h"
#include <SDL.h>
#include <SDL_ttf.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <map>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace seraph {
namespace {
namespace fs=std::filesystem;
using Rect=std::array<int,4>;
constexpr std::uint32_t ink=0xf0f5ffff,muted=0xa9bed4ff,accent=0xffe399ff;

template<class T,void(*Release)(T*)> using Owned=std::unique_ptr<T,decltype(Release)>;
template<class T> T* checked(T* value){if(!value)throw std::runtime_error(SDL_GetError());return value;}
void check(int result){if(result<0)throw std::runtime_error(SDL_GetError());}
Rect rect(PixelRect r){return {r.x,r.y,r.width,r.height};}
SDL_Color color(std::uint32_t c){return {Uint8(c>>24),Uint8(c>>16),Uint8(c>>8),Uint8(c)};}

class Canvas {
    using Font=Owned<TTF_Font,TTF_CloseFont>;
    using Texture=Owned<SDL_Texture,SDL_DestroyTexture>;
    struct Label {Texture texture;int width,height,face;};
    // The fonts: 0 is PixelMplus12, the reference every layout is measured
    // for; the others are the player's choices (Options, Graphics, Font).
    struct Face {fs::path path;int pixels;std::string name;Font font{nullptr,TTF_CloseFont};};
#ifdef __vita__
    // FreeType seeks repeatedly when the HUD or a dialogue adds a glyph.
    // Keep the backing buffers alive until all the faces have closed.
    std::map<fs::path,Bytes> fontData_;
#endif
    std::vector<Face> faces_;
    int face_=0,referenceHeight_=0;
    SDL_Renderer* renderer_;
    fs::path fontPath_;
    struct HandAt {float x,y,scale;};
    std::vector<HandAt> hands_;
    const ImagePixels* hand_=nullptr;
    bool handMode_=false;
    Font font_{nullptr,TTF_CloseFont};
    std::map<std::pair<std::string,std::uint32_t>,Label> labels_;
    Texture scene_{nullptr,SDL_DestroyTexture};
    // SDL's Vita renderer loses its clip area when a texture is destroyed
    // while the frame still uses it, and then draws nothing more. The Wii U's
    // waits for the graphics chip each time. Textures are kept on both until
    // the next frame starts.
    std::vector<Texture> retired_;
    void retire(Texture&& texture){
        if constexpr(consolePlatform()==ConsolePlatform::vita||consolePlatform()==ConsolePlatform::wiiu){
            if(texture)retired_.push_back(std::move(texture));
        }
        else texture.reset();
    }
    Texture gradient_{nullptr,SDL_DestroyTexture};
    WindowCorners gradientColors_{};
    static constexpr int gradientSize=32;
    static constexpr bool handheld=consolePlatform()==ConsolePlatform::nintendo3ds;
    // SDL's software renderer blends opaque fills and filters every window
    // interior again for each frame, so both are avoided there.
    bool software_=false;
    Uint32 windowFormat_=SDL_PIXELFORMAT_UNKNOWN,sceneFormat_=SDL_PIXELFORMAT_UNKNOWN;
    std::array<SDL_Color,gradientSize*gradientSize> gradientPixels_{};
    std::map<std::pair<int,int>,Texture> panelInteriors_;
    SDL_BlendMode drawBlend_=SDL_BLENDMODE_BLEND;
#ifdef __3DS__
    Texture compactScene_{nullptr,SDL_DestroyTexture};
    int compactWidth_=0,compactHeight_=0;
#endif
    int sceneWidth_=0,sceneHeight_=0;
    double originX_=0,originY_=0,scale_=1;
    // Re-flow: design positions and sizes stretch by (kx, ky) to fill the
    // space, while glyphs and images keep their whole-pixel size.
    double kx_=1,ky_=1;
    PixelRect clip_;
    bool stretched()const{return kx_!=1||ky_!=1;}
    SDL_FRect physical(Rect area)const{
        if(stretched()){
            const double x0=std::round(originX_+area[0]*kx_*scale_),y0=std::round(originY_+area[1]*ky_*scale_);
            const double x1=std::round(originX_+(area[0]+area[2])*kx_*scale_),y1=std::round(originY_+(area[1]+area[3])*ky_*scale_);
            return {float(x0),float(y0),float(x1-x0),float(y1-y0)};
        }
        return {float(originX_+area[0]*scale_),float(originY_+area[1]*scale_),
            float(area[2]*scale_),float(area[3]*scale_)};
    }
    void applyClip(PixelRect area){
        const SDL_Rect box{area.x,area.y,area.width,area.height};
        check(SDL_RenderSetClipRect(renderer_,&box));
    }
    void drawColor(SDL_Color c){
        const auto blend=software_&&c.a==255?SDL_BLENDMODE_NONE:SDL_BLENDMODE_BLEND;
        if(blend!=drawBlend_){
            check(SDL_SetRenderDrawBlendMode(renderer_,blend));
            drawBlend_=blend;
        }
        check(SDL_SetRenderDrawColor(renderer_,c.r,c.g,c.b,c.a));
    }
#ifdef __3DS__
    bool drawCompactScene(const ImagePixels& pixels,SDL_FRect physical){
        const SDL_Rect frame{int(physical.x),int(physical.y),int(physical.w),int(physical.h)};
        if(frame.w<=0||frame.h<=0||pixels.width<frame.w||pixels.height<frame.h||
           pixels.rgba.empty())
            return false;
        SDL_Rect clip{},dest{};
        SDL_RenderGetClipRect(renderer_,&clip);
        if(!SDL_IntersectRect(&frame,&clip,&dest)||dest.w>400||dest.h>240||
           windowFormat_!=SDL_PIXELFORMAT_RGBA8888)
            return false;
        if(!compactScene_||compactWidth_!=dest.w||compactHeight_!=dest.h){
            compactScene_.reset(checked(SDL_CreateTexture(renderer_,SDL_PIXELFORMAT_RGBA8888,SDL_TEXTUREACCESS_STREAMING,dest.w,dest.h)));
            compactWidth_=dest.w;
            compactHeight_=dest.h;
        }
        // Match SDL's 16.16 pixel-center sampler. Shrink and convert to
        // framebuffer byte order in one pass so SDL can copy opaque rows.
        const auto stepX=(std::uint32_t(pixels.width)<<16)/frame.w;
        const auto stepY=(std::uint32_t(pixels.height)<<16)/frame.h;
        std::array<std::size_t,400> columns;
        for(int x=0;x<dest.w;++x)columns[x]=4*((stepX/2+(x+dest.x-frame.x)*stepX)>>16);
        void* buffer=nullptr;
        int pitch=0;
        check(SDL_LockTexture(compactScene_.get(),nullptr,&buffer,&pitch));
        auto* output=static_cast<std::uint8_t*>(buffer);
        unsigned alpha=255;
        for(int y=0;y<dest.h;++y){
            const auto row=(stepY/2+(y+dest.y-frame.y)*stepY)>>16;
            const auto* source=pixels.rgba.data()+std::size_t(row)*pixels.width*4;
            if(dest.w==400&&frame.w==400&&pixels.width==640&&
               ((reinterpret_cast<std::uintptr_t>(source)|reinterpret_cast<std::uintptr_t>(output))&3)==0){
                // Five contiguous stores per eight source pixels. Tell the
                // ARM compiler these copies are aligned word transfers.
                const auto* in=static_cast<const std::uint8_t*>(__builtin_assume_aligned(source,4));
                auto* to=static_cast<std::uint8_t*>(__builtin_assume_aligned(output,4));
                for(int block=0;block<80;++block,in+=32){
                    for(int offset:compactSamples){
                        std::uint32_t word;
                        std::memcpy(&word,in+offset*4,4);
                        alpha&=word>>24;
                        word=__builtin_bswap32(word);
                        std::memcpy(to,&word,4);to+=4;
                    }
                }
                output+=pitch;
                continue;
            }
            for(int x=0;x<dest.w;++x){
                std::uint32_t word;
                std::memcpy(&word,source+columns[x],4);
                alpha&=word>>24;
                word=__builtin_bswap32(word);
                std::memcpy(output+4*x,&word,4);
            }
            output+=pitch;
        }
        SDL_UnlockTexture(compactScene_.get());
        // Scripted effects can leave transparent pixels. In that case SDL
        // still owns the original scaled blend and its rounding.
        if(alpha!=255)return false;
        check(SDL_SetTextureBlendMode(compactScene_.get(),SDL_BLENDMODE_NONE));
        check(SDL_RenderCopy(renderer_,compactScene_.get(),nullptr,&dest));
        return true;
    }
#endif
    // The part of a picture that shows, and whether all of it is solid.
    struct Visible {SDL_Rect area{0,0,0,0};bool solid=true;};
    static Visible visible(const ImagePixels& pixels){
        const std::uint32_t alpha=SDL_BYTEORDER==SDL_LIL_ENDIAN?0xff000000U:0xffU;
        const auto at=[&](int x,int y){
            std::uint32_t word;
            std::memcpy(&word,pixels.rgba.data()+(std::size_t(y)*pixels.width+x)*4,4);
            return word&alpha;
        };
        int left=pixels.width,right=0,top=pixels.height,bottom=0;
        std::uint32_t every=alpha;
        for(int y=0;y<pixels.height;++y){
            std::uint32_t any=0;
            for(int x=0;x<pixels.width;++x){const auto a=at(x,y);any|=a;every&=a;}
            if(!any)continue;
            top=std::min(top,y);bottom=y+1;
            for(int x=0;x<left;++x)if(at(x,y)){left=x;break;}
            for(int x=pixels.width;x>right;--x)if(at(x-1,y)){right=x;break;}
        }
        if(top>=bottom)return {{0,0,0,0},false};
        return {{left,top,right-left,bottom-top},every==alpha};
    }
    // PixelMplus12 is a 12 px bitmap design. Text is rasterized only at
    // 12 px and enlarged by a whole number of screen pixels per font pixel,
    // the size closest to the one asked for, so every glyph keeps its shape
    // at any window size (integer nearest-neighbour, like the game art).
    static constexpr int fontPixels=pixelFontPixels;
    TTF_Font* openFace(const fs::path& path,int pixels){
#ifdef __vita__
        auto& bytes=fontData_[path];
        if(bytes.data.empty()){
            try{bytes=Bytes::load(path);}
            catch(const std::runtime_error& e){SDL_SetError("%s",e.what());return nullptr;}
        }
        auto* stream=SDL_RWFromConstMem(bytes.data.data(),int(bytes.data.size()));
        auto* font=stream?TTF_OpenFontRW(stream,1,pixels):nullptr;
#else
        auto* font=TTF_OpenFont(path.u8string().c_str(),pixels); // SDL takes UTF-8 paths on every platform
#endif
        if(font)TTF_SetFontHinting(font,TTF_HINTING_MONO);
        return font;
    }
    // The reference font.
    TTF_Font* font(){
        if(!font_){
            font_.reset(checked(openFace(fontPath_,fontPixels)));
            referenceHeight_=TTF_FontHeight(font_.get());
        }
        return font_.get();
    }
    TTF_Font* font(int face){return face>0&&face<int(faces_.size())?faces_[std::size_t(face)].font.get():font();}
    // Whether a font has every character of `value`. The Greek letters of
    // PixelMplus12 are the slanted ones of formulas, without accents, so they
    // do not count.
    bool covers(int face,const std::string& value){
        auto* with=font(face);
        for(std::size_t i=0;i<value.size();){
            const auto lead=static_cast<unsigned char>(value[i]);
            const int length=lead<0x80?1:lead<0xe0?2:lead<0xf0?3:4;
            std::uint32_t code=length==1?lead:lead&(0xffU>>(length+1));
            for(int k=1;k<length&&i+std::size_t(k)<value.size();++k)code=(code<<6)|(static_cast<unsigned char>(value[i+std::size_t(k)])&0x3fU);
            i+=std::size_t(length);
            if(code>=buttons::padFirst&&code<buttons::keyFirst+0x100U)continue; // a button's picture
            if(code>0xffffU||!TTF_GlyphIsProvided(with,Uint16(code))||(face==0&&code>=0x370U&&code<0x400U))return false;
        }
        return true;
    }
    // The font a text is drawn with: the chosen one when it has every
    // character, else the reference, else another, of the same design size
    // first. No text shows missing-glyph boxes while a font here can write it.
    int faceFor(const std::string& value){
        const int chosen=face_>0&&face_<int(faces_.size())?face_:0;
        const bool plain=std::all_of(value.begin(),value.end(),[](char c){return static_cast<unsigned char>(c)<0x80;});
        if(chosen==0&&(plain||faces_.empty()))return 0;
        if(covers(chosen,value))return chosen;
        if(plain)return 0;
        if(chosen!=0&&covers(0,value))return 0;
        const int design=faces_[std::size_t(chosen)].pixels;
        for(const bool alike:{true,false})for(int face=1;face<int(faces_.size());++face)
            if(face!=chosen&&(faces_[std::size_t(face)].pixels==design)==alike&&covers(face,value))return face;
        return 0;
    }
    // Screen pixels per font pixel for a requested logical size. The
    // reference rule (pixel_text.h) holds for fonts of 12 pixels or fewer,
    // so an 8 px font keeps the same pixel size as the reference; a larger
    // design is fitted by its own height.
    int glyphScale(int size)const{return pixelGlyphScale(size,scale_);}
    int glyphScale(int size,int face)const{
        const int pixels=face>0&&face<int(faces_.size())?faces_[std::size_t(face)].pixels:fontPixels;
        return pixels<=fontPixels?glyphScale(size):std::max(1,int(std::lround(size*scale_/pixels)));
    }
    // The text between a prompt's button pictures, and the pictures.
    template<class Words,class Button> static void runs(const std::string& value,const Words& words,const Button& button){
        std::size_t from=0;
        for(std::size_t i=0;i<value.size();){
            const auto code=buttons::at(value,i);
            if(!code){++i;continue;}
            if(i>from)words(value.substr(from,i-from));
            button(code);i+=3;from=i;
        }
        if(from<value.size())words(value.substr(from));
    }
    std::map<char32_t,buttons::Picture> buttonPictures_;
    const buttons::Picture& buttonPicture(char32_t code){
        const auto [found,fresh]=buttonPictures_.try_emplace(code);
        if(fresh)found->second=buttons::picture(code);
        return found->second;
    }
    // Width in font pixels.
    int fontWidth(const std::string& value,int face){
        int total=0;
        runs(value,[&](const std::string& t){int w=0;check(TTF_SizeUTF8(font(face),t.c_str(),&w,nullptr));total+=w;},
            [&](char32_t code){total+=buttonPicture(code).width;});
        return total;
    }
    // Logical width of text drawn at `size` (for wrapping and alignment).
    int textWidth(const std::string& value,int size){
        const int face=faceFor(value);
        return int(std::ceil(fontWidth(value,face)*glyphScale(size,face)/scale_));
    }
    using Surface=Owned<SDL_Surface,SDL_FreeSurface>;
    // A line of text with button pictures in it.
    Surface pictureLine(const std::string& value,int face,SDL_Color ink){
        const int fontHeight=TTF_FontHeight(font(face)),height=std::max(fontHeight,11);
        Surface line(checked(SDL_CreateRGBSurfaceWithFormat(0,std::max(1,fontWidth(value,face)),height,32,SDL_PIXELFORMAT_RGBA32)),SDL_FreeSurface);
        int x=0;
        runs(value,[&](const std::string& t){
            Surface words(checked(TTF_RenderUTF8_Solid(font(face),t.c_str(),ink)),SDL_FreeSurface);
            Surface solid(checked(SDL_ConvertSurfaceFormat(words.get(),SDL_PIXELFORMAT_RGBA32,0)),SDL_FreeSurface);
            check(SDL_SetSurfaceBlendMode(solid.get(),SDL_BLENDMODE_NONE));
            SDL_Rect at{x,(height-fontHeight)/2,solid->w,solid->h};
            check(SDL_BlitSurface(solid.get(),nullptr,line.get(),&at));x+=solid->w;
        },[&](char32_t code){
            const auto& picture=buttonPicture(code);
            for(int y=0;y<picture.height;++y)for(int i=0;i<picture.width;++i){
                const auto c=color(picture.rgba[std::size_t(y)*unsigned(picture.width)+unsigned(i)]);
                if(c.a)std::memcpy(static_cast<std::uint8_t*>(line->pixels)+(y+(height-picture.height)/2)*line->pitch+(x+i)*4,&c,4);
            }
            x+=picture.width;
        });
        return line;
    }
    // Rows under the cursor, in screen pixels: text there that does not fit
    // scrolls. Kept from one frame to the next, so the order of drawing does
    // not matter.
    std::vector<SDL_FRect> chosen_,chosenBefore_;
    struct Scroll {double since=0;unsigned frame=0;};
    std::map<std::string,Scroll> scrolls_;
    std::map<std::tuple<std::string,int,int>,std::size_t> cuts_; // how much of a text its place shows
    double clock_=0;unsigned frame_=0;bool reading_=false;
    // Lines keep the reference font's pitch; a taller font gets its own.
    int lineStep(int size){
        int step=TTF_FontLineSkip(font())*glyphScale(size);
        if(face_>0&&face_<int(faces_.size()))step=std::max(step,TTF_FontLineSkip(font(face_))*glyphScale(size,face_));
        return int(std::ceil(step/scale_));
    }
public:
    const fs::path& fontFile()const{return fontPath_;}
    // A font can open and draw .notdef boxes even with no Unicode map.
    bool hasBasicText(){return covers(0,"ABC abc 0123456789.!?");}
    // The hand in the current space: how far its fingertip reaches right of
    // a selection's left edge, and how far its body extends left of it.
    std::array<int,2> handRoom()const{
        const double s=std::max(1.0,std::round(scale_));
        const int width=hand_&&hand_->width>0?hand_->width:23;
        return {int(std::ceil(handTip*s/scale_)),int(std::ceil((width-handTip)*s/scale_))};
    }
    double unit()const{return scale_;}
    int currentFace()const{return face_;}
    int linePitch(int size){return lineStep(size);}
    int lineHeight(int size){font();return int(std::ceil(referenceHeight_*glyphScale(size)/scale_));}
    // Logical width of `value` at `size` in the current space.
    int measure(const std::string& value,int size){return value.empty()?0:textWidth(value,size);}
    // Adds a font the player can choose; false when the file cannot be used.
    bool addFace(const fs::path& path,int pixels,std::string name){
        if(faces_.empty())faces_.push_back({fontPath_,fontPixels,"PixelMplus12"});
        Font opened(openFace(path,pixels),TTF_CloseFont);
        if(!opened)return false;
        faces_.push_back({path,pixels,std::move(name),std::move(opened)});
        return true;
    }
    std::vector<std::string> faceNames()const{
        std::vector<std::string> names{"PixelMplus12"};
        for(std::size_t i=1;i<faces_.size();++i)names.push_back(faces_[i].name);
        return names;
    }
    void useFace(int face){
        face=face>0&&face<int(faces_.size())?face:0;
        if(face==face_)return;
        face_=face;
        for(auto& label:labels_)retire(std::move(label.second.texture));
        labels_.clear();
    }
    Canvas(SDL_Renderer* renderer,fs::path font):renderer_(renderer),fontPath_(std::move(font)){
        SDL_RendererInfo info{};
        software_=SDL_GetRendererInfo(renderer_,&info)==0&&(info.flags&SDL_RENDERER_SOFTWARE);
        if(auto* window=SDL_RenderGetWindow(renderer_))windowFormat_=SDL_GetWindowPixelFormat(window);
    }
    void space(double x,double y,double scale,PixelRect clip,double kx=1,double ky=1){
        originX_=x;originY_=y;scale_=scale;clip_=clip;kx_=kx;ky_=ky;applyClip(clip);
    }
    void ui(const UiSpace& space,UiAnchor anchor){
        const auto offset=space.offset(anchor);
        this->space(space.originX+offset[0]*space.scale,space.originY+offset[1]*space.scale,space.scale,space.clip,
            space.stretchX,space.stretchY);
    }
    void clip(Rect logical){
        const auto r=physical(logical);
        applyClip(intersectRect(clip_,{int(std::lround(r.x)),int(std::lround(r.y)),int(std::lround(r.w)),int(std::lround(r.h))}));
    }
    void restoreClip(){applyClip(clip_);}
    void fill(Rect area,std::uint32_t rgb){
        if(area[2]<=0||area[3]<=0)return;
        const auto c=color(rgb);const auto r=physical(area);
        drawColor(c);
        check(SDL_RenderFillRectF(renderer_,&r));
    }
    // `ms` runs the scrolling of long names; pictures and tests keep it still.
    void clock(double ms){clock_=ms;}
    void nextFrame(){
        chosenBefore_.swap(chosen_);chosen_.clear();++frame_;
        if(scrolls_.size()>64)scrolls_.clear();
    }
    SDL_FRect screenRect(Rect r)const{return physical(r);}
    void choose(Rect r){chosen_.push_back(physical(r));}
    // Text outside every list has no cursor to wait for: while `on`, it
    // scrolls whenever it does not fit.
    void reading(bool on){reading_=on;}
    bool software()const{return software_;}
    // The hand where a choice waits for another: it blinks, and touch and
    // the mouse show the highlight bar instead.
    void waiting(Rect r,bool blinks){
        if(!handMode_){panel(r,true);return;}
        if(blinks&&std::fmod(clock_,handBlink)>=handShown)return;
        const auto p=physical(r);
        hands_.push_back({p.x,p.y+p.h/2,float(std::max(1.0,std::round(scale_)))});
    }
    void clear(){retired_.clear();nextFrame();check(SDL_SetRenderDrawColor(renderer_,0,0,0,255));check(SDL_RenderClear(renderer_));}
    void screen(PixelRect clip,std::uint32_t rgba){
        applyClip(clip);
        const auto c=color(rgba);
        drawColor(c);check(SDL_RenderFillRect(renderer_,nullptr));
        restoreClip();
    }
    void scene(const ImagePixels& pixels,const SceneTransform& transform,PixelRect source,bool opaque=false){
        space(transform.originX,transform.originY,transform.scale,transform.clip);
#ifdef __3DS__
        if(drawCompactScene(pixels,physical(rect(source))))return;
#endif
        image(pixels,rect(source),true,opaque);
    }
    void fillPhysical(SDL_FRect r,std::uint32_t rgb){
        const auto c=color(rgb);
        drawColor(c);
        check(SDL_RenderFillRectF(renderer_,&r));
    }
    // A one-pixel window edge. Without a GPU only the edge itself is drawn,
    // because the window interior covers the rest.
    void edge(SDL_FRect outer,SDL_FRect inner,std::uint32_t rgb){
        const SDL_Rect o{int(outer.x),int(outer.y),int(outer.w),int(outer.h)},i{int(inner.x),int(inner.y),int(inner.w),int(inner.h)};
        const int bottom=i.y+i.h,right=i.x+i.w;
        if(!software_||i.w<=0||i.h<=0||i.x<o.x||i.y<o.y||right>o.x+o.w||bottom>o.y+o.h){fillPhysical(outer,rgb);return;}
        const std::array<SDL_Rect,4> sides{{{o.x,o.y,o.w,i.y-o.y},{o.x,bottom,o.w,o.y+o.h-bottom},
            {o.x,i.y,i.x-o.x,i.h},{right,i.y,o.x+o.w-right,i.h}}};
        drawColor(color(rgb));
        for(const auto& side:sides)if(side.w>0&&side.h>0)check(SDL_RenderFillRect(renderer_,&side));
    }
    static SDL_FRect inset(SDL_FRect r,float by){return {r.x+by,r.y+by,std::max(0.f,r.w-2*by),std::max(0.f,r.h-2*by)};}
    // The selection cursor. With buttons or keys it is the game's pointing
    // hand at the row's left edge, drawn over everything when the frame
    // ends (hands()); with touch or a mouse it is the highlight bar.
    void cursor(const ImagePixels* hand,bool buttons){hand_=hand;handMode_=buttons&&hand&&!hand->rgba.empty();}
    void select(Rect r){
        choose(r);
        if(!handMode_){panel(r,true);return;}
        const auto p=physical(r);
        hands_.push_back({p.x,p.y+p.h/2,float(std::max(1.0,std::round(scale_)))});
    }
    // The selection of a cell with a centred label: the hand points at the
    // label, not at the cell's edge, and so stays clear of the cell before.
    void selectCentred(Rect r,const std::string& label,int size){
        choose(r);
        if(!handMode_){panel(r,true);return;}
        const auto p=physical(Rect{r[0]+std::max(0,(r[2]-textWidth(label,size))/2)-3,r[1],1,r[3]});
        pointAt(p.x,p.y+p.h/2,float(std::max(1.0,std::round(scale_))));
    }
    // A hand whose fingertip touches the physical point (x, y).
    // `always`: also with touch or a mouse (a battle target has no bar).
    void pointAt(float x,float y,float scale,bool always=false){
        if((handMode_||always)&&hand_&&!hand_->rgba.empty())hands_.push_back({x-handTip*scale,y,scale});
    }
    void dropHands(){hands_.clear();}
    void hands(){
        if(hands_.empty())return;
        if(hand_&&!hand_->rgba.empty()){
            check(SDL_RenderSetClipRect(renderer_,nullptr));
            Texture texture(checked(SDL_CreateTexture(renderer_,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_STREAMING,hand_->width,hand_->height)),SDL_DestroyTexture);
            check(SDL_SetTextureBlendMode(texture.get(),SDL_BLENDMODE_BLEND));
            check(SDL_UpdateTexture(texture.get(),nullptr,hand_->rgba.data(),hand_->width*4));
            for(const auto& h:hands_){
                // The fingertip (right edge, six pixels down) points a
                // little inside the row; the wrist stays on the screen.
                SDL_FRect r{h.x+(handTip-hand_->width)*h.scale,h.y-6*h.scale,hand_->width*h.scale,hand_->height*h.scale};
                r.x=std::max(0.0f,r.x);
                check(SDL_RenderCopyF(renderer_,texture.get(),nullptr,&r));
            }
            retire(std::move(texture));
        }
        hands_.clear();
    }
    static constexpr int handTip=9;
    // The four sides of a frame line `px` thick whose corner pixels stay
    // unpainted: the next line inside fills them, which rounds the corner.
    void notched(SDL_FRect o,float px,std::uint32_t rgb){
        fillPhysical({o.x+px,o.y,o.w-2*px,px},rgb);fillPhysical({o.x+px,o.y+o.h-px,o.w-2*px,px},rgb);
        fillPhysical({o.x,o.y+px,px,o.h-2*px},rgb);fillPhysical({o.x+o.w-px,o.y+px,px,o.h-2*px},rgb);
    }
    // A look's own window: frame, then the interior. Whole UI pixels.
    void lookPanel(SDL_FRect outer){
        const float px=float(std::max(1.0,std::round(scale_)));
        outer={std::floor(outer.x),std::floor(outer.y),std::floor(outer.w),std::floor(outer.h)};
        if(uiLook==UiLook::advance){
            // A dark outline with rounded corners, a white line and a soft
            // blue-grey one inside it.
            notched(outer,px,0x10183cff);
            edge(inset(outer,px),inset(outer,2*px),0xf4f6fcff);
            edge(inset(outer,2*px),inset(outer,3*px),0x93a5d6ff);
            panelInterior(inset(outer,3*px));
        }else{
            // One thin pale line with rounded corners on a dark field.
            notched(outer,px,0xdfe4f2ff);
            fillPhysical({outer.x+px,outer.y+px,px,px},0xdfe4f2ff);fillPhysical({outer.x+outer.w-2*px,outer.y+px,px,px},0xdfe4f2ff);
            fillPhysical({outer.x+px,outer.y+outer.h-2*px,px,px},0xdfe4f2ff);fillPhysical({outer.x+outer.w-2*px,outer.y+outer.h-2*px,px,px},0xdfe4f2ff);
            panelInterior(inset(outer,px));
            // The interior's own corner pixels, back to the frame colour.
            for(const auto& c:{SDL_FRect{outer.x+px,outer.y+px,px,px},SDL_FRect{outer.x+outer.w-2*px,outer.y+px,px,px},
                SDL_FRect{outer.x+px,outer.y+outer.h-2*px,px,px},SDL_FRect{outer.x+outer.w-2*px,outer.y+outer.h-2*px,px,px}})fillPhysical(c,0xdfe4f2ff);
        }
    }
    void panel(Rect r,bool selected=false){
        if(uiLook!=UiLook::ffd&&!selected&&r[2]>6&&r[3]>6){lookPanel(physical(r));return;}
        if(stretched()&&!selected){
            // Stretched windows keep whole-pixel borders of one UI pixel.
            const auto outer=physical(r);const float px=float(std::max(1.0,std::round(scale_)));
            if(r[2]<=4||r[3]<=4){fillPhysical(outer,0xb2c7daff);fillPhysical(inset(outer,px),0x0d1830ff);return;}
            edge(outer,inset(outer,px),0xb2c7daff);edge(inset(outer,px),inset(outer,2*px),0x0d1830ff);
            panelInterior(inset(outer,2*px));
            return;
        }
        const Rect inner{r[0]+1,r[1]+1,r[2]-2,r[3]-2};
        if(!selected&&r[2]>4&&r[3]>4){
            const auto interior=physical({r[0]+2,r[1]+2,r[2]-4,r[3]-4});
            edge(physical(r),physical(inner),0xb2c7daff);
            edge(physical(inner),interior,0x0d1830ff);
            panelInterior(interior);
            return;
        }
        fill(r,selected?0x7fa3c9ff:0xb2c7daff);
        fill(inner,0x0d1830ff);
        if(r[2]<=4||r[3]<=4)return;
        selectionBars(r);
    }
    void panelInterior(SDL_FRect interior){
        const auto& colors=uiLookCorners();
        if(!gradient_||gradientColors_!=colors){
            constexpr int size=gradientSize;
            panelInteriors_.clear();
            auto& pixels=gradientPixels_;
            for(int y=0;y<size;++y)for(int x=0;x<size;++x)
                pixels[y*size+x]=color((windowGradientColor(colors,x,y,size-1)<<8)|255);
            retire(std::move(gradient_));
            gradient_.reset(checked(SDL_CreateTexture(renderer_,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_STATIC,size,size)));
#if SDL_VERSION_ATLEAST(2,0,12)
            check(SDL_SetTextureScaleMode(gradient_.get(),SDL_ScaleModeLinear));
#endif
            check(SDL_UpdateTexture(gradient_.get(),nullptr,pixels.data(),size*sizeof(SDL_Color)));
            gradientColors_=colors;
        }
        // The SDL software renderer truncates its copy rectangle to pixels.
        // Cache fully visible interiors at that size using SDL's own filter.
        // Leave clipped draws with SDL so it retains the same sampling edges.
        const SDL_Rect dest{int(interior.x),int(interior.y),int(interior.w),int(interior.h)};
        SDL_Rect clip{};
        SDL_RenderGetClipRect(renderer_,&clip);
        constexpr int cacheWidth=handheld?400:1920,cacheHeight=handheld?240:1080;
        if(software_&&dest.w>0&&dest.h>0&&dest.w<=cacheWidth&&dest.h<=cacheHeight&&dest.x>=clip.x&&dest.y>=clip.y&&
           dest.x+dest.w<=clip.x+clip.w&&dest.y+dest.h<=clip.y+clip.h){
            const auto key=std::make_pair(dest.w,dest.h);
            auto cached=panelInteriors_.find(key);
            if(cached==panelInteriors_.end()){
                if(panelInteriors_.size()>=8)panelInteriors_.clear();
                Owned<SDL_Surface,SDL_FreeSurface> source(checked(SDL_CreateRGBSurfaceWithFormatFrom(
                    gradientPixels_.data(),gradientSize,gradientSize,32,gradientSize*sizeof(SDL_Color),SDL_PIXELFORMAT_RGBA32)),SDL_FreeSurface);
                Owned<SDL_Surface,SDL_FreeSurface> scaled(checked(SDL_CreateRGBSurfaceWithFormat(
                    0,dest.w,dest.h,32,SDL_PIXELFORMAT_RGBA32)),SDL_FreeSurface);
                check(SDL_SoftStretchLinear(source.get(),nullptr,scaled.get(),nullptr));
                // Television-sized copies are quickest in the window's own order.
                if(!handheld&&SDL_BYTESPERPIXEL(windowFormat_)==4)
                    scaled.reset(checked(SDL_ConvertSurfaceFormat(scaled.get(),windowFormat_,0)));
                Texture texture(checked(SDL_CreateTextureFromSurface(renderer_,scaled.get())),SDL_DestroyTexture);
                check(SDL_SetTextureBlendMode(texture.get(),SDL_BLENDMODE_NONE));
                cached=panelInteriors_.emplace(key,std::move(texture)).first;
            }
            check(SDL_RenderCopy(renderer_,cached->second.get(),nullptr,&dest));
            return;
        }
        check(SDL_RenderCopyF(renderer_,gradient_.get(),nullptr,&interior));
    }
    void selectionBars(Rect r){
        constexpr auto top=0x395f98ff;
        constexpr auto bottom=0x274571ff;
        for(int y=2;y<r[3]-2;y+=3){
            std::uint32_t c=255;
            for(int shift:{24,16,8}){
                const auto a=int((top>>shift)&255),b=int((bottom>>shift)&255);
                c|=std::uint32_t(a+(b-a)*y/std::max(1,r[3]))<<shift;
            }
            fill({r[0]+2,r[1]+y,r[2]-4,std::min(3,r[3]-2-y)},c);
        }
    }
    void text(const std::string& value,Rect r,int size=14,std::uint32_t rgb=ink,int flags=0){
        if(value.empty()||r[2]<=0||r[3]<=0)return;
        if(std::any_of(value.begin(),value.end(),undrawn)){
            text(drawnText(value),r,size,rgb,flags);
            return;
        }
        if(labels_.size()>=2048){
            for(auto& label:labels_)retire(std::move(label.second.texture));
            labels_.clear();
        }
        const auto key=std::make_pair(value,rgb);
        auto found=labels_.find(key);
        if(found==labels_.end()){
            auto foreground=color(rgb);
            foreground.a=255;
            const int face=faceFor(value);
            const Surface surface=buttons::any(value)?pictureLine(value,face,foreground):
                Surface(checked(TTF_RenderUTF8_Solid(font(face),value.c_str(),foreground)),SDL_FreeSurface);
            Texture texture(checked(SDL_CreateTextureFromSurface(renderer_,surface.get())),SDL_DestroyTexture);
            check(SDL_SetTextureBlendMode(texture.get(),SDL_BLENDMODE_BLEND));
#if SDL_VERSION_ATLEAST(2,0,12)
            check(SDL_SetTextureScaleMode(texture.get(),SDL_ScaleModeNearest));
#endif
            check(SDL_SetTextureAlphaMod(texture.get(),Uint8(rgb)));
            found=labels_.emplace(key,Label{std::move(texture),surface->w,surface->h,face}).first;
        }
        const auto& label=found->second;
        const int n=glyphScale(size,label.face);
        // A shorter font sits in the middle of the reference font's line.
        font();
        const int drop=label.face&&!(flags&16)?std::max(0,(referenceHeight_*glyphScale(size)-label.height*n)/2):0;
        if(stretched()){
            // Align in screen pixels inside the stretched box; glyphs stay whole.
            const auto box=physical(r);
            const float w=float(label.width*n),h=float(label.height*n);
            float x=box.x,y=box.y+float(drop);
            if((flags&7)==2)x+=std::max(0.f,::floorf((box.w-w)/2));
            if((flags&7)==4)x+=std::max(0.f,box.w-w);
            if(flags&16)y+=std::max(0.f,::floorf((box.h-h)/2));
            place(value,label,n,int(std::lround(x)),int(std::lround(y)),int(box.x+box.w-x)/n,int(box.y+box.h-y)/n,rgb);
            return;
        }
        // Logical extent of the enlarged label.
        const int width=int(std::ceil(label.width*n/scale_)),height=int(std::ceil(label.height*n/scale_));
        int x=r[0],y=r[1];
        if((flags&7)==2)x+=std::max(0,(r[2]-width)/2);
        if((flags&7)==4)x+=std::max(0,r[2]-width);
        if(flags&16)y+=std::max(0,(r[3]-height)/2);
        // Whole font pixels that fit in the box, in screen pixels.
        auto box=physical({x,y,r[0]+r[2]-x,r[1]+r[3]-y});
        box.y+=float(drop);box.h=std::max(0.f,box.h-float(drop));
        place(value,label,n,int(std::lround(box.x)),int(std::lround(box.y)),int(box.w)/n,int(box.h)/n,rgb);
    }
    // Draws the label at a screen position in `room` x `rows` font pixels.
    // Too long for its place, it ends in an ellipsis; under the cursor it
    // scrolls (text_fit.h). The last column of a letter is its spacing.
    void place(const std::string& value,const Label& label,int n,int x,int y,int room,int rows,std::uint32_t rgb){
        SDL_Rect src{0,0,std::min(label.width,room),std::min(label.height,rows)};
        if(src.w<=0||src.h<=0)return;
        const int over=label.width-1-room;
        if(over>0){
            const float mx=float(x+room*n/2),my=float(y+src.h*n/2);
            int moved=0;
            if(reading_||std::any_of(chosenBefore_.begin(),chosenBefore_.end(),[&](const SDL_FRect& r){
                return mx>=r.x&&mx<r.x+r.w&&my>=r.y&&my<r.y+r.h;})){
                auto& scroll=scrolls_[value];
                if(scroll.frame+1<frame_)scroll.since=clock_;
                scroll.frame=frame_;
                moved=textScrollOffset(clock_-scroll.since,over);
            }
            if(moved)src.x=moved;
            else{
                if(cuts_.size()>1024)cuts_.clear();
                const auto [cut,fresh]=cuts_.try_emplace({value,label.face,room},0);
                if(fresh)cut->second=ellipsisLength(value,room,[&](const std::string& t){return fontWidth(t,label.face);});
                src.w=cut->second?fontWidth(value.substr(0,cut->second),label.face):0;
                const int base=std::min(src.h,(label.height+TTF_FontAscent(font(label.face))-TTF_FontDescent(font(label.face)))/2+TTF_FontDescent(font(label.face)))-1;
                if(room>=ellipsisWidth)for(int i=0;i<3;++i)
                    fillPhysical({float(x+(src.w+i*2)*n),float(y+base*n),float(n),float(n)},rgb);
            }
        }
        const SDL_Rect dest{x,y,src.w*n,src.h*n};
        if(dest.w>0&&dest.h>0)check(SDL_RenderCopy(renderer_,label.texture.get(),&src,&dest));
    }
    void paragraph(const std::string& value,Rect r,int size=14,std::uint32_t rgb=ink){
        std::istringstream words(value);
        std::string word,line;
        const int bottom=r[1]+r[3],step=std::max(1,int(std::ceil(lineStep(size)/ky_)));
        const int room=int(std::floor(r[2]*kx_));
        while(words>>word){
            if(!line.empty()&&textWidth(line+' '+word,size)>room){
                text(line,{r[0],r[1],r[2],step},size,rgb);r[1]+=step;line.clear();
                if(r[1]+step>bottom)return;
            }
            if(!line.empty())line+=' ';
            line+=word;
        }
        text(line,{r[0],r[1],r[2],step},size,rgb);
    }
    void image(const ImagePixels& image,Rect dest,bool scene=false,bool opaque=false){
        if(image.rgba.empty())return;
        auto r=physical(dest);
        // Re-flow moves pictures but never resizes them (whole-pixel art).
        if(stretched()&&!scene){r.w=float(dest[2]*scale_);r.h=float(dest[3]*scale_);}
        SDL_Rect source{0,0,image.width,image.height};
        if(software_&&!handheld&&!opaque){
            // Without a GPU, blend only what shows and copy solid pictures.
            const auto shown=visible(image);
            if(!shown.area.w)return;
            opaque=shown.solid;
            const int kx=int(r.w)/image.width,ky=int(r.h)/image.height;
            if(kx>0&&ky>0&&r.w==float(kx*image.width)&&r.h==float(ky*image.height)&&r.x==std::floor(r.x)&&r.y==std::floor(r.y)){
                source=shown.area;
                r={r.x+source.x*kx,r.y+source.y*ky,float(source.w*kx),float(source.h*ky)};
            }
        }
        Texture local(nullptr,SDL_DestroyTexture);
        auto& texture=scene?scene_:local;
        // An opaque picture whose bytes already match the window needs no
        // conversion while the software renderer enlarges it.
        Uint32 format=SDL_PIXELFORMAT_RGBA32;
        if(software_&&opaque&&SDL_BYTEORDER==SDL_LIL_ENDIAN&&windowFormat_==SDL_PIXELFORMAT_BGR888)format=windowFormat_;
        if(!texture||sceneWidth_!=image.width||sceneHeight_!=image.height||(scene&&sceneFormat_!=format)){
            retire(std::move(texture));
            texture.reset(checked(SDL_CreateTexture(renderer_,format,SDL_TEXTUREACCESS_STREAMING,image.width,image.height)));
            if(scene){sceneWidth_=image.width;sceneHeight_=image.height;sceneFormat_=format;}
        }
        check(SDL_SetTextureBlendMode(texture.get(),opaque?SDL_BLENDMODE_NONE:SDL_BLENDMODE_BLEND));
        check(SDL_UpdateTexture(texture.get(),&source,image.rgba.data()+(std::size_t(source.y)*image.width+source.x)*4,image.width*4));
        check(SDL_RenderCopyF(renderer_,texture.get(),&source,&r));
        if(!scene)retire(std::move(local));
    }
    // The title's painted logo, the one picture that is not pixel art: it is
    // smoothed at any size, and averaged first where it gets much smaller.
    void painting(const ImagePixels& image,Rect dest){if(!image.rgba.empty())painting(image,physical(dest),true);}
    // A custom game's title, written where Final Fantasy Dimensions has its
    // logo: as large as it fits, with the maker under it.
    void gameTitle(const std::string& title,const std::string& author,Rect r,std::uint32_t rgb){
        std::vector<std::string> lines;int size=36,step=0;
        for(;;size-=12){
            lines.clear();std::string line,word;std::istringstream words(title);
            while(words>>word){
                const auto longer=line.empty()?word:line+" "+word;
                if(!line.empty()&&textWidth(longer,size)>r[2]){lines.push_back(line);line=word;}else line=longer;
            }
            if(!line.empty())lines.push_back(line);
            step=lineStep(size);
            const bool fits=int(lines.size())*step<=r[3]*3/5&&
                std::all_of(lines.begin(),lines.end(),[&](const auto& l){return textWidth(l,size)<=r[2];});
            if(fits||size<=12)break;
        }
        const int under=author.empty()?0:lineStep(12)+8;
        int y=r[1]+std::max(0,(r[3]-int(lines.size())*step-under)/2);
        for(const auto& l:lines){text(l,{r[0],y,r[2],step},size,rgb,2);y+=step;}
        if(under)text("by "+author,{r[0],y+8,r[2],under-8},12,0x8a90a0ffU,2);
    }
    // A custom game's title picture in the middle of `room`: whole-pixel
    // steps where it fits, and only a larger one is treated as a painting.
    void titlePicture(const ImagePixels& image,Rect room){
        if(image.rgba.empty())return;
        const auto r=physical(room);
        const float fit=std::min(r.w/float(image.width),r.h/float(image.height)),k=fit>=1?std::floor(fit):fit;
        const float w=float(image.width)*k,h=float(image.height)*k;
        painting(image,{std::round(r.x+(r.w-w)/2),std::round(r.y+(r.h-h)/2),w,h},fit<1);
    }
private:
    void painting(const ImagePixels& image,const SDL_FRect& r,bool smooth){
        const int by=std::clamp(int(image.width/std::max(1.f,r.w)),1,4),w=image.width/by,h=image.height/by;
        const std::uint8_t* pixels=image.rgba.data();
        std::vector<std::uint8_t> less;
        if(by>1){
            less.resize(std::size_t(w)*h*4);
            for(int y=0;y<h;++y)for(int x=0;x<w;++x)for(int c=0;c<4;++c){
                unsigned sum=0;
                for(int j=0;j<by;++j)for(int i=0;i<by;++i)sum+=pixels[4*(std::size_t(y*by+j)*image.width+x*by+i)+c];
                less[4*(std::size_t(y)*w+x)+c]=std::uint8_t(sum/unsigned(by*by));
            }
            pixels=less.data();
        }
        Texture texture(checked(SDL_CreateTexture(renderer_,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_STREAMING,w,h)),SDL_DestroyTexture);
        SDL_SetTextureScaleMode(texture.get(),smooth?SDL_ScaleModeLinear:SDL_ScaleModeNearest);
        check(SDL_SetTextureBlendMode(texture.get(),SDL_BLENDMODE_BLEND));
        check(SDL_UpdateTexture(texture.get(),nullptr,pixels,w*4));
        check(SDL_RenderCopyF(renderer_,texture.get(),nullptr,&r));
        retire(std::move(texture));
    }
public:
    void capture(const fs::path& path){
        hands();
        int w=0,h=0;check(SDL_GetRendererOutputSize(renderer_,&w,&h));
        Owned<SDL_Surface,SDL_FreeSurface> surface(checked(SDL_CreateRGBSurfaceWithFormat(0,w,h,32,SDL_PIXELFORMAT_RGBA32)),SDL_FreeSurface);
        check(SDL_RenderReadPixels(renderer_,nullptr,SDL_PIXELFORMAT_RGBA32,surface->pixels,surface->pitch));
        check(SDL_SaveBMP(surface.get(),path.u8string().c_str()));
    }
};
}
}
