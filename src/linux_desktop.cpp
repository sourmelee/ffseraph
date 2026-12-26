#include "artwork_overlay.h"
#if defined(__3DS__) || defined(__SWITCH__) || defined(__PS4__) || defined(__WIIU__) || defined(__PS3__)
#include "console_crash.h"
#endif
#include "app_display_menu.h"
#include "app_name_screen.h"
#include "ui_look.h"
#include "battle_page.h"
#include "party_pages.h"
#include "app_boost_menu.h"
#include "typed_text.h"
#include "menu_pages.h"
#include "scene_pages.h"
#include "app_title_menu.h"
#include "player_title.h"
#include "player_update.h"
#include "game_data_package.h"
#include "console_runtime.h"
#include "device_layout.h"
#ifdef CONSOLE_UPDATES
#include "update.h"
#endif
#include "file_replace.h"
#include "pixel_text.h"
#include "button_pictures.h"
#include "text_fit.h"
#include "text_utf8.h"
#include "menu_motion.h"
#include "touch_pad.h"
#include "scene_fast_forward.h"
#include "audio_runtime.h"
#include "audio_settings.h"
#include "desktop_controls.h"
#include "desktop_preferences.h"
#include "desktop_save_files.h"
#include "desktop_battle_layout.h"
#include "desktop_layout_probe.h"
#include "menu_canvas.h"
#include "debug_stop_history.h"
#include "debug_story_inspector.h"
#include "debug_battle_inspector.h"
#include "preview_window_colors.h"
#include "battle_ailment_draw.h"
#include "battle_equipment.h"
#include "battle_spells.h"
#include "battle_hud.h"
#include "battle_item_result.h"
#include "battle_message.h"
#include "battle_victory.h"
#include "field_dialog_control.h"
#include "field_map_name.h"
#include "field_minimap.h"
#include "portrait_layout.h"
#include "field_story_render.h"
#include "story_save.h"
#include "story_capture.h"
#include "title_menu.h"
#ifdef SERAPH_LAN_SAVE_TRANSFER
#include "lan_save_transfer.h"
#endif
#include <SDL.h>
#ifdef __SWITCH__
#include <switch.h>
#endif
#ifdef __WIIU__
#include <gx2/event.h>
#include <gx2/state.h>
#include <gx2/swap.h>
#endif
#ifdef __ANDROID__
#include <jni.h>
#include "android_second_screen.h"
#endif
#include <SDL_ttf.h>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <future>
#include <cstring>
#include <cstdlib>
#include <utility>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <string_view>
#include <functional>
#include <tuple>

#ifdef __3DS__
// libctru's default stack is sized for small native apps. The existing
// battle and save paths use larger automatic state images.
extern "C" {
unsigned int __stacksize__=1024*1024;
void osSetSpeedupEnable(bool enable);
// libctru's gsp::Lcd calls, declared here to keep <3ds.h> out of this file.
int gspLcdInit(void);
int GSPLCD_PowerOnBacklight(unsigned screen);
int GSPLCD_PowerOffBacklight(unsigned screen);
}
namespace {
// The touch screen's backlight, for the second screen's sleep.
void bottomBacklight(bool on){
    static const bool ready=gspLcdInit()>=0;
    if(!ready)return;
    constexpr unsigned bottom=2; // GSPLCD_SCREEN_BOTTOM
    if(on)GSPLCD_PowerOnBacklight(bottom);else GSPLCD_PowerOffBacklight(bottom);
}
}
#endif

namespace seraph {
class SdlPlayback;
std::unique_ptr<AudioOutput> createLinuxAudioOutput(std::shared_ptr<SdlPlayback>&);

namespace {
namespace fs=std::filesystem;
using Rect=std::array<int,4>;
constexpr int width=640,height=384;
constexpr Rect battleQuickBox{12,10,142,71},fieldChoiceBox{206,130,228,82};
constexpr int battleQuickPitch=24,fieldChoicePitch=25;
// Devices whose drawing can miss a tick keep game time by drawing less often,
// and record their frame timing in the log.
#ifdef SERAPH_ROCKNIX_R36S
constexpr bool pacedDevice=true;
#else
// Consoles keep game speed when a frame is late, and log frame timing.
constexpr bool pacedDevice=consolePlatform()!=ConsolePlatform::none;
#endif
constexpr std::uint32_t ink=0xf0f5ffff,muted=0xa9bed4ff,accent=0xffe399ff;

template<class T,void(*Release)(T*)> using Owned=std::unique_ptr<T,decltype(Release)>;
// Console logs report start-up and load times from here.
const auto processStart=std::chrono::steady_clock::now();
long long millisecondsSince(std::chrono::steady_clock::time_point start){
    return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-start).count();
}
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
    static TTF_Font* openFace(const fs::path& path,int pixels){
        auto* font=TTF_OpenFont(path.u8string().c_str(),pixels); // SDL takes UTF-8 paths on every platform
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
    // The hand in the current space: how far its fingertip reaches right of
    // a selection's left edge, and how far its body extends left of it.
    std::array<int,2> handRoom()const{
        const double s=std::max(1.0,std::round(scale_));
        const int width=hand_&&hand_->width>0?hand_->width:23;
        return {int(std::ceil(handTip*s/scale_)),int(std::ceil((width-handTip)*s/scale_))};
    }
    double unit()const{return scale_;}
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
    // Lines of `value` that fit `width` at `size`, breaking at spaces (or
    // anywhere in a word too long for a line). Used to re-wrap dialogue.
    std::vector<std::string> wrap(const std::string& value,int width,int size){
        std::vector<std::string> lines;std::istringstream words(value);std::string word,line;
        while(words>>word){
            while(textWidth(word,size)>width&&word.size()>1){
                std::size_t cut=word.size()-1;
                while(cut>1&&textWidth(word.substr(0,cut),size)>width)--cut;
                if(!line.empty()){lines.push_back(line);line.clear();}
                lines.push_back(word.substr(0,cut));word.erase(0,cut);
            }
            if(!line.empty()&&textWidth(line+' '+word,size)>width){lines.push_back(line);line.clear();}
            if(!line.empty())line+=' ';
            line+=word;
        }
        if(!line.empty())lines.push_back(line);
        return lines;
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

// Debug tools are a desktop feature (owner decision): not built into the
// Android app. Elsewhere they appear only in Developer mode (Gameplay page,
// or --developer), which is off by default.
#ifdef __ANDROID__
constexpr bool debugToolsBuild=false;
#else
constexpr bool debugToolsBuild=true;
#endif
enum class Action {
    up,down,left,right,confirm,cancel,menu,map,previous,next,pause,minimap,artwork,load,
    save,options,fullscreen,optimize,remove,sort,restore,dash,pauseMenu,screenshot,debug,aspect,expanded,speed,fastForward,unavailable
};
// Not bound in the player game: Restore default name (the name screen has
// Default), Audio options, Aspect ratio and Expanded map (Options covers
// them) and Debug panels. Debug tools is listed only in Developer mode.
constexpr std::array<Action,controlCount> desktopActions{
    Action::up,Action::down,Action::left,Action::right,Action::confirm,Action::cancel,Action::menu,
    Action::previous,Action::next,Action::unavailable,Action::map,Action::unavailable,Action::unavailable,Action::unavailable,
    Action::dash,Action::pause,Action::minimap,Action::artwork,Action::unavailable,Action::debug,
    Action::unavailable,Action::unavailable,Action::unavailable,Action::unavailable,Action::unavailable,
    Action::unavailable,Action::fullscreen,Action::screenshot,Action::speed,Action::fastForward
};
constexpr int bindingFor(Action action){
    for(int i=0;i<controlCount;++i)if(desktopActions[i]==action)return i;
    return -1;
}
unsigned portableKey(SDL_Keycode key){
    using namespace desktop;
    if(key>=SDLK_a&&key<=SDLK_z)return 'A'+unsigned(key-SDLK_a);
    if(key>=SDLK_0&&key<=SDLK_9)return unsigned(key);
    if(key>=SDLK_F1&&key<=SDLK_F12)return keyF1+unsigned(key-SDLK_F1);
    switch(key){
    case SDLK_UP:return keyUp;case SDLK_DOWN:return keyDown;
    case SDLK_LEFT:return keyLeft;case SDLK_RIGHT:return keyRight;
    case SDLK_RETURN:case SDLK_KP_ENTER:return keyReturn;
    case SDLK_SPACE:return keySpace;
    case SDLK_LSHIFT:case SDLK_RSHIFT:return keyShift;
    case SDLK_BACKSPACE:return keyBack;case SDLK_ESCAPE:return keyEscape;case SDLK_TAB:return keyTab;
    case SDLK_AC_BACK:return keyEscape; // Android Back acts as Escape.
    case SDLK_INSERT:return keyInsert;case SDLK_DELETE:return keyDelete;
    default:return 0;
    }
}
unsigned portableButton(Uint8 key){
    using namespace desktop;
#ifdef __SWITCH__
    // devkitPro's Switch SDL names buttons by position, so its SDL A is the
    // bottom button, printed B. Controls follow the printed letters.
    switch(key){
    case SDL_CONTROLLER_BUTTON_A:return padB;case SDL_CONTROLLER_BUTTON_B:return padA;
    case SDL_CONTROLLER_BUTTON_X:return padY;case SDL_CONTROLLER_BUTTON_Y:return padX;
    default:break;
    }
#endif
    switch(key){
    case SDL_CONTROLLER_BUTTON_DPAD_UP:return padDpadUp;case SDL_CONTROLLER_BUTTON_DPAD_DOWN:return padDpadDown;
    case SDL_CONTROLLER_BUTTON_DPAD_LEFT:return padDpadLeft;case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:return padDpadRight;
    case SDL_CONTROLLER_BUTTON_A:return padA;case SDL_CONTROLLER_BUTTON_B:return padB;
    case SDL_CONTROLLER_BUTTON_Y:return padY;case SDL_CONTROLLER_BUTTON_X:return padX;
    case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:return padLeftShoulder;case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER:return padRightShoulder;
    case SDL_CONTROLLER_BUTTON_LEFTSTICK:return padLeftThumb;case SDL_CONTROLLER_BUTTON_RIGHTSTICK:return padRightThumb;
    case SDL_CONTROLLER_BUTTON_START:return padStart;case SDL_CONTROLLER_BUTTON_BACK:return padBack;
    default:return 0;
    }
}
std::string keyName(unsigned key){
    using namespace desktop;
    if(key>=keyF1&&key<=keyF12)return "F"+std::to_string(key-keyF1+1);
    switch(key){
    case keyUp:return "Up";case keyDown:return "Down";case keyLeft:return "Left";case keyRight:return "Right";
    case keyReturn:return "Enter";case keyShift:return "Shift";case keyBack:return "Backspace";case keyEscape:return "Esc";
    case keyTab:return "Tab";case keySpace:return "Space";case keyInsert:return "Insert";case keyDelete:return "Delete";
    default:return key?std::string(1,char(key)):"Unassigned";
    }
}
// A Nintendo-layout controller on a computer or phone: its X is the top
// button and its Y the left one, the reverse of the Xbox layout the bindings
// are named for. Its X and Y are exchanged on input and in prompts, so the
// party menu stays on the top button and prompts show the printed letter.
bool nintendoPadPrompts=false;
// Whose buttons the pictures in prompts show: the console's own, or those of
// the controller in use on a computer or phone.
#if defined(__PS4__) || defined(__vita__) || defined(__PS3__)
buttons::Family padFamily=buttons::Family::playstation;
#elif defined(__SWITCH__) || defined(__3DS__) || defined(__WIIU__)
buttons::Family padFamily=buttons::Family::nintendo;
#else
buttons::Family padFamily=buttons::Family::xbox;
#endif
bool nintendoLayout(SDL_JoystickID id){
#if defined(__SWITCH__) || defined(__3DS__) || defined(__PS4__) || defined(__vita__) || defined(__WIIU__) || defined(__PS3__) || defined(__XSDK__)
    (void)id;return false;
#else
    auto* pad=SDL_GameControllerFromInstanceID(id);
    if(!pad)return false;
    switch(SDL_GameControllerGetType(pad)){
    case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_PRO:case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_LEFT:
    case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT:case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_PAIR:return true;
    default:return false;
    }
#endif
}
buttons::Family controllerFamily(SDL_JoystickID id){
#if defined(__SWITCH__) || defined(__3DS__) || defined(__PS4__) || defined(__vita__) || defined(__WIIU__) || defined(__PS3__) || defined(__XSDK__)
    (void)id;return padFamily;
#else
    if(nintendoLayout(id))return buttons::Family::nintendo;
    auto* pad=SDL_GameControllerFromInstanceID(id);
    switch(pad?SDL_GameControllerGetType(pad):SDL_CONTROLLER_TYPE_UNKNOWN){
    case SDL_CONTROLLER_TYPE_PS3:case SDL_CONTROLLER_TYPE_PS4:case SDL_CONTROLLER_TYPE_PS5:return buttons::Family::playstation;
    default:return buttons::Family::xbox;
    }
#endif
}
constexpr unsigned exchangeXY(unsigned buttons){
    using namespace desktop;
    return (buttons&~(padX|padY))|((buttons&padX)?padY:0)|((buttons&padY)?padX:0);
}
std::string padName(unsigned buttons){
    return buttons?desktop::padButtonName(nintendoPadPrompts?exchangeXY(buttons):buttons):"Unassigned";
}
constexpr std::uint32_t actionMask(Action action){
    switch(action){
    case Action::up:return 0x20000U;case Action::down:return 0x80000U;
    case Action::left:return 0x10000U;case Action::right:return 0x40000U;
    case Action::confirm:return 0x100000U;case Action::cancel:case Action::menu:return 0x400000U;
    case Action::previous:return 0x80U;case Action::next:return 0x200U;
    default:return 0;
    }
}

struct Options {
    fs::path root,saveDir="saves",overlay,artworkOptions;
    // --settings-dir: controls, sound, graphics and window, which all games of
    // the launcher's library share. Without it they stand beside the saves.
    fs::path settingsDir;
    std::optional<GameCard> card; // a custom game's; Final Fantasy Dimensions has none
    fs::path smoke,load,matrix,checkpoint,shots;
    std::string screenFit; // --screen-fit: this run only
    bool secondScreen=false; // --second-screen: a 320x240 status window, as on the New 3DS
    int shotTicks=0;
    std::string shotPage; // --shot-page NAME: one of FFSeraph's own pages (deviceShots lists them)
    bool shotLoad=false; // --shot-load-page: shoot the Load Game list instead
    bool shotTouch=false;   // --shot-touch: as with a finger, with taller rows
    // --shot-film KEYS: then press these with the menu motion on, and keep
    // every picture (60 a second) at --shot-size WxH; `drag` moves the list with a finger.
    int shotTime=0; // --shot-time N: also draw each size N times and print the time of one drawing
    std::string shotFilm;int filmWidth=1280,filmHeight=720;
    bool shotTaps=false; // --shot-taps: check that a pointer reaches every row of the party menu page
    int shotJob=0;       // --shot-job N, with --shot-items: every member's job in the pictures
    bool shotMenu=false; // --shot-party-menu: open the party menu first
    int shotMenuConfirm=0; // --shot-menu-confirm N: then confirm N times
    bool shotName=false;   // --shot-name-screen: open the name screen for the leader first
    bool shotPointer=false; // --shot-pointer: draw as with touch or a mouse
    int shotTap=-1;             // --shot-tap
    bool shotItems=false;std::string shotMagic; // --shot-items, --shot-magic
    int shotLook=-1,shotFont=-1; // --shot-look, --shot-font
    std::string shotPad;   // --shot-pad xbox, playstation or nintendo: the prompts of that controller
    std::string shotKeys;  // --shot-keys up,down,left,right,confirm,cancel,menu,map,previous,next: then press these
    bool mobileArt=false,noAudio=false,saveDirGiven=false,touchPad=false,developer=false;
};
// GAME_DATA is optional: without it (no arguments, or options only) the game
// looks for an exported FFSeraph-data folder (device_layout.h).
Options parse(int argc,char** argv){
    Options options;int first=1;
    if(argc>1&&std::string(argv[1]).rfind("--",0)!=0){options.root=argv[1];first=2;}
    for(int i=first;i<argc;++i){
        const std::string arg=argv[i];
        const auto take=[&]()->std::string{
            if(++i>=argc)throw std::runtime_error("Missing value for "+arg);
            return argv[i];
        };
        if(arg=="--save-dir"){options.saveDir=take();options.saveDirGiven=true;}
        else if(arg=="--settings-dir")options.settingsDir=take();
        else if(arg=="--artwork-overlay")options.overlay=take();
        else if(arg=="--artwork-options")options.artworkOptions=take();
        else if(arg=="--mobile-art")options.mobileArt=take()=="1";
        else if(arg=="--screen-fit")options.screenFit=take(); // auto, expanded, pixel, crop or custom, for this run
        else if(arg=="--second-screen")options.secondScreen=true;
        else if(arg=="--smoke")options.smoke=take();
        else if(arg=="--load-save")options.load=take();
        else if(arg=="--presentation-matrix")options.matrix=take();
        else if(arg=="--test-checkpoint")options.checkpoint=take();
        else if(arg=="--no-audio")options.noAudio=true;
        else if(arg=="--device-shots")options.shots=take(); // Layout screenshots at device sizes (needs --load-save).
        else if(arg=="--shot-ticks")options.shotTicks=std::stoi(take());
        else if(arg=="--shot-page")options.shotPage=take();
        else if(arg=="--shot-load-page")options.shotLoad=true;
        else if(arg=="--shot-party-menu")options.shotMenu=true;
        else if(arg=="--shot-taps")options.shotTaps=true;
        else if(arg=="--shot-job")options.shotJob=std::stoi(take());
        else if(arg=="--shot-menu-confirm")options.shotMenuConfirm=std::stoi(take());
        else if(arg=="--shot-keys")options.shotKeys=take();
        else if(arg=="--shot-touch")options.shotTouch=options.shotPointer=true;
        else if(arg=="--shot-time")options.shotTime=std::stoi(take());
        else if(arg=="--shot-film")options.shotFilm=take();
        else if(arg=="--shot-size"){
            const auto size=take();
            options.filmWidth=std::stoi(size);options.filmHeight=std::stoi(size.substr(size.find('x')+1));
        }
        else if(arg=="--shot-pad")options.shotPad=take();
        else if(arg=="--shot-name-screen")options.shotName=true;
        else if(arg=="--shot-look"){ // ffd, advance or remaster
            const auto name=take();
            for(std::size_t i=0;i<uiLookKeys.size();++i)if(name==uiLookKeys[i])options.shotLook=int(i);
        }
        else if(arg=="--shot-font")options.shotFont=std::atoi(take().c_str()); // 0 PixelMplus12, 1 Press Start 2P, 2 Fusion Pixel 12, 3 the player's font
        else if(arg=="--shot-items")options.shotItems=true;           // full item lists in battle pictures
        else if(arg=="--shot-magic"){options.shotItems=true;options.shotMagic=take();} // and this command first, e.g. "White Magic"
        else if(arg=="--shot-tap")options.shotTap=std::atoi(take().c_str()); // tap this battle list row on a portrait phone
        else if(arg=="--shot-pointer")options.shotPointer=true; // The touch and mouse look: bars, no hand.
        else if(arg=="--touch-pad")options.touchPad=true; // Show the on-screen pad from the start.
        else if(arg=="--developer")options.developer=true; // Developer mode for this run.
        else throw std::runtime_error("Unknown option "+arg);
    }
    return options;
}

void require(bool condition,const char* why){if(!condition)throw std::runtime_error(why);}
using Point=std::array<double,2>;
struct MenuFrame {UiSpace space;PixelRect bounds;bool page=false;};
class Desktop {
    Options settings_;
    SDL_Window* window_;
    SDL_Renderer* renderer_;
    Canvas canvas_;
    // A second screen (the New 3DS touch screen, or --second-screen on a
    // computer): the status page, or the game when the screens are swapped.
    // exchangeScreens() trades it with window_, renderer_ and canvas_.
    // owner (first, so destroyed last) keeps an Android second display's
    // surface and renderer; post copies a drawn frame there.
    struct SecondScreen {
        std::shared_ptr<void> owner;SDL_Window* window;SDL_Renderer* renderer;Canvas canvas;Uint32 id;
        std::function<void()> post;
    };
    // Shows what renderer_ drew: the window, or an Android second display.
    // The pointing hand (with its shadow) from the game's system sheet.
    ImagePixels handPixels_;const std::uint8_t* handFrom_=nullptr;
    void armCursor(){
        try{
            if(!hud_)hud_=prepareBattleHudAssets(settings_.root);
            const auto& sheet=artworkPixels(hud_->images[0]);
            constexpr int x=166,y=118,w=23,h=22;
            if(handFrom_!=sheet.rgba.data()&&sheet.width>=x+w&&sheet.height>=y+h){
                handPixels_={w,h,std::vector<std::uint8_t>(std::size_t(w)*h*4)};
                for(int row=0;row<h;++row)
                    std::copy_n(sheet.rgba.data()+(std::size_t(y+row)*sheet.width+x)*4,std::size_t(w)*4,handPixels_.rgba.data()+std::size_t(row)*w*4);
                handFrom_=sheet.rgba.data();
            }
        }catch(const std::exception&){handPixels_={};}
        canvas_.cursor(&handPixels_,!pointerEnabled_);
    }
    void menuCue(int id){
        auto* audio=audio_?audio_.get():titleAudio_.get();
        if(!audio)return;
        try{audio->menuCue(id);}catch(const std::exception& e){std::cerr<<"Menu sound: "<<e.what()<<'\n';}
    }
    void presentScreen(){
        canvas_.hands();
#ifdef __WIIU__
        SDL_RenderFlush(renderer_); // showBothScreens() ends the frame
#else
        SDL_RenderPresent(renderer_);
#endif
        if(second_&&swapped_&&second_->post)second_->post();
    }
    std::optional<SecondScreen> second_;
    bool swapped_=false;
    std::string statusShown_;
    std::chrono::steady_clock::time_point statusAt_{},statusChecked_{};
    void exchangeScreens(){
        std::swap(window_,second_->window);std::swap(renderer_,second_->renderer);std::swap(canvas_,second_->canvas);
        swapped_=!swapped_;
    }
    // The Wii U GamePad repeats the TV while its own page is off, so there is
    // nothing to swap then.
    bool gamePadMirrors()const{return consolePlatform()==ConsolePlatform::wiiu&&second_&&!graphics_.statusScreen;}
    bool screensSwapped()const{return graphics_.swapScreens&&!gamePadMirrors();}
    bool gameOnSecondScreen()const{return second_&&screensSwapped();}
#ifdef __WIIU__
    // The TV and the GamePad flip together, so both get their picture in every
    // frame. SDL keeps what each window drew. The TV's window is copied to both
    // screens, then the GamePad's own page over it. Neither window flips.
    void showBothScreens(){
        SDL_RenderPresent(swapped_?second_->renderer:renderer_);
        // The console's keyboard is drawn in the GamePad's window.
        if(second_&&(!gamePadMirrors()||SDL_IsScreenKeyboardShown(swapped_?window_:second_->window)))
            SDL_RenderPresent(swapped_?renderer_:second_->renderer);
        GX2SwapScanBuffers();
        GX2Flush();
    }
#endif
    // What the second screen shows: the status page, or the windows that
    // move off the game screen (party menu and shops, battle commands).
    enum class SecondPage {status,fieldMenu,battle};
    bool drawingSecond_=false;
    PixelRect secondRegion_{};PresentationLayout secondLayout_{};
    std::chrono::steady_clock::time_point secondAt_{},lastInput_{std::chrono::steady_clock::now()};
    unsigned inputSerial_=0,secondSerial_=~0U;
    bool secondAsleep_=false;
    SecondPage secondPage()const{
        if(!second_||!graphics_.statusScreen||screensSwapped()||!story_||page_!=FrontPage::game||paused_||map_)
            return SecondPage::status;
        const auto& s=*story_;
        if(battle()){
            const bool scene=s.battle.view().i32(0x6de8)==0;
            if(!scene&&!s.battleEnd.completed&&!sceneOnly_)return SecondPage::battle;
            return SecondPage::status;
        }
        if(s.fieldMenu.active()||s.fieldShopOpen())return SecondPage::fieldMenu;
        return SecondPage::status;
    }
    // While true, the game screen leaves these windows to the second screen.
    bool secondScreenUi()const{return !drawingSecond_&&secondPage()!=SecondPage::status;}
    // Input from the screen that shows the status page goes nowhere.
    bool statusScreenInput(Uint32 window)const{
        return second_&&window!=0&&(window==second_->id)!=screensSwapped();
    }
    DisplayFileState display_;
    // Portrait phones: picture at the top, the UI band below it (portrait_layout.h).
    bool portrait_=false;
    int portraitScale_=1;
    UiSpace band_;
    UiSpace portraitPage_; // portrait front pages with their own layout, above the pad
    // Draws a 640x384 design block at a chosen place (portrait battle windows):
    // while set, ui() ignores anchors and uses this origin.
    struct Placement{double x=0,y=0,scale=1;PixelRect clip;double kx=1,ky=1;};
    std::optional<Placement> place_;
    int bandBelow_=8; // portrait battle: band row under the party window
    std::optional<Placement> secondListPlace_; // the battle list as drawn on the second screen
    std::optional<UiSpace> hudOverlay_; // classic battle windows, squeezed clear of the lowest fighter
    GameplayPreferences gameplay_;
    SceneFastForward fastForward_;
    std::string packageProblem_; // Set when a device package failed its check.
    PresentationLayout layout_;
    PixelRect region_;
    bool sceneOnly_=false;
    std::vector<std::pair<unsigned,SceneBox>> drawnBattleActors_;
    Bytes constants_;
    std::optional<ArtworkOverlay> overlay_;
    // Artwork switch, as on Windows: the launcher-imported overlay loads in the
    // background on first use, and every switch shows a short notice.
    GraphicsPreferences graphics_;
    fs::path overlayFolder_; // Mobile textures: --artwork-overlay or FFSeraph-data/mobile
    std::string artworkError_,artworkNotice_;
    std::chrono::steady_clock::time_point artworkNoticeUntil_{};
    std::optional<BattleHudAssets> hud_;
    std::unique_ptr<FieldStoryRuntime> story_;
    std::shared_ptr<SdlPlayback> playback_;
    std::unique_ptr<AudioRuntime> audio_;
    std::unique_ptr<AudioRuntime> titleAudio_;
    std::unique_ptr<PlayerTitle> intro_;
#ifdef SERAPH_ROCKNIX_R36S
    PlayerUpdate updater_{false};
    std::optional<UpdatePrompt> updatePrompt_;
#endif
    bool more_=false;
    std::unique_ptr<StoryCapture> capture_;
    std::optional<SuspendRecording> recording_;
    std::vector<DebugStopBundle> stops_;
    FrontPage debugParent_=FrontPage::title;
    std::optional<std::uint64_t> assets_;
    bool firstFrameLogged_=false;
    std::optional<GameDataIdentity> identity_;
    std::optional<FieldWorldMap> map_;
    struct BattleBackRequest {std::uint64_t actor;int mode;bool targeting;};
    std::optional<BattleBackRequest> battleBack_;
    std::map<SDL_JoystickID,Owned<SDL_GameController,SDL_GameControllerClose>> controllers_;
    std::map<int,Action> keys_;
    // On-screen pad (touch_pad.h): shown after a touch, hidden again by a
    // key or controller button; fingers on it act as held actions.
    bool touchPad_=false;
    std::map<SDL_FingerID,TouchControl> fingers_;
    std::multiset<Action> touchHeld_;
    struct ControllerState {
        ControllerChords chords;
        unsigned buttons=0,held=0;
        bool waitForNeutral=false,dashHold=false;
        std::array<unsigned,3> axes{};
        unsigned raw()const{return buttons|axes[0]|axes[1]|axes[2];}
    };
    std::map<SDL_JoystickID,ControllerState> pad_;
    DesktopControls controls_;
    std::vector<int> bindingRows_;
    // The rows of Options > Controls: every bound action; Debug tools only
    // in Developer mode.
    void listBindings(){
        bindingRows_.clear();
        for(int i=0;i<controlCount;++i)
            if(desktopActions[i]!=Action::unavailable&&(desktopActions[i]!=Action::debug||developer()))bindingRows_.push_back(i);
    }
    bool bindController_=false,capturingBinding_=false,waitForPadRelease_=false;
    unsigned capturedChord_=0,windowCorner_=0;
    std::optional<SDL_JoystickID> capturePad_;
    FrontPage settingsParent_=FrontPage::options;
    int settingsParentRow_=0;
    std::set<Action> pending_;
    struct FileCard {
        std::optional<NativeSaveSummary> save;
        std::string location,notice;
        bool exists=false;
    };
    std::array<FileCard,totalSaveSlots> summaries_;
    std::optional<GameFileArt> fileArt_;
    std::optional<SaveLocationNames> saveLocations_;
    FrontPage page_=FrontPage::title,returnPage_=FrontPage::title;
    FrontPage fileParent_=FrontPage::title;
    bool confirmingLoad_=false;
    bool replacingSession_=false;
    int cursor_=0,slot_=0,quick_=-1,vehicleRow_=-1,volume_=50;
    bool live_=true,paused_=false,run_=false,minimap_=true,muted_=false,padPrompt_=false,nameEditing_=false;
    bool stopped_=false,stopRecovery_=false;
    int configCursor_=0,boostCursor_=0;
    mutable int pageRows_=1; // rows in view on the last page laid out, for page steps
    std::optional<int> boostAsk_;int boostAnswer_=1; // a gift waiting for Yes or No
    struct RateBar {int row,times,before;bool drag=false;};
    std::optional<RateBar> rateBar_;                 // a rate on the bar, and what it was
    std::map<int,int> settingsScroll_;
    TypedText typed_;
    bool playerView_=false; // Smoke only: check the player-facing pages inside a test run.
    bool revealEnemies_=false;
    bool pointerEnabled_=false,ignoreClick_=false;
    std::optional<int> pressedRow_;
    bool pressedGame_=false;
    std::optional<std::pair<int,int>> battleHover_;
    std::optional<std::tuple<Rect,int,int>> fieldHoverMiss_;
    std::string notice_;
    // In play, notices are brief toasts (owner decision, 15 December).
    std::string toastShown_;
    std::chrono::steady_clock::time_point toastSince_{};
    Soundtrack soundtrack_=Soundtrack::original;

    bool battle()const{return story_&&story_->battleGame.current==4;}
    bool dashAvailable()const{
#ifdef SERAPH_ROCKNIX_R36S
        if(updatePrompt_)return false;
#endif
        if(!story_||story_->battleGame.current!=3)return false;
        const auto& scene=story_->scene;
        return scene.eventMode&&scene.eventMode->current==0x20000&&scene.eventMode->next==0x20000&&
            story_->loop&&!story_->loop->synchronousActive()&&!story_->fieldMenu.active()&&!story_->fieldShopOpen()&&
            !scene.message.active()&&!scene.sentences.awaitingInput()&&!scene.yesNo.active&&!scene.helpInput.active&&
            !scene.nameInput.active&&!scene.fade.state&&!story_->chapterGateVisible()&&!story_->clearSave&&!story_->worldMap;
    }
    bool quickAvailable()const{
        if(!battle())return false;
        const auto state=story_->battle.view();
        return state.i32(0x6de8)==2&&state.i32(0x6dfc)==2&&!state.u8(0x7d78);
    }
    const GameDataIdentity& identity(){if(!identity_)identity_=storyGameDataIdentity(settings_.root);return *identity_;}
    std::uint64_t data(){return identity().replayFingerprint();}
    std::uint64_t assets(){if(!assets_)assets_=storyAssetFingerprint(settings_.root);return *assets_;}
    fs::path slotPath(int i)const{
        return settings_.saveDir/(i==debugSaveSlot?"debug.ffsave":"save-"+std::to_string(i+1)+".ffsave");
    }
    fs::path quickPath()const{return settings_.saveDir/"quick-save.ffsave";}
    fs::path sessionPath()const{return settings_.saveDir/"desktop-session.ffsave";}
    fs::path settingsHome()const{return settings_.settingsDir.empty()?settings_.saveDir.parent_path():settings_.settingsDir;}
    fs::path reports()const{
        const auto home=settings_.smoke.empty()?settings_.saveDir.parent_path():settings_.smoke;
        return home/"reports"/"automatic-stops";
    }
    // Resume on launch: newest game file, Quick Save or automatic checkpoint.
    std::optional<fs::path> resumeTarget(){
        std::vector<fs::path> candidates;
        if(const auto recovery=latestNativeRecovery(reports(),identity()))candidates.push_back(*recovery);
        candidates.push_back(quickPath());
        for(int i=0;i<normalSaveSlots;++i)candidates.push_back(slotPath(i));
        return newestResumableNativeSave(candidates,identity());
    }
    void resumeLatest(){
        const auto path=resumeTarget();
        if(!path)return;
        try{load(*path);}
        catch(const std::exception& e){story_.reset();audio_.reset();open(FrontPage::title);notice_=std::string("Could not resume: ")+e.what();}
    }
    void recover(){
        if(const auto path=latestNativeRecovery(reports(),identity()))load(*path);
        else notice_="No compatible recovery checkpoint is ready.";
    }
    // Developer mode: debug tools and technical stop pages. Tests and
    // captures always run with it.
    // Seen-scene fast-forward is offered only when the player turns it on (owner).
    bool sceneSkip()const{return gameplay_.sceneSkip||!settings_.smoke.empty();}
    bool developer()const{
        return debugToolsBuild&&!playerView_&&(gameplay_.developer||settings_.developer||!settings_.smoke.empty()||!settings_.matrix.empty());
    }
    void openDebug(){
        if(!developer())return;
        const auto home=settings_.smoke.empty()?settings_.saveDir.parent_path():settings_.smoke;
        stops_=debugStopHistory(reports(),home/"debug-tools"/"pinned-stops");
        debugParent_=page_;
        notice_=capture_?capture_->status().warning:std::string{};
        open(FrontPage::debug);
    }
    std::string prompt(int binding)const{
        if(touchPad_&&!padPrompt_){
            // On-screen pad names (touch_pad.h); other actions keep their key names.
            if(binding==confirmControl)return "A";
            if(binding==cancelControl)return "B";
            if(binding==partyMenuControl)return "Menu";
            if(binding==pauseControl)return "II";
            if(binding==upControl||binding==downControl||binding==leftControl||binding==rightControl)return "D-pad";
        }
        return padPrompt_&&controls_.pad[binding]?padName(controls_.pad[binding]):keyName(controls_.keys[binding]);
    }
    std::string confirmHint()const{return touchPad_&&!padPrompt_?"Tap / A":prompt(confirmControl);}
    std::string backHint()const{return prompt(cancelControl);}
    bool settingsList()const{
        return page_==FrontPage::options||page_==FrontPage::partyConfig||
            page_==FrontPage::display||page_==FrontPage::gameplay||page_==FrontPage::graphics||page_==FrontPage::gameData||
            page_==FrontPage::boosts;
    }
    // Pages drawn by the menu look (party_pages.h, menu_pages.h).
    bool menuPage()const{
        return settingsList()||page_==FrontPage::controls||page_==FrontPage::windowColors||page_==FrontPage::load||page_==FrontPage::save||
            page_==FrontPage::overwrite||page_==FrontPage::saveTransfer||page_==FrontPage::pause||page_==FrontPage::debug||page_==FrontPage::title;
    }
    bool titleMenu()const{return page_==FrontPage::title&&intro_&&!stopped_;}
    bool inPartySettings()const{
        return page_==FrontPage::partyConfig||(settingsParent_==FrontPage::partyConfig&&
            (page_==FrontPage::display||page_==FrontPage::gameplay||page_==FrontPage::graphics||page_==FrontPage::gameData||
             page_==FrontPage::boosts||page_==FrontPage::controls||page_==FrontPage::windowColors));
    }
    // Boosts is the third tab of the party menu's Config, or a page of Options.
    bool boostTab()const{return page_==FrontPage::boosts&&settingsParent_==FrontPage::partyConfig;}
    bool configTab()const{return page_==FrontPage::partyConfig||boostTab();}
#ifdef CONSOLE_UPDATES
    console_update::Updater updates_;
#endif
    enum OptionRow {soundtrackRow,volumeRow,soundRow,displayRow,controlsRow,colorsRow,gameplayRow,boostsRow,graphicsRow,gameDataRow,optionsBackRow,updatesRow};
    // The rows of Options; Config leaves out Boosts (its own tab) and Back.
    std::vector<int> optionRows()const{
        std::vector<int> rows;
        for(int i=soundtrackRow;i<=optionsBackRow;++i)
            if(page_!=FrontPage::partyConfig||(i!=boostsRow&&i!=optionsBackRow))rows.push_back(i);
#ifdef CONSOLE_UPDATES
        if(page_==FrontPage::options)rows.insert(rows.end()-1,updatesRow);
#endif
        return rows;
    }
    int optionRow()const{const auto rows=optionRows();return rows[std::size_t(std::clamp(cursor_,0,int(rows.size())-1))];}
    bool pauseAudio()const{return stopped_||paused_||(page_!=FrontPage::game&&!inPartySettings());}
    void open(FrontPage page){
#ifdef SERAPH_LAN_SAVE_TRANSFER
        if(page_==FrontPage::saveTransfer&&page!=page_){
            lan_.reset();lanIncoming_.reset();lanSlots_.clear();lanCards_.clear();lanIncomingCard_.reset();lanSendingCard_.reset();
        }
#endif
        if(page==FrontPage::controls)listBindings();
        grab_.reset();endRoll();page_=page;cursor_=0;pending_.clear();battleBack_.reset();boostAsk_.reset();rateBar_.reset();
        if(page==FrontPage::game||stopped_){titleAudio_.reset();intro_.reset();more_=false;}
        if(page==FrontPage::title){
            refreshTitle();
            if(!stopped_&&!intro_){
                intro_=settings_.card?std::make_unique<PlayerTitle>(*settings_.card,settings_.root.parent_path()):
                    std::make_unique<PlayerTitle>(settings_.root);
                if(!settings_.noAudio)try{
                    titleAudio_=makeAudio();
                    if(titleAudio_)titleAudio_->startTitle();
                }catch(const std::exception& e){std::cerr<<"Title music: "<<e.what()<<'\n';}
            }
        }
        pressedGame_=false;fieldHoverMiss_.reset();battleHover_.reset();
        if(audio_)audio_->pause(pauseAudio());
    }
    // Shared title rows (app_title_menu.h); file checks happen when the title opens.
    TitleState title_;
    std::string quickProblem_; // why the Quick Save cannot be continued
    void refreshTitle(){
#ifdef SERAPH_LAN_SAVE_TRANSFER
        title_.saveTransfer=true;
#endif
        if(!packageProblem_.empty())notice_="Game data: "+packageProblem_;
        title_.hasGame=bool(story_);
        title_.hasQuickSave=false;title_.quickSaveValid=false;title_.hasRecovery=false;
        quickProblem_="This Quick Save cannot be read.";
        try{
            if(nativeSaveExists(quickPath())){
                title_.hasQuickSave=true;
                quickProblem_=nativeSaveGameDataProblem(readNativeSaveSummary(quickPath()),identity());
                title_.quickSaveValid=quickProblem_.empty();
            }
        }catch(const std::exception&){title_.hasQuickSave=true;}
        try{
            const auto directory=reports();
            if(fs::is_directory(directory)&&!fs::is_empty(directory))
                title_.hasRecovery=latestNativeRecovery(directory,identity()).has_value();
        }catch(const std::exception&){}
    }
    TitleRow titleRow()const{
        const auto rows=playerTitleRows(title_,more_);
        return rows.at(std::size_t(std::clamp(cursor_,0,int(rows.size())-1)));
    }
    std::unique_ptr<AudioRuntime> makeAudio(){
        if(settings_.noAudio)return {};
        try{
            const auto cacheMiB=consolePlatform()==ConsolePlatform::nintendo3ds?8U:
                consolePlatform()==ConsolePlatform::vita?32U:96U;
            auto audio=std::make_unique<AudioRuntime>(settings_.root,createLinuxAudioOutput(playback_),
                createBackgroundMusicLoader(cacheMiB*1024*1024,openVorbisStreamFile));
            audio->setSoundtrack(soundtrack_);audio->setVolume(volume_);audio->setMuted(muted_);
            return audio;
        }catch(const std::exception& e){std::cerr<<"Audio unavailable. "<<e.what()<<'\n';return {};}
    }
    void game(std::unique_ptr<FieldStoryRuntime> next){
        titleAudio_.reset();
        audio_.reset();story_=std::move(next);map_.reset();fastForward_.stop();
        recording_.reset();
        paused_=run_=stopped_=false;vehicleRow_=quick_=-1;notice_.clear();
        if(capture_)capture_->startNativeSession();
        audio_=makeAudio();
        open(FrontPage::game);
    }
    void newGame(){
        auto candidate=std::make_unique<FieldStoryRuntime>(settings_.root);
        configureStoryFixedWidth10(*candidate);game(std::move(candidate));
    }
    void beginRecording(StorySuspend anchor){
        unsigned count=0;
        for(const auto& entry:anchor.journal.inputs)count+=entry.repeat;
        recording_=SuspendRecording{std::move(anchor),count};
        if(capture_)capture_->startNativeSession(*story_,recording_->save);
    }
    void installSuspend(StorySuspend saved){
        StorySuspendReplay replay(std::move(saved),settings_.root,identity());
        while(!replay.step(256)){}
        auto candidate=replay.take();
        auto anchor=replay.releaseSave();
        game(std::move(candidate));
        beginRecording(std::move(anchor));
        paused_=true;
        if(audio_)audio_->pause(true);
    }
    void load(const fs::path& path,std::optional<int> slot={}){
        const auto started=std::chrono::steady_clock::now();
        bool recovered=false;
        auto saved=readNativeSave(path,&recovered);
        if(slot)require(saveSlotAcceptsProfile(*slot,saved.debugProfile!=0),"The save does not belong in this slot");
        if(saved.suspend)installSuspend(storySuspendFromNativeSave(std::move(saved)));
        else{
            auto candidate=loadNativeSave(saved,settings_.root,configureStoryFixedWidth10,identity());
            adoptNativeSaveGameData(saved,*candidate,identity());
            game(std::move(candidate));
            StorySuspend anchor;
            anchor.anchor=std::move(saved);anchor.layout=storyFixedWidth10Layout;
            beginRecording(std::move(anchor));
        }
        if(recovered)notice_="Recovered the previous save from backup.";
        if(consoleFullscreen)std::cerr<<"Loaded "<<path.filename().string()<<" in "<<millisecondsSince(started)<<" ms\n";
    }
    void saveSession(){
        require(story_&&!stopped_&&recording_.has_value(),"Load a native save before capturing a session.");
        require(recording_->actions<=StorySuspend::maxInputs,"The session is too far from its anchor. Save and reload at a field safe point.");
        auto session=recording_->save;
        session.frame=story_->frame;session.map=story_->mapId;session.state=storyStateFingerprint(*story_);
        StorySuspendReplay validator(session,settings_.root,identity());
        while(!validator.step(256)){}
        validator.take();
        fs::create_directories(settings_.saveDir);
        writeNativeStorySuspend(sessionPath(),session);
        open(FrontPage::debug);cursor_=1;notice_="Session saved.";
    }
    void save(const fs::path& path,NativeSaveKind kind){
        require(story_&&!stopped_,"Saving needs a running game");
        const auto started=std::chrono::steady_clock::now();
        const auto now=std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();
        // Off a save point a save must return to the very spot, like a Quick Save.
        const bool resume=kind==NativeSaveKind::quick||(kind==NativeSaveKind::normal&&story_->fieldMenu.active()&&story_->fieldMenu.saveBoost);
        const auto state=resume?captureNativeFieldResume(*story_,kind,identity(),assets(),now):
            captureNativeSave(*story_,kind,identity(),assets(),now);
        fs::create_directories(settings_.saveDir);
        writeNativeSave(path,state);
        if(consoleFullscreen)std::cerr<<"Saved "<<path.filename().string()<<" in "<<millisecondsSince(started)<<" ms\n";
    }
    void clearSaveResult(bool saved){
        if(!story_||!story_->clearSaveAwaitingResult())return;
        StoryInput input;input.kind=StoryInput::Kind::clearSaveResult;input.amount=saved;recordInput(input);
    }
    void saveSelected(){
        save(slotPath(slot_),NativeSaveKind::normal);
        open(fileParent_);clearSaveResult(true);notice_="Game saved.";
    }
    // A save card from a summary: the same checks and location as Load Game.
    FileCard summaryCard(NativeSaveSummary info,int slot){
        FileCard card;card.exists=true;
        if(!saveSlotAcceptsProfile(slot,info.debugProfile!=0)){card.notice="This game uses a different kind of save slot.";return card;}
        if(auto why=nativeSaveGameDataProblem(info,identity());!why.empty()){card.notice=std::move(why);return card;}
        card.save=std::move(info);
        try{
            if(!saveLocations_)saveLocations_.emplace(settings_.root);
            card.location=saveLocations_->name(card.save->map,card.save->mapNameId,card.save->story);
        }catch(const std::exception&){card.location="Unknown location";}
        if(card.save->suspended)card.location="Session from "+card.location;
        return card;
    }
    // slot decides the kind of save the card may show (debugSaveSlot or not).
    FileCard fileCard(const fs::path& path,int slot){
        FileCard card;
        card.exists=nativeSaveExists(path);
        if(!card.exists){card.notice=slot==debugSaveSlot?"Reserved for debug saves":"Empty";return card;}
        try{return summaryCard(readNativeSaveSummary(path),slot);}
        catch(const std::exception&){card.notice="Save unavailable or incompatible.";return card;}
    }
    // The debug slot is listed in Developer mode only.
    int fileRows()const{return developer()||(story_&&story_->debugProfile)?totalSaveSlots:normalSaveSlots;}
    void files(FrontPage page){
        for(int i=0;i<totalSaveSlots;++i)summaries_[i]=fileCard(slotPath(i),i);
        fileParent_=page_;notice_.clear();open(page);
        // The newest file is the one most often wanted.
        std::uint64_t newest=0;
        for(int i=0;i<normalSaveSlots;++i)if(summaries_[i].save&&summaries_[i].save->savedAt>newest){newest=summaries_[i].save->savedAt;cursor_=i;}
    }
    void hostRequest(){
        if(!story_->menuHostReady())return;
        const auto action=story_->menuHostAction;
        StoryInput ack;ack.kind=StoryInput::Kind::menuHostAcknowledgement;ack.amount=int(action);
        recordInput(ack);
        if(action==FieldMenuHostAction::save)files(FrontPage::save);
        else{
            try{save(quickPath(),NativeSaveKind::quick);story_.reset();audio_.reset();open(FrontPage::title);notice_="Quick Save complete.";}
            catch(const std::exception& e){notice_=e.what();}
        }
    }
#ifdef SERAPH_LAN_SAVE_TRANSFER
    // The title menu owns destinations and save validation. The network worker
    // only exchanges a copy after each device confirms the pairing code.
    enum class LanPage {menu,source,network,destination,overwrite,done};
    LanPage lanPage_=LanPage::menu;
    std::unique_ptr<LanSaveTransfer> lan_;
    LanSaveStatus lanStatus_;
    bool lanSending_=false,lanConfirmed_=false;
    std::unique_ptr<NativeSaveState> lanIncoming_;
    struct LanSlot {int number;bool occupied;};
    std::vector<LanSlot> lanSlots_;
    // Save Transfer shows saves as the Load list does: a card per slot, the
    // save being sent, and the received save before it is kept.
    std::vector<FileCard> lanCards_;
    std::optional<FileCard> lanSendingCard_,lanIncomingCard_;
    bool lanCardPage()const{return lanPage_==LanPage::source||lanPage_==LanPage::destination;}
    int lanDestination_=0;

    fs::path lanPath(int slot)const{return slot==normalSaveSlots?quickPath():slotPath(slot);}
    std::string lanLabel(int slot)const{
        return slot==normalSaveSlots?"Quick Save":"File "+std::to_string(slot+1);
    }
    void lanPage(LanPage page,int selection=0){
        lanPage_=page;cursor_=selection;
        notice_.clear();pressedRow_.reset();
    }
    void lanFiles(bool source){
        lanSlots_.clear();lanCards_.clear();
        for(int i=0;i<=normalSaveSlots;++i){
            const auto path=lanPath(i);
            const bool occupied=source?fs::is_regular_file(path):nativeSaveExists(path);
            if(!source||occupied){
                lanSlots_.push_back({i,occupied});
                lanCards_.push_back(fileCard(path,i==normalSaveSlots?0:i));
            }
        }
        const auto empty=std::find_if(lanSlots_.begin(),lanSlots_.end(),[](const auto& slot){return !slot.occupied;});
        lanPage(source?LanPage::source:LanPage::destination,
                empty==lanSlots_.end()?0:int(empty-lanSlots_.begin()));
        if(source&&lanSlots_.empty())notice_="No ordinary saves or Quick Save found.";
    }
    void lanStart(std::vector<std::uint8_t> bytes={}){
        lanSending_=!bytes.empty();lanConfirmed_=false;lanStatus_={};
#ifdef CONSOLE_UPDATES
        updates_.suspend();
#endif
        lan_=std::make_unique<LanSaveTransfer>(std::move(bytes));
        lanPage(LanPage::network);
    }
    std::vector<std::string> lanRows()const{
        switch(lanPage_){
        case LanPage::menu:return {"Send a save","Receive a save","Back"};
        case LanPage::source:case LanPage::destination:{
            std::vector<std::string> rows;
            for(const auto& slot:lanSlots_)
                rows.push_back(lanLabel(slot.number)+(lanPage_==LanPage::source?"":slot.occupied?"   Saved":"   Empty"));
            return rows; // Cancel, or the page's Back button, leaves the list.
        }
        case LanPage::network:{
            if(lanStatus_.phase==LanSavePhase::pairing&&!lanConfirmed_)return {"Codes match","Cancel"};
            std::vector<std::string> rows;
            if(lanStatus_.phase==LanSavePhase::waiting&&!lanSending_)
                for(const auto& peer:lanStatus_.peers)rows.push_back(peer.label);
            rows.push_back("Cancel");
            return rows;
        }
        case LanPage::overwrite:return {"Replace","Choose another"};
        case LanPage::done:return {"Back"};
        }
        return {"Back"};
    }
    std::string lanHint()const{
        if(!notice_.empty())return notice_;
        switch(lanPage_){
        case LanPage::menu:return "Connect both devices to the same Wi-Fi or LAN.";
        case LanPage::source:return "Choose a save to copy. Your original stays on this device.";
        case LanPage::network:
            if(lanStatus_.phase==LanSavePhase::pairing)
                return lanConfirmed_?"Waiting for confirmation on the other device.":
                    "Confirm only if all characters match on both devices.";
            if(lanStatus_.phase==LanSavePhase::transferring)return "Transferring the save...";
            return lanSending_?"Waiting for the other device to choose Receive.":"Choose a sending device when it appears.";
        case LanPage::destination:return "Choose where to keep the received save.";
        case LanPage::overwrite:return "The save in this slot will be lost.";
        case LanPage::done:return {};
        }
        return {};
    }
    void lanReceive(const std::vector<std::uint8_t>& bytes){
        auto saved=std::make_unique<NativeSaveState>(decodeNativeSaveTransfer(bytes));
        if(const auto why=nativeSaveGameDataProblem(*saved,identity());!why.empty())throw std::runtime_error(why);
        // Run the same compatibility and field-restore checks as Load Game.
        // Validation uses a temporary runtime before offering a destination.
        loadNativeSave(*saved,settings_.root,configureStoryFixedWidth10,identity());
        lanIncoming_=std::move(saved);
        lanIncomingCard_=summaryCard(decodeNativeSaveSummary(bytes),0);
        lanFiles(false);
    }
    void lanPoll(){
        if(!lan_)return;
        const auto phase=lanStatus_.phase;
        const auto peers=lanStatus_.peers.size();
        lanStatus_=lan_->status();
        if(lanStatus_.phase==LanSavePhase::received){
            try{lanReceive(lan_->takeReceived());std::cerr<<"Save Transfer: received\n";}
            catch(const std::exception& e){lanPage(LanPage::done);notice_=e.what();std::cerr<<"Save Transfer: rejected: "<<e.what()<<'\n';}
            lan_.reset();
        }else if(lanStatus_.phase==LanSavePhase::sent||lanStatus_.phase==LanSavePhase::failed){
            lanPage(LanPage::done);
            notice_=lanStatus_.phase==LanSavePhase::sent?"Copy sent. Choose its slot on the receiving device.":lanStatus_.error;
            std::cerr<<"Save Transfer: "<<(lanStatus_.phase==LanSavePhase::sent?std::string("sent"):"failed: "+lanStatus_.error)<<'\n';
            lan_.reset();
        }else if(phase!=lanStatus_.phase||(peers==0&&!lanStatus_.peers.empty())){
            cursor_=0;pressedRow_.reset();
        }
    }
    void lanInstall(bool replace){
        const auto path=lanPath(lanDestination_);
        if(!replace&&nativeSaveExists(path)){
            lanPage(LanPage::overwrite,1);return;
        }
        lanIncoming_->kind=lanDestination_==normalSaveSlots?NativeSaveKind::quick:NativeSaveKind::normal;
        writeNativeSave(path,*lanIncoming_);
        lanIncoming_.reset();lanIncomingCard_.reset();
        lanPage(LanPage::done);notice_="Saved to "+lanLabel(lanDestination_)+".";
    }
    void lanBack(){
        if(lanPage_==LanPage::menu){open(FrontPage::title);return;}
        if(lanPage_==LanPage::overwrite){
            lanPage(LanPage::destination,lanDestination_);return;
        }
        lan_.reset();lanIncoming_.reset();lanIncomingCard_.reset();lanSendingCard_.reset();
        lanPage(LanPage::menu);
    }
    void lanAction(Action action){
        if(action==Action::cancel||action==Action::menu){lanBack();return;}
        const int rows=int(lanRows().size());
        if(!rows){if(action==Action::confirm)lanBack();return;}
        if(lanPage_==LanPage::overwrite&&(action==Action::left||action==Action::right)){cursor_=1-cursor_;return;}
        if(action==Action::up||action==Action::down)cursor_=(cursor_+(action==Action::up?rows-1:1))%rows;
        if(action==Action::previous||action==Action::next||action==Action::left||action==Action::right)
            cursor_=std::clamp(cursor_+(action==Action::previous||action==Action::left?-1:1)*std::max(1,pageRows_),0,rows-1);
        // (Page jumps stop at the ends; Up and Down wrap.)
        if(action!=Action::confirm)return;
        try{
            switch(lanPage_){
            case LanPage::menu:
                if(cursor_==0)lanFiles(true);
                else if(cursor_==1)lanStart();
                else lanBack();
                break;
            case LanPage::source:
                {
                    auto bytes=readNativeSaveTransfer(lanPath(lanSlots_[cursor_].number));
                    lanSendingCard_=lanCards_[std::size_t(cursor_)];
                    lanStart(std::move(bytes));
                }
                break;
            case LanPage::network:
                if(cursor_==rows-1)lanBack();
                else if(lanStatus_.phase==LanSavePhase::pairing){lan_->confirmPair();lanConfirmed_=true;cursor_=0;}
                else lan_->choose(lanStatus_.peers[cursor_]);
                break;
            case LanPage::destination:
                lanDestination_=lanSlots_[cursor_].number;lanInstall(false);
                break;
            case LanPage::overwrite:
                if(cursor_==0)lanInstall(true);
                else lanBack();
                break;
            case LanPage::done:lanBack();break;
            }
        }catch(const std::exception& e){notice_=e.what();}
    }
#endif
    std::vector<std::string> frontRows()const{
#ifdef SERAPH_LAN_SAVE_TRANSFER
        if(page_==FrontPage::saveTransfer)return lanRows();
#endif
        if(page_==FrontPage::options||page_==FrontPage::partyConfig){
            static constexpr const char* names[]{"Soundtrack","Master volume","Sound","Display","Controls","Window colors","Gameplay","Boosts",
                "Graphics","Game data","Back","Updates"};
            std::vector<std::string> rows;
            for(const int row:optionRows())rows.push_back(names[row]);
            return rows;
        }
        if(page_==FrontPage::display)return displayMenuLabels(display_.presentation,display_.fullscreen,display_.expanded,automaticFit(),
            layout_.field.integer?layout_.field.integerScale:0);
        if(page_==FrontPage::gameplay)return gameplayMenuLabels(gameplay_);
        if(page_==FrontPage::boosts)return boostMenuLabels(gameplay_,!boostTab());
        if(page_==FrontPage::graphics)return graphicsMenuLabels(graphics_,mobileAvailable(),bool(second_),canvas_.faceNames());
        if(page_==FrontPage::gameData)return gameDataRows();
        if(page_==FrontPage::pause){
            if(!developer())return {"Resume","Load Game","Options","Return to Title"};
            return {"Resume","Load Game","Options","Debug Tools","Return to Title"};
        }
        if(page_==FrontPage::debug)return {"Stop History","Save Session","Resume Session","Recover Field Checkpoint",
            "Story Inspector","Battle Inspector","Back"};
        if(page_==FrontPage::windowColors){
            const auto value=uiLookCorners()[windowCorner_];
            constexpr const char* corners[]{"Top left","Top right","Bottom left","Bottom right"};
            return {"Colors    "+(windowColors.preset==WindowPreset::seraph?std::string("Follow menu look"):asText(windowPresetNames[unsigned(windowColors.preset)])),std::string("Corner    ")+corners[windowCorner_],
                "Red    "+std::to_string(windowChannel(value,0)),"Green    "+std::to_string(windowChannel(value,1)),
                "Blue    "+std::to_string(windowChannel(value,2)),"Back"};
        }
        if(page_==FrontPage::overwrite)return {"Yes","No"};
        if(stopped_){
            if(!developer())return {"Continue","Title"}; // Friendly stop (owner decision).
            return {"Load Game","Recover Field Checkpoint","Debug Tools","Return to Title","Quit"};
        }
        std::vector<std::string> labels;
        for(auto row:playerTitleRows(title_,more_))labels.push_back(titleLabel(row,title_));
        return labels;
    }
    void fullscreen(){
        if(consoleFullscreen)return;
        display_.fullscreen=!(SDL_GetWindowFlags(window_)&SDL_WINDOW_FULLSCREEN_DESKTOP);
        applyFullscreen();saveDisplay();
    }
    void applyFullscreen(){
        if(consoleFullscreen)return;
        check(SDL_SetWindowFullscreen(window_,display_.fullscreen?SDL_WINDOW_FULLSCREEN_DESKTOP:0));
    }
    // Windowed size from the Window size preset, in device pixels.
    void applyWindowSize(){
        if(consoleFullscreen)return;
        const auto& p=display_.presentation;
        if(display_.fullscreen||!p.windowWidth||!p.windowHeight||(SDL_GetWindowFlags(window_)&SDL_WINDOW_MAXIMIZED))return;
        int width=0,height=0,drawable=0,drawableHeight=0;SDL_GetWindowSize(window_,&width,&height);
        SDL_GetRendererOutputSize(renderer_,&drawable,&drawableHeight);
        const double ratio=width>0&&drawable>0?double(drawable)/width:1.0;
        SDL_SetWindowSize(window_,int(p.windowWidth/ratio),int(p.windowHeight/ratio));
    }
    fs::path gameplayFile()const{
        return settings_.smoke.empty()?settingsHome()/"gameplay-options.txt":settings_.smoke/"gameplay-options.txt";
    }
    void saveGameplay(){
        if(!settings_.matrix.empty())return;
        try{saveGameplayPreferences(gameplayFile(),gameplay_);}
        catch(const std::exception&){notice_="Gameplay options could not be saved.";}
    }
    void saveDisplay(){
        if(!settings_.smoke.empty()||!settings_.matrix.empty())return;
        const auto file=settingsHome()/"preview-display.cfg";
        const auto temporary=desktopPreferenceTemporary(file);
        std::ofstream out(temporary);
        out<<serializeDisplayFile(display_.expanded,display_.debug,display_.fullscreen,display_.presentation);
        out.close();
        if(!finishDesktopPreference(out,temporary,file))notice_="Display preferences could not be saved.";
    }
    void ui(UiFamily family=UiFamily::panel,UiAnchor anchor=UiAnchor::center){
        if(place_){canvas_.space(place_->x,place_->y,place_->scale,place_->clip,place_->kx,place_->ky);return;}
        if(family==UiFamily::overlay&&hudOverlay_){canvas_.ui(*hudOverlay_,anchor);return;}
        canvas_.ui(family==UiFamily::panel?layout_.panel:layout_.overlay,anchor);
    }
    // The portrait band, its top-left at UI (0,0).
    void bandUi(){canvas_.space(band_.originX,band_.originY,band_.scale,band_.clip);}
    // Place design rectangle `design` (640x384 block coordinates) at band
    // position (x, y), at the band's scale.
    Placement bandPlace(Rect design,int x,int y)const{
        return {band_.originX+(x-design[0])*band_.scale,band_.originY+(y-design[1])*band_.scale,band_.scale,band_.clip};
    }
    // Re-flowed into the band: `design` lands at band (x, y), stretched or
    // squeezed horizontally to `width` (whole-pixel text and pictures).
    Placement bandReflow(Rect design,int x,int y,int width)const{
        const double k=design[2]>0?double(width)/design[2]:1.0,sc=band_.scale;
        return {band_.originX+x*sc-design[0]*k*sc,band_.originY+(y-design[1])*sc,sc,band_.clip,k,1};
    }
    // Presentation for this frame: landscape uses the shared layout; portrait
    // puts the picture at the top and the UI band under it.
    // What Automatic Screen fit means here: expanded on handhelds, a cropped
    // pixel-perfect picture on TVs and PCs. The 3DS keeps its own 1x view.
    ScreenFit automaticFit()const{
#if defined(__3DS__)
        return ScreenFit::custom;
#elif defined(__SWITCH__)
        return appletGetOperationMode()==AppletOperationMode_Handheld?ScreenFit::expanded:ScreenFit::pixelCrop;
#elif defined(__vita__) || defined(__ANDROID__) || defined(SERAPH_ROCKNIX_R36S)
        return ScreenFit::expanded;
#else
        return ScreenFit::pixelCrop;
#endif
    }
    ScreenFit screenFit()const{
        const auto fit=display_.presentation.fit;
        return fit==ScreenFit::automatic?automaticFit():fit;
    }
    // The hero's box in field scene pixels, for pixel-perfect crop.
    std::optional<SceneBox> heroBox()const{
        if(!story_||battle()||story_->lookActorSlot<0||story_->lookActorSlot>=64)return std::nullopt;
        using A=FieldActor;
        const auto& a=story_->actors->at(unsigned(story_->lookActorSlot));
        if(std::size_t(a[A::layer])>=story_->scroll.size())return std::nullopt;
        const auto& scroll=story_->scroll[std::size_t(a[A::layer])].base;
        const float x=float(a[A::pixelX]+a[A::offsetX]-scroll[0]),y=float(a[A::pixelY]+16-scroll[1]);
        return SceneBox{x-32,y-64,x+32,y+16};
    }
    // fieldView: the field frame of draw(); expandable says the field could
    // show more map than the 640x384 frame.
    PresentationLayout presentationFor(bool expandable,const std::optional<SceneBox>& focus={},bool fieldView=false){
        portrait_=portraitScreen(region_.width,region_.height);
        const auto fit=screenFit();
        bool expand=expandable&&(fit!=ScreenFit::custom||display_.expanded);
        const auto fitted=screenFitSettings(display_.presentation,fit,presentationViewport(region_,
            [&]{auto q=display_.presentation;if(fit!=ScreenFit::custom)q.aspect=AspectPreset::automatic;return q;}()),expand);
        const auto& p=fitted;
        // Menus re-flow at a whole scale (owner decision, 15 December) unless
        // the player chose another UI layout or scale in Display.
        const bool reflow=p.uiLayout==UiLayoutMode::adaptive&&p.uiScalePercent==100&&!p.uiFractional;
        if(!portrait_){
            auto l=computePresentationLayout(region_,p,expand,focus);
            if(fieldView&&fit==ScreenFit::pixelCrop&&l.field.cropped())
                if(const auto hero=heroBox())followFieldFocus(l.field,l.viewport,*hero,expand);
            // A framed field keeps dialogue and windows inside its picture.
            if(story_&&!expand&&!battle()&&!l.field.clip.empty())
                l.overlay=reflow?reflowUiSpace(l.field.clip,0.84,1.0):uiSpace(l.field.clip,p,UiFamily::overlay);
            else if(story_&&!battle()&&reflow)l.overlay=reflowUiSpace(l.viewport,0.84,1.0);
            if(reflow)l.panel=reflowUiSpace(l.viewport);
            return l;
        }
        const int bottom=touchPad_?touchPadTop(touchPadLayout(region_.width,region_.height))-8:region_.height;
        auto d=portraitLayout(region_.width,region_.height,bottom);
        portraitScale_=d.scale;
        // A free field grows downward to show more map; the band keeps room
        // for dialogue or the status strip. Battles keep their 384-high backdrop.
        if(story_&&expand&&!battle()){
            const int tall=std::max(d.picture.height,bottom-portraitFieldBand*d.scale);
            d.picture.height=tall;d.band={0,tall,region_.width,std::max(0,bottom-tall)};
        }
        const auto settings=portraitSettings(p,d.scale);
        PresentationLayout l;l.region=region_;l.viewport=d.picture;l.effects=d.picture;
        l.battle=battleSceneTransform(d.picture,settings,focus);
        l.field=fieldSceneTransform(d.picture,settings,expand&&!battle());
        l.overlay=fixedUiSpace(d.picture,d.scale);
        l.panel=reflow?reflowUiSpace({0,0,region_.width,bottom}):uiSpace({0,0,region_.width,bottom},p,UiFamily::panel);
        // Dialogue and the battle windows have the menus' text size.
        band_=fixedUiSpace(d.band,std::max(d.scale,partyPageScale(region_.width,region_.height)));
        portraitPage_=fixedUiSpace({0,0,region_.width,bottom},d.scale);
        return l;
    }
    Rect band(int y,int h,UiAnchor anchor)const{return rect(layout_.overlay.band(anchor,y,h));}
    // Shared with every frontend: app_display_menu.h.
    void displayAdjust(int row,int delta){
        if(consoleFullscreen&&(row==int(DisplayMenuRow::fullscreen)||row==int(DisplayMenuRow::windowSize))){
            notice_="The console sets the display size.";
            return;
        }
        const auto effect=adjustDisplayMenu(display_.presentation,display_.fullscreen,display_.expanded,row,delta);
        if(effect==DisplayMenuEffect::back){closeSettings();return;}
        if(effect==DisplayMenuEffect::fullscreen)applyFullscreen();
        if(effect==DisplayMenuEffect::windowSize)applyWindowSize();
        saveDisplay();
    }
    static std::string asText(std::wstring_view value){return {value.begin(),value.end()};}
    void openSettings(FrontPage page){
        settingsParent_=page_;settingsParentRow_=cursor_;notice_.clear();open(page);
    }
    // Config's tabs after the game's own page: FFSeraph, then Boosts.
    void openConfigTab(bool boosts){
        notice_.clear();
        if(boosts){settingsParent_=FrontPage::partyConfig;settingsParentRow_=configCursor_;}
        open(boosts?FrontPage::boosts:FrontPage::partyConfig);
        cursor_=boosts?boostCursor_:configCursor_;
    }
    // The bar and the question over the Boosts page take the input first.
    bool boostPopup(Action action){
        if(rateBar_){
            auto& bar=*rateBar_;
            const int step=action==Action::left?-1:action==Action::right?1:action==Action::up?10:action==Action::down?-10:0;
            if(step)bar.times=std::clamp(bar.times+step,1,boostSliderMost);
            else if(action==Action::confirm){
                gameplay_.boosts.values[std::size_t(bar.row)]=bar.times*100;rateBar_.reset();saveGameplay();syncAssists();
            }else if(action==Action::cancel||action==Action::menu)rateBar_.reset();
            return true;
        }
        if(boostAsk_){
            if(action==Action::left||action==Action::right||action==Action::up||action==Action::down)boostAnswer_=1-boostAnswer_;
            else if(action==Action::confirm){
                const int row=*boostAsk_;boostAsk_.reset();
                if(boostAnswer_==0){
                    StoryInput gift;gift.kind=StoryInput::Kind::boost;gift.amount=StoryBoosts::input(boostOfRow(row),1);
                    recordInput(gift);
                    notice_=row==int(BoostMenuRow::giftRestore)?"The party is restored.":"Done.";
                }
            }else if(action==Action::cancel||action==Action::menu)boostAsk_.reset();
            return true;
        }
        return false;
    }
    void boostAction(int delta){
        switch(adjustBoostMenu(gameplay_,cursor_,delta)){
        case BoostMenuEffect::changed:saveGameplay();syncAssists();break;
        case BoostMenuEffect::slider:{
            const int before=gameplay_.boosts.values[std::size_t(cursor_)];
            rateBar_=RateBar{cursor_,std::clamp(before/100,1,boostSliderMost),before};break;}
        case BoostMenuEffect::gift:
            if(!story_||stopped_)notice_="Load a game first.";
            else if(!story_->canGiveBoostGift())notice_="Use this while walking around or from the party menu.";
            else{boostAsk_=cursor_;boostAnswer_=1;}
            break;
        case BoostMenuEffect::back:closeSettings();break;
        default:break;
        }
    }
    void closeSettings(){
        open(settingsParent_);cursor_=settingsParentRow_;notice_.clear();
    }
    void saveBindings(){
        keys_.clear();pending_.clear();
        notice_=controls_.save()?"":"Controls could not be saved.";
    }
    void changeBinding(unsigned button,bool controller){
        const auto accepted=controls_.bind(bindingRows_.at(cursor_),button,controller);
        capturingBinding_=false;capturePad_.reset();capturedChord_=0;
        if(accepted){padPrompt_=controller;saveBindings();}
        else notice_="That binding conflicts with another action.";
    }
    void controlsAction(Action action){
        if(action==Action::cancel||action==Action::menu){closeSettings();return;}
        if(action==Action::left||action==Action::right){bindController_=!bindController_;return;}
        const int count=int(bindingRows_.size());
        if(action==Action::up||action==Action::down)
            cursor_=(cursor_+(action==Action::up?count+2:1))%(count+3);
        if(action!=Action::confirm)return;
        if(cursor_<count){
            if(!bindController_||controls_.controller){
                capturingBinding_=true;capturedChord_=0;capturePad_.reset();
                waitForPadRelease_=std::any_of(pad_.begin(),pad_.end(),[](const auto& entry){return entry.second.raw()!=0;});
            }
        }else if(cursor_==count){controls_.controller=!controls_.controller;saveBindings();}
        else if(cursor_==count+1){controls_.reset();saveBindings();}
        else closeSettings();
    }
    void colorAction(Action action){
        if(action==Action::cancel||action==Action::menu||(action==Action::confirm&&cursor_==5)){closeSettings();return;}
        if(action==Action::up||action==Action::down){cursor_=(cursor_+(action==Action::up?5:1))%6;return;}
        const bool fine=action==Action::previous||action==Action::next;
        if(!fine&&action!=Action::left&&action!=Action::right&&action!=Action::confirm)return;
        const int delta=action==Action::left||action==Action::previous?-1:1;
        if(cursor_==0)windowColors.select(delta);
        else if(cursor_==1){windowCorner_=unsigned((int(windowCorner_)+delta+4)%4);return;}
        else if(cursor_<5){
            const auto channel=unsigned(cursor_-2);
            // A change starts from the colors on screen, the menu look's own included.
            if(windowColors.preset==WindowPreset::seraph){windowColors.custom=uiLookCorners();windowColors.preset=WindowPreset::custom;}
            windowColors.setChannel(windowCorner_,channel,windowChannel(windowColors.corners()[windowCorner_],channel)+delta*(fine?1:16));
        }else return;
        notice_=windowColors.save()?"":"Window color preferences could not be saved.";
    }
    Soundtrack activeSoundtrack()const{
        if(story_&&inPartySettings()&&story_->battlePersistent.configSoundtrack>=0)
            return Soundtrack(story_->battlePersistent.configSoundtrack);
        return soundtrack_;
    }
    void option(int delta){
        if(cursor_==0){
            soundtrack_=activeSoundtrack()==Soundtrack::original?Soundtrack::chiptune:Soundtrack::original;
            if(story_&&inPartySettings()){
                StoryInput choice;choice.kind=StoryInput::Kind::menuSoundtrack;choice.amount=int(soundtrack_);
                recordInput(choice);
            }
            if(audio_&&(!intro_||story_->battlePersistent.configSoundtrack<0))audio_->setSoundtrack(soundtrack_);
        }else if(cursor_==1){volume_=std::clamp(volume_+10*delta,0,100);if(audio_)audio_->setVolume(volume_);}
        else if(cursor_==2){muted_=!muted_;if(audio_)audio_->setMuted(muted_);}
        else return;
        if(titleAudio_){
            titleAudio_->setSoundtrack(soundtrack_);titleAudio_->setVolume(volume_);titleAudio_->setMuted(muted_);
        }
        if(settings_.smoke.empty())saveAudioPreferences(settingsHome()/"audio-options.txt",{volume_,muted_,soundtrack_});
    }
    void frontAction(Action action){
        if(action==Action::fullscreen){fullscreen();return;}
#ifdef SERAPH_LAN_SAVE_TRANSFER
        if(page_==FrontPage::saveTransfer){lanAction(action);return;}
#endif
        if(page_==FrontPage::title&&intro_&&!intro_->ready()){
            if(action==Action::confirm){
                if(titleAudio_&&intro_->waitingForStart()){
                    try{titleAudio_->titleConfirmCue();}
                    catch(const std::exception& e){std::cerr<<"Title confirmation: "<<e.what()<<'\n';}
                }
                intro_->confirm();
            }
            return;
        }
        if(page_==FrontPage::controls){controlsAction(action);return;}
        if(page_==FrontPage::windowColors){colorAction(action);return;}
        if(page_==FrontPage::boosts&&boostPopup(action))return;
        if(configTab()&&(action==Action::previous||action==Action::next)){
            const bool boosts=boostTab();
            (boosts?boostCursor_:configCursor_)=cursor_;
            if(boosts!=(action==Action::next))openConfigTab(!boosts);
            else open(FrontPage::game);
            return;
        }
        if(page_==FrontPage::load||page_==FrontPage::save){
            if(action==Action::cancel||action==Action::menu){open(fileParent_);clearSaveResult(false);return;}
            if(action==Action::up||action==Action::down){cursor_=(cursor_+(action==Action::up?fileRows()-1:1))%fileRows();notice_.clear();}
            // Pages wrap like the rows do.
            if(action==Action::previous||action==Action::left||action==Action::next||action==Action::right){
                const int per=std::clamp(pageRows_,1,fileRows()),pages=(fileRows()+per-1)/per,page=cursor_/per;
                const int step=action==Action::previous||action==Action::left?pages-1:1;
                cursor_=((page+step)%pages)*per;notice_.clear();
            }
            if(action==Action::confirm){
                if(page_==FrontPage::load){
                    if(!summaries_[cursor_].save){notice_=summaries_[cursor_].notice;return;}
                    slot_=cursor_;confirmingLoad_=true;replacingSession_=false;open(FrontPage::overwrite);
                }else{
                    require(saveSlotAcceptsProfile(cursor_,story_->debugProfile!=0),"This game uses a different kind of save slot");
                    slot_=cursor_;
                    if(nativeSaveExists(slotPath(slot_))){confirmingLoad_=false;replacingSession_=false;open(FrontPage::overwrite);cursor_=1;}
                    else saveSelected();
                }
            }
            return;
        }
        if(action==Action::cancel||action==Action::menu){
            if(page_==FrontPage::title&&more_)closeMore();
            else if(page_==FrontPage::overwrite)cancelFilePrompt();
            else if(configTab()){
                configCursor_=boostCursor_=0;open(FrontPage::game);
                pointerPulse(actionMask(Action::cancel));
            }
            else if(page_==FrontPage::options||page_==FrontPage::pause)open(returnPage_);
            else if(page_==FrontPage::display||page_==FrontPage::gameplay||page_==FrontPage::graphics||page_==FrontPage::gameData||
                (page_==FrontPage::boosts&&!boostTab()))closeSettings();
            else if(page_==FrontPage::debug)open(debugParent_);
            else if(page_==FrontPage::stopHistory)open(FrontPage::debug);
            else if(page_==FrontPage::storyInspector||page_==FrontPage::battleInspector){
                const int from=page_==FrontPage::storyInspector?4:5;
                open(FrontPage::debug);cursor_=from;
            }
            return;
        }
        if(page_==FrontPage::storyInspector||page_==FrontPage::battleInspector){
            if(page_==FrontPage::battleInspector&&action==Action::confirm)revealEnemies_=!revealEnemies_;
            return;
        }
        if(page_==FrontPage::stopHistory){
            if(const int count=std::max(1,int(stops_.size()));action==Action::up||action==Action::down)
                cursor_=(std::clamp(cursor_,0,count-1)+(action==Action::up?count-1:1))%count;
            if(action==Action::confirm&&cursor_<int(stops_.size())){
                const auto& stop=stops_[cursor_];
                require(stop.prefix==DebugStopBundle::Prefix::native,"This stop has no native session to resume.");
                installSuspend(std::get<StorySuspend>(readDebugStopPrefix(stop)));
            }
            return;
        }
        const int rows=int(frontRows().size());
        if(action==Action::up||action==Action::down){cursor_=(cursor_+(action==Action::up?rows-1:1))%rows;if(settingsList())notice_.clear();}
        if(page_==FrontPage::overwrite&&(action==Action::left||action==Action::right))cursor_=1-cursor_;
        if(page_==FrontPage::display){
            const int back=int(DisplayMenuRow::back);
            if(cursor_<back&&(action==Action::left||action==Action::right||action==Action::confirm))
                displayAdjust(cursor_,action==Action::left?-1:1);
            else if(cursor_==back&&action==Action::confirm)closeSettings();
        }else if(page_==FrontPage::gameplay){
            if(action==Action::left||action==Action::right||action==Action::confirm){
                if(adjustGameplayMenu(gameplay_,cursor_,action==Action::left?-1:1))saveGameplay();
                else if(action==Action::confirm)closeSettings();
            }
        }else if(page_==FrontPage::boosts){
            if(action==Action::left||action==Action::right||action==Action::confirm)
                boostAction(action==Action::left?-1:action==Action::right?1:0);
        }else if(page_==FrontPage::gameData){
            if(action==Action::confirm){
                const int rows=int(frontRows().size());
                if(cursor_==rows-1)closeSettings();
                else if(cursor_==rows-2){
                    if(!fs::exists(settings_.root.parent_path()/gameDataManifestName))
                        notice_="The launcher checks this data on PC. Recheck is for exported data.";
                    else{
                        checkGameData(true);
                        notice_=dataCheck_&&dataCheck_->ok?"Game data checked: no problems.":"Game data: "+packageProblem_;
                    }
                }
            }
        }else if(page_==FrontPage::graphics){
            if(action==Action::left||action==Action::right||action==Action::confirm){
                if(GraphicsMenuRow(cursor_)==GraphicsMenuRow::back){if(action==Action::confirm)closeSettings();}
                else if(GraphicsMenuRow(cursor_)==GraphicsMenuRow::look||GraphicsMenuRow(cursor_)==GraphicsMenuRow::font){
                    adjustGraphicsMenu(graphics_,cursor_,action==Action::left?-1:1,int(canvas_.faceNames().size()));
                    saveGraphics();applyLook();
                }else if(GraphicsMenuRow(cursor_)==GraphicsMenuRow::overlay||GraphicsMenuRow(cursor_)==GraphicsMenuRow::animations){
                    adjustGraphicsMenu(graphics_,cursor_,action==Action::left?-1:1);saveGraphics();
                }else if(GraphicsMenuRow(cursor_)==GraphicsMenuRow::statusScreen||GraphicsMenuRow(cursor_)==GraphicsMenuRow::swapScreens||
                        GraphicsMenuRow(cursor_)==GraphicsMenuRow::secondSleep){
                    if(!second_)notice_="This device has one screen.";
                    else{adjustGraphicsMenu(graphics_,cursor_,action==Action::left?-1:1);saveGraphics();statusShown_.clear();}
                }else if(!mobileAvailable())notice_=graphicsMenuHint(cursor_,false);
                else if(adjustGraphicsMenu(graphics_,cursor_,action==Action::left?-1:1))saveGraphics();
            }
        }else if(page_==FrontPage::debug){
            if(action==Action::confirm){
                if(cursor_==0)open(FrontPage::stopHistory);
                else if(cursor_==1){
                    if(nativeSaveExists(sessionPath())){replacingSession_=true;open(FrontPage::overwrite);cursor_=1;}
                    else saveSession();
                }else if(cursor_==2){
                    if(nativeSaveExists(sessionPath()))load(sessionPath());
                    else notice_="No saved session found.";
                }else if(cursor_==3)recover();
                else if(cursor_==4)open(FrontPage::storyInspector);
                else if(cursor_==5){revealEnemies_=false;open(FrontPage::battleInspector);}
                else open(debugParent_);
            }
        }else if(page_==FrontPage::pause){
            if(action==Action::confirm){
                if(cursor_==0)open(FrontPage::game);
                else if(cursor_==1)files(FrontPage::load);
                else if(cursor_==2){returnPage_=FrontPage::pause;open(FrontPage::options);}
                else if(cursor_==3&&developer())openDebug();
                else open(FrontPage::title);
            }
        }else if(page_==FrontPage::options||page_==FrontPage::partyConfig){
            const int row=optionRow();
            if(action==Action::left||action==Action::right)option(action==Action::left?-1:1);
            if(action==Action::confirm)switch(row){
            case optionsBackRow:open(returnPage_);break;
            case displayRow:openSettings(FrontPage::display);break;
            case controlsRow:openSettings(FrontPage::controls);break;
            case colorsRow:openSettings(FrontPage::windowColors);break;
            case gameplayRow:openSettings(FrontPage::gameplay);break;
            case boostsRow:openSettings(FrontPage::boosts);break;
            case graphicsRow:openSettings(FrontPage::graphics);break;
            case gameDataRow:openSettings(FrontPage::gameData);break;
#ifdef CONSOLE_UPDATES
            case updatesRow:updates_.open();break;
#endif
            default:option(1);
            }
        }else if(page_==FrontPage::overwrite&&action==Action::confirm){
            if(cursor_==1)cancelFilePrompt();
            else if(replacingSession_){saveSession();replacingSession_=false;}
            else if(confirmingLoad_)load(slotPath(slot_),slot_);
            else saveSelected();
        }else if(action==Action::confirm){
            if(stopped_&&!developer()){
                // Continue from the last recovery point, else choose a save.
                if(cursor_==0){
                    if(latestNativeRecovery(reports(),identity()))recover();
                    else files(FrontPage::load);
                }else{stopped_=false;story_.reset();audio_.reset();notice_.clear();open(FrontPage::title);}
            }else if(stopped_){
                const int row=cursor_;
                if(row==0)files(FrontPage::load);
                else if(row==1)recover();
                else if(row==2)openDebug();
                else if(row==3){stopped_=false;story_.reset();audio_.reset();notice_.clear();open(FrontPage::title);}
                else live_=false;
            }else switch(titleRow()){
            case TitleRow::more:more_=true;cursor_=0;break;
            case TitleRow::back:closeMore();break;
            case TitleRow::newGame:newGame();break;
            case TitleRow::loadGame:files(FrontPage::load);break;
            case TitleRow::options:returnPage_=page_;open(FrontPage::options);break;
#ifdef SERAPH_LAN_SAVE_TRANSFER
            case TitleRow::saveTransfer:open(FrontPage::saveTransfer);lanPage(LanPage::menu);break;
#endif
            case TitleRow::resume:open(FrontPage::game);break;
            case TitleRow::quickSave:
                if(title_.quickSaveValid)load(quickPath());
                else notice_=quickProblem_;
                break;
            case TitleRow::recovery:recover();break;
            default:live_=false;
            }
        }
    }
    void closeMore(){more_=false;cursor_=int(playerTitleRows(title_,false).size())-1;}
    void cancelFilePrompt(){
        if(replacingSession_){open(FrontPage::debug);cursor_=1;replacingSession_=false;}
        else{open(confirmingLoad_?FrontPage::load:FrontPage::save);cursor_=slot_;}
    }
    void scriptButton(int id){
        StoryInput input;input.kind=StoryInput::Kind::scriptButton;input.amount=id;recordInput(input);
        StoryInput tick;tick.keys=fieldScriptButtonOnlyInput;step(tick);
    }
    void gameplayAction(Action action){
        if(action==Action::fullscreen){fullscreen();return;}
        if(action==Action::fastForward){
            if(nameEditing_||!story_||!sceneSkip())return;
            if(fastForward_.active())fastForward_.stop();
            else if(!fastForward_.start(*story_))notice_="Fast-forward works in scenes whose dialogue you have already seen.";
            return;
        }
        if(action==Action::speed){
            if(nameEditing_)return;
            gameplay_.gameSpeed=stepGameSpeed(gameplay_.gameSpeed,1);saveGameplay();return;
        }
        if(action==Action::pauseMenu){returnPage_=FrontPage::game;open(FrontPage::pause);return;}
        if(story_&&story_->scene.nameInput.active){nameAction(action);return;}
        if(action==Action::debug){openDebug();return;}
        if(action==Action::pause){
            // Start (P) opens the pause menu: Resume, Load Game, Options,
            // Return to Title. A restored session waits paused; there the
            // same button, or Confirm, resumes it.
            pending_.clear();battleBack_.reset();
            if(paused_){paused_=false;if(audio_)audio_->pause(false);return;}
            returnPage_=FrontPage::game;open(FrontPage::pause);
            return;
        }
        if(paused_){if(action==Action::confirm)gameplayAction(Action::pause);return;}
        if(action==Action::artwork){toggleArtwork();return;}
        if(action==Action::minimap){minimap_=!minimap_;return;}
        if(action==Action::options){
            returnPage_=page_;open(FrontPage::options);return;
        }
        if(map_){
            const auto mask=action==Action::map?actionMask(Action::cancel):actionMask(action);
            if(mask){
                const auto before=std::make_pair(map_->tab,map_->selection);
                const bool closes=map_->step(mask,[](int){});
                if(closes||before!=std::make_pair(map_->tab,map_->selection))menuCue(1);
                if(closes)map_.reset();
            }
            return;
        }
        if(vehicleRow_>=0){
            if(action==Action::cancel||action==Action::menu)vehicleRow_=-1;
            if(action==Action::up||action==Action::down)vehicleRow_=1-vehicleRow_;
            if(action==Action::confirm){
                const bool vehicle=vehicleRow_==1;vehicleRow_=-1;
                if(vehicle){if(const auto button=story_->confirmScriptButton())scriptButton(*button);}
                else pending_.insert(Action::confirm);
            }
            return;
        }
        if(quick_>=0){
            if(action==Action::up||action==Action::down)quick_=1-quick_;
            if(action==Action::cancel||action==Action::menu||action==Action::map)quick_=-1;
            if(action==Action::confirm){
                if(quick_==0){StoryInput input;input.keys=battleAutoToggleInput;step(input);}
                else if(quick_==1)run_=true;
                quick_=-1;
            }
            return;
        }
        if(run_&&(action==Action::cancel||action==Action::menu)){run_=false;return;}
        if((action==Action::cancel||action==Action::menu)&&story_->battleMenuPointable()){
            const auto menu=story_->battle.view();
            battleBack_=BattleBackRequest{menu.u64(0x6e20),menu.i32(0x6e18),bool(menu.u8(0x7c4c))};
            return;
        }
        if(action==Action::menu&&story_->canOpenFieldMenu()){
            StoryInput input;input.kind=StoryInput::Kind::fieldMenuRest;input.amount=int(soundtrack_);
            recordInput(input);return;
        }
        const auto menu=story_->fieldMenu.state.view();
        if((action==Action::previous||action==Action::next)&&fieldPage()&&menu.i32(0x10)==8){
            openConfigTab(action==Action::previous);return;
        }
        if(action==Action::map){
            if(quickAvailable()){quick_=0;battleBack_.reset();return;}
            if(story_->fieldShopOpen()){shopCommand_=-1;StoryInput input;input.keys=fieldShopTabKey;step(input);return;}
            if(story_->scriptButtonsShown()){
                for(const auto& b:*story_->scene.scriptButtons)if(b&&!b->select){scriptButton(b->id);return;}
            }
            if(story_->canOpenFieldMenu()&&story_->map.optionDc33&&story_->resources.miniMap())map_=story_->makeWorldMap();
            return;
        }
        if(action==Action::confirm&&dashAvailable()){
            if(const auto button=story_->confirmScriptButton()){
                if(story_->fieldInteractionAvailable())vehicleRow_=0;
                else scriptButton(*button);
                return;
            }
        }
        pending_.insert(action);
    }
    void input(Action action){
#ifdef CONSOLE_UPDATES
        if(updates_.visible()){
            updates_.input(action==Action::left?-1:action==Action::right?1:0,
                           action==Action::confirm,action==Action::cancel||action==Action::menu);
            pending_.clear();
            return;
        }
#endif
        const bool turns=action==Action::confirm||action==Action::cancel;
        if(action==Action::menu||action==Action::pause||(turns&&(page_!=FrontPage::game||(story_&&(story_->fieldMenu.active()||story_->fieldShopOpen()||map_||story_->scene.nameInput.active||story_->scene.helpInput.active)))))keepPicture();
        try{
#ifdef SERAPH_ROCKNIX_R36S
            if(updatePrompt_){
                if(action==Action::confirm||action==Action::cancel||action==Action::menu){
                    if(updatePrompt_->offer)updater_.respond(action==Action::confirm);
                    updatePrompt_.reset();
                    pending_.clear();
                }
                return;
            }
#endif
            if(action==Action::aspect)displayAdjust(int(DisplayMenuRow::aspect),1);
            else if(action==Action::expanded)displayAdjust(int(DisplayMenuRow::expandedField),1);
            else if(action==Action::screenshot){
                const auto directory=settings_.saveDir.parent_path()/"screenshots";
                fs::create_directories(directory);
                draw();
                const auto stamp=std::chrono::system_clock::now().time_since_epoch().count();
                canvas_.capture(directory/("ffseraph-"+std::to_string(stamp)+".bmp"));
                notice_="Screenshot saved.";
            }else if(action==Action::debug&&page_==FrontPage::title)openDebug();
            else if(page_==FrontPage::game)gameplayAction(action);
            else if(page_==FrontPage::pause&&action==Action::pause){menuCue(1);open(returnPage_);} // Start closes what it opened.
            else{
                // FFSeraph's own pages make the game's menu sound whenever
                // an action changes the page, the cursor or a row's value.
                const bool listed=!(page_==FrontPage::title&&intro_&&!intro_->ready());
                const auto page=page_;const int cursor=cursor_;
                const auto rows=listed?frontRows():std::vector<std::string>{};
                frontAction(action);
                if(listed&&int(action)<=int(Action::next)&&(page!=page_||cursor!=cursor_||(page_!=FrontPage::game&&rows!=frontRows())))menuCue(1);
            }
        }
        catch(const std::exception& e){
            if(story_&&page_==FrontPage::game&&(story_->pendingService||story_->retainedBoundary))stop(e);
            else{notice_=e.what();std::cerr<<notice_<<'\n';}
        }
    }
    void connect(int index){
        if(!SDL_IsGameController(index))return;
        Owned<SDL_GameController,SDL_GameControllerClose> pad(SDL_GameControllerOpen(index),SDL_GameControllerClose);
        if(pad)controllers_.insert_or_assign(SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pad.get())),std::move(pad));
    }
    std::optional<Action> keyboard(unsigned physical)const{
        if(!physical)return {};
        if(controls_.sharedCancelKey(physical))return dashAvailable()&&page_==FrontPage::game?Action::dash:Action::cancel;
        const auto logical=controls_.logicalKey(physical);
        for(int i=0;i<controlCount;++i)
            if(controlActions[i].key==logical&&desktopActions[i]!=Action::unavailable)return desktopActions[i];
        return {};
    }
    bool padHeld(int binding)const{
        if(binding<0)return false;
        const unsigned mask=controls_.pad[binding];
        const bool sharedDash=binding==dashControl&&mask==controls_.pad[cancelControl];
        return controls_.controller&&mask&&std::any_of(pad_.begin(),pad_.end(),[&](const auto& entry){
            const auto& state=entry.second;
            return (state.held&mask)==mask&&(!sharedDash||state.dashHold);
        });
    }
    void samplePad(SDL_JoystickID id,ControllerState& state){
        const auto raw=state.raw();
        if(!controls_.controller||state.waitForNeutral){
            state.held=0;state.dashHold=false;state.chords={};
            state.waitForNeutral=raw!=0;
            return;
        }
        if(capturingBinding_){
            state.held=0;
            state.chords={};
            if(!bindController_)return;
            if(waitForPadRelease_){
                waitForPadRelease_=std::any_of(pad_.begin(),pad_.end(),[](const auto& entry){return entry.second.raw()!=0;});
                return;
            }
            if(cursor_>=int(bindingRows_.size()))return;
            if(bindingRows_[cursor_]<gameplayControlCount){
                if(onePadButton(raw)){
                    changeBinding(raw,true);
                    state.waitForNeutral=true;
                }
            }else{
                if(raw&&!capturePad_)capturePad_=id;
                if(capturePad_!=id)return;
                if(twoPadButtons(raw))capturedChord_=raw;
                if(!raw){
                    if(capturedChord_)changeBinding(capturedChord_,true);
                    else capturePad_.reset();
                }
            }
            return;
        }
        const auto sample=state.chords.sample(raw,controls_);
        state.held=sample.held;
        const auto shared=controls_.pad[cancelControl]==controls_.pad[dashControl]?controls_.pad[dashControl]:0;
        if(!(sample.held&shared))state.dashHold=false;
        if(sample.pressed&shared)state.dashHold=page_==FrontPage::game&&dashAvailable();
        if(sample.pressed||std::any_of(sample.shortcuts.begin(),sample.shortcuts.end(),[](bool active){return active;})){
            padPrompt_=true;disarmPointer();
        }
        const auto page=page_;
        for(int i=0;i<controlCount;++i){
            const auto action=desktopActions[i];
            if(action==Action::unavailable||action==Action::dash)continue;
            const auto mask=controls_.pad[i];
            const bool pressed=i<gameplayControlCount?(sample.pressed&mask)!=0:sample.shortcuts[i];
            if(!pressed)continue;
            if(i==cancelControl&&mask==shared&&state.dashHold)continue;
            input(action);
            if(page_!=page||capturingBinding_)break;
        }
    }
    // What a tap on a settings page means, beside its rows (0 and up).
    static constexpr int settingsBack=-2,settingsUp=-3,settingsDown=-4,settingsLess=-5,settingsYes=-6,settingsNo=-7,settingsAccept=-8,settingsTab=-16;
    std::optional<int> settingAt(Point p)const{
        const auto view=pageView();
        if(rateBar_)return inside(p,view.sliderValue)?std::optional<int>(settingsAccept):std::nullopt;
        if(boostAsk_){
            for(std::size_t i=0;i<view.answers.size();++i)if(inside(p,view.answers[i]))return settingsYes-int(i);
            return {};
        }
        if(!view.answers.empty()){ // Yes and No are the rows of the page
            for(std::size_t i=0;i<view.answers.size();++i)if(inside(p,view.answers[i]))return int(i);
            return {};
        }
        for(const auto& c:view.commands)if(inside(p,c.rect))
            return c.key==0x400000U?settingsBack:c.key==settingsLessKey?settingsLess:settingsTab-int(c.key-settingsTabKey);
        for(const auto& a:view.scrollArrows)if(inside(p,Rect{a.rect[0]-8,a.rect[1]-6,a.rect[2]+14,a.rect[3]+12}))return a.down?settingsDown:settingsUp;
        for(const auto& m:view.members)if(inside(p,m.rect))return m.slot;
        return {};
    }
    void pickSetting(int target){
        if(target==settingsBack)input(Action::cancel);
        else if(target==settingsUp||target==settingsDown)input(target==settingsUp?Action::up:Action::down);
        else if(target==settingsLess)input(Action::left);
        else if(target==settingsYes||target==settingsNo){boostAnswer_=settingsYes-target;input(Action::confirm);}
        else if(target==settingsAccept)input(Action::confirm);
        else if(target<=settingsTab){
            const int tab=settingsTab-target,now=boostTab()?2:1;
            if(page_==FrontPage::controls){bindController_=tab==1;return;}
            if(tab!=now)input((now+1)%3==tab?Action::next:Action::previous);
        }else{cursor_=target;input(Action::confirm);}
    }
    // The bar follows a finger or a held mouse button.
    void dragRate(Point p){
        const auto bar=pageView().slider;
        if(!rateBar_||bar[2]<8)return;
        rateBar_->times=std::clamp(1+int(std::lround((p[0]-bar[0]-2)*(boostSliderMost-1)/(bar[2]-4))),1,boostSliderMost);
    }
    std::optional<int> rowAt(Point p)const{
        if(titleMenu()&&!intro_->ready())return 0;
        return menuPage()?settingAt(p):std::nullopt;
    }
    static bool inside(Point p,Rect r){return p[0]>=r[0]&&p[0]<r[0]+r[2]&&p[1]>=r[1]&&p[1]<r[1]+r[3];}
    static bool inside(Point p,PixelRect r){return inside(p,rect(r));}
    std::optional<Point> pointerIn(Point physical,UiFamily family,UiAnchor anchor)const{
        const auto& space=family==UiFamily::panel?layout_.panel:layout_.overlay;
        if(!inside(physical,space.clip))return {};
        return space.toDesign(physical[0],physical[1],anchor);
    }
    bool pointerHit(Point physical,UiFamily family,UiAnchor anchor,Rect box)const{
        const auto at=pointerIn(physical,family,anchor);
        return at&&inside(*at,box);
    }
    void battlePointer(int list,int row,bool pick){
        StoryInput input;
        input.kind=StoryInput::Kind::battlePointer;
        input.amount=(list<<16)|(row<<1)|int(pick);
        recordInput(input);
    }
    // A physical point in the units the look's battle windows are laid out in.
    std::optional<Point> battlePoint(Point physical,UiAnchor anchor)const{
        if(!portrait_)return pointerIn(physical,UiFamily::overlay,anchor);
        if(!inside(physical,band_.clip))return {};
        return Point{(physical[0]-band_.originX)/band_.scale,(physical[1]-band_.originY)/band_.scale};
    }
    UiAnchor battlePageAnchor()const{return battlePage_&&battlePage_->party?UiAnchor::topLeft:UiAnchor::top;}
    std::optional<std::pair<int,int>> battlePageHit(Point physical,unsigned index)const{
        const auto& page=*battlePage_;
        const auto at=battlePoint(physical,battlePageAnchor());
        if(!at)return {};
        if(index==5&&inventoryPage())for(int hand=0;hand<2;++hand)if(inside(*at,page.hands[std::size_t(hand)]))return std::pair{6,hand};
        std::size_t slot=1; // buttons[0] is Back
        if(!inventoryPage())for(const auto& b:story_->battleControls.targetButtons.at(index))if(b&&slot<page.buttons.size()){
            if(inside(*at,page.buttons[slot]))return std::pair{8,b->id+8};
            ++slot;
        }
        if(inside(*at,page.list)){
            const auto& list=*story_->battleScene.subLists.at(index);
            const int count=std::min(int(list.buttons.size()),int(story_->battleControls.rows.at(index).values.size()));
            for(int row=0;row<count;++row){
                const auto& button=*list.buttons[row];
                if(battlePageShows(index,row)&&!button.text.empty()&&inside(*at,battleRow(index,row)))return std::pair{int(index),row};
            }
        }
        return {};
    }
    std::optional<std::pair<int,int>> battleHit(Point physical,unsigned index)const{
        if(battlePage_&&index){
            if(const auto hit=battlePageHit(physical,index))return hit;
        }
        const bool targets=story_->battle.view().u8(0x7c4c)!=0;
        if(targets&&!battlePage_){
            for(const auto& b:story_->battleControls.targetButtons.at(index))
                if(b&&pointerHit(physical,UiFamily::overlay,corner(b->rect),b->rect))return std::pair{8,b->id+8};
        }
        std::optional<Point> point;
        if(!battlePage_||!index)point=battlePoint(physical,battleListAnchor(index));
        const auto box=battleListBox(index);
        if(!targetListHidden()&&point&&inside(*point,Rect{box[0]+4,box[1]+4,box[2]-8,box[3]-8})){
            const auto& list=*story_->battleScene.subLists.at(index);
            const auto& rows=story_->battleControls.rows.at(index);
            const bool compact=!index;
            const int first=compact?firstClassicCommand(rows,commandRowsShown()):0;
            int end=std::min(int(list.buttons.size()),int(rows.values.size()));
            if(compact)end=std::min(end,first+commandRowsShown());
            for(int row=first;row<end;++row){
                const auto& button=*list.buttons[row];
                if((compact||button.visible)&&!button.text.empty()&&inside(*point,battleRow(index,row)))
                    return std::pair{int(index),row};
            }
        }
        if(targets&&!drawingSecond_&&inside(physical,layout_.battle.clip)){
            const auto p=layout_.battle.toScene(physical[0],physical[1]);
            std::optional<std::pair<int,int>> best;
            double distance=0;
            for(const auto& [slot,box]:drawnBattleActors_){
                if(p[0]<box.left||p[0]>=box.right||p[1]<box.top||p[1]>=box.bottom)continue;
                const double dx=p[0]-(box.left+box.right)/2,dy=p[1]-(box.top+box.bottom)/2;
                const double d=dx*dx+dy*dy;
                if(!best||d<distance){best=std::pair{7,int(slot)};distance=d;}
            }
            return best;
        }
        return {};
    }
    bool pointBattle(Point physical,bool pick){
        const auto index=battleList();
        if(!index)return false;
        const auto& heading=story_->battleControls.headings.at(*index);
        const auto onBack=[&]{
            if(!battlePage_)return pointerHit(physical,UiFamily::overlay,inventoryPage()?UiAnchor::top:UiAnchor::topRight,heading->rect);
            const auto at=battlePoint(physical,battlePageAnchor());
            return at&&(inside(*at,battlePage_->back)||(!battlePage_->buttons.empty()&&inside(*at,battlePage_->buttons.front())));
        };
        if(*index&&heading&&heading->id==2&&onBack()){
            battleHover_.reset();
            if(pick)input(Action::cancel);
            return true;
        }
        const auto hit=battleHit(physical,*index);
        if(!hit){battleHover_.reset();return false;}
        if(!pick){
            if(battleHover_==hit)return true;
            battleHover_=hit;
            if(hit->first==6||hit->first==8)return true;
            if(hit->first<6&&story_->battleControls.rows.at(hit->first).cursor==hit->second)return true;
        }
        battlePointer(hit->first,hit->second,pick);
        return true;
    }
    void pointerTick(std::uint32_t keys=0,bool confirm=false){
        if(page_!=FrontPage::game||!story_||paused_||stopped_)return;
        StoryInput edge;
        edge.keys=keys;edge.confirm=confirm;
        if(story_->battleGame.current==3)edge.keys|=fieldSafeDashMotorInput;
        if(story_->fieldMenu.active())edge.keys|=partyMenuInput();
        step(edge);
    }
    void pointerPulse(std::uint32_t keys){
        pointerTick(keys);pointerTick();
    }
    bool fieldPage()const{return page_==FrontPage::game&&story_&&story_->fieldMenu.active()&&story_->fieldMenu.state.view().i32(4)==1;}
    // How the party menu's model reads directions. The Advance and Remaster
    // looks list the main commands in one column, which Up and Down walk.
    std::uint32_t partyMenuInput()const{
        const auto menu=story_->fieldMenu.state.view();
        const bool column=uiLook!=UiLook::ffd&&menu.i32(0x10)==0&&menu.i32(0x40)==0;
        return fieldItemsSortInput|fieldReserveInput|(column?0U:fieldMenuConsoleInput);
    }
    std::map<int,int> partyScroll_; // each party menu list's first shown row
    int partyScrollPage_=-1;
    std::map<std::string,int> partyWidths_;std::pair<int,double> partyFont_{-1,0};
    std::string placeName(){
        const auto& s=*story_;
        try{
            if(!saveLocations_)saveLocations_.emplace(settings_.root);
            std::optional<int> named;if(s.work.mapNameId)named=s.work.mapNameId;
            return saveLocations_->name(s.mapId,named,*s.banks.story);
        }catch(const std::exception&){return {};}
    }
    std::string playTime()const{
        const auto minutes=std::min(5999U,story_->frame/(30*60));
        return std::to_string(minutes/60)+":"+(minutes%60<10?"0":"")+std::to_string(minutes%60);
    }
    FieldMenuPresentation partyView(bool sprites=false){
        auto& s=*story_;auto& scene=s.scene;
        const auto frame=menuFrame();
        canvas_.ui(frame.space,UiAnchor::topLeft); // text is measured in the page's own units
        const auto state=s.fieldMenu.state.view();
        const int page=state.i32(0x10)*8+state.i32(0x38);
        if(page!=partyScrollPage_){partyScroll_.clear();partyScrollPage_=page;}
        auto style=pageStyle(frame.space);
        style.sprites=sprites;
        if(!state.i32(0x10)){style.location=placeName();style.time=playTime();}
        style.scroll=&partyScroll_;
        return partyPages(s.fieldMenu,scene.partyMembers->ids(),s.battlePersistent,s.memberTables,
            scene.money->wallets.at(scene.money->side),[&](int id){return s.battleSystemMessage(id);},
            s.banks.inventory.get(),style);
    }
    // A page's measures for the space it is drawn in, which must be current.
    PartyPageStyle pageStyle(const UiSpace& space){
        PartyPageStyle style;
        style.look=int(uiLook);style.width=space.width;style.height=space.height;
        style.line=canvas_.lineHeight(12);style.step=canvas_.linePitch(12);
        const auto hand=canvas_.handRoom();style.handTip=hand[0];style.handBody=hand[1];
        style.pointer=pointerEnabled_;
        style.slide=&slide_;
        if(pointerEnabled_&&pointerTouch_)style.finger=space.height>space.width?34:space.height<300||space.width<430?22:28;
        if(settings_.smoke.empty()&&settings_.shots.empty())
            style.clock=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-lastInput_).count();
        // Widths are kept while the font and scale stay: a full bag is long.
        if(partyFont_!=std::make_pair(graphics_.font,canvas_.unit())||partyWidths_.size()>4096){partyFont_={graphics_.font,canvas_.unit()};partyWidths_.clear();}
        style.measure=[this](const std::string& t){
            const auto [at,fresh]=partyWidths_.try_emplace(t,0);
            if(fresh)at->second=canvas_.measure(t,12);
            return at->second;
        };
        style.prompts=[this](std::string t){return prompts(std::move(t));};
        return style;
    }
    // Options and its pages, as the party menu's pages are laid out.
    std::optional<Point> pagePointer(Point physical,bool within=true)const{
        const auto f=pageFrame();
        if(within&&!inside(physical,f.space.clip))return {};
        return f.space.toDesign(physical[0],physical[1],UiAnchor::topLeft);
    }
    std::string colorHint()const{
        return cursor_==0?"A set of colors for every window, whatever the menu look.":cursor_==1?"The corner that Red, Green and Blue change.":
            cursor_<5?"{horizontal}: 16 steps, {members}: 1 step.":"Colors apply at once.";
    }
    void controlsPage(SettingsPage& page)const{
        page.tabs={"Keyboard","Controller"};page.tab=int(bindController_);page.note=prompts("{horizontal}: switch");
        const int count=int(bindingRows_.size());
        for(int i=0;i<count;++i){
            const int binding=bindingRows_[std::size_t(i)];
            SettingsRow row;
            row.label=binding==bindingFor(Action::pause)?"Pause menu":asText(controlActions[binding].label);
            row.value=bindingPicture(bindController_,binding);
            if(row.value.empty())row.value=bindController_?padName(controls_.pad[binding]):keyName(controls_.keys[binding]);
            if(capturingBinding_&&i==cursor_){row.value="...";row.changed=true;}
            page.rows.push_back(std::move(row));
        }
        page.rows.push_back({"Use a controller",controls_.controller?"On":"Off"});
        page.rows.push_back({"Restore defaults",""});page.rows.push_back({"Back",""});
        if(capturingBinding_)page.notice=bindController_?(bindingRows_[std::size_t(cursor_)]>=gameplayControlCount?
            "Hold two buttons together, then release. Esc or a tap cancels.":"Press a controller button. Esc or a tap cancels."):"Press a key.";
        else page.hint=cursor_<count?"{confirm} sets a new "+std::string(bindController_?"button.":"key."):
            cursor_==count?"Turn this off to ignore every controller.":cursor_==count+1?"Every key and button goes back to its default.":"";
    }
    // A save as the file pages show it.
    FileEntry fileEntry(const std::string& label,const FileCard& card)const{
        FileEntry e;e.label=label;e.notice=card.notice;e.location=card.location;
        if(!card.save)return e;
        const auto& save=*card.save;
        e.save=true;e.assisted=save.assisted;
        const auto minutes=std::min<std::uint32_t>(5999U,save.frames/(30*60));
        e.time=std::to_string(minutes/60)+":"+(minutes%60<10?"0":"")+std::to_string(minutes%60);
        e.gil=std::to_string(save.gil);
        for(int at=int(e.gil.size())-3;at>0;at-=3)e.gil.insert(std::size_t(at),",");
        e.gil+=" gil";
        auto& self=const_cast<Desktop&>(*this); // the shared names load on first use
        try{
            if(!fileArt_)self.fileArt_.emplace(settings_.root);
            auto& art=*self.fileArt_;
            for(std::size_t i=0;i<save.party.size();++i)if(save.party[i])try{
                const auto text=[&](int kind){return fieldMenuMemberText(save.party[i]->image.view(),art.tables,kind,art.jobs,[&](int id){return art.messages.at(std::size_t(id));});};
                auto& m=e.party[i];
                m.name=text(0);m.job=text(1);m.level=text(2);m.hp=text(4);m.maxHp=text(5);m.mp=text(6);m.maxMp=text(7);m.present=true;
            }catch(const std::exception&){ /* A newer job record cannot make a save unavailable. */ }
        }catch(const std::exception&){}
        return e;
    }
    const FileCard* pageFile(int file)const{ // the save behind FieldMenuPresentation::Face::file
#ifdef SERAPH_LAN_SAVE_TRANSFER
        if(page_==FrontPage::saveTransfer){
            if(file<0)return lanCardPage()||lanPage_==LanPage::overwrite?(lanIncomingCard_?&*lanIncomingCard_:nullptr):lanSendingCard_?&*lanSendingCard_:nullptr;
            return std::size_t(file)<lanCards_.size()?&lanCards_[std::size_t(file)]:nullptr;
        }
#endif
        return file>=0&&file<totalSaveSlots?&summaries_[std::size_t(file)]:nullptr;
    }
    FilePage filePageNow()const{
        FilePage page;page.id=int(page_);page.notice=notice_;
#ifdef SERAPH_LAN_SAVE_TRANSFER
        if(page_==FrontPage::saveTransfer){
            page.id+=int(lanPage_==LanPage::source);
            page.title=lanPage_==LanPage::source?"Send a save":"Keep the received save";
            page.hint=lanHint();
            for(std::size_t i=0;i<lanSlots_.size();++i)page.files.push_back(fileEntry(lanLabel(lanSlots_[i].number),lanCards_[i]));
            if(lanPage_!=LanPage::source&&lanIncomingCard_)page.pinned=fileEntry("Received",*lanIncomingCard_);
            page.cursor=cursor_;
            if(lanPage_==LanPage::overwrite){
                for(std::size_t i=0;i<lanSlots_.size();++i)if(lanSlots_[i].number==lanDestination_)page.cursor=int(i);
                page.question="Replace "+lanLabel(lanDestination_)+" with the received save?";page.answers=lanRows();page.answer=cursor_;
            }
            if(!page.files.empty())page.note=std::to_string(page.cursor+1)+" / "+std::to_string(page.files.size());
            return page;
        }
#endif
        const bool asking=page_==FrontPage::overwrite;
        if(asking&&replacingSession_){
            page.title="Save Session";page.question="Replace the saved session?";page.answers=frontRows();page.answer=cursor_;
            return page;
        }
        const bool loading=asking?confirmingLoad_:page_==FrontPage::load;
        page.id=int(loading?FrontPage::load:FrontPage::save); // the question keeps the list's place
        page.title=loading?"Load":"Save";page.hint=loading?"Choose a file to load.":"Choose a file to save in.";
        if(settings_.card)page.hint=settings_.card->game.title+". "+page.hint;
        const int rows=fileRows();
        for(int i=0;i<rows;++i)page.files.push_back(fileEntry(i==debugSaveSlot?"Debug File":"File "+std::to_string(i+1),summaries_[std::size_t(i)]));
        page.cursor=std::clamp(asking?slot_:cursor_,0,rows-1);
        page.note=std::to_string(page.cursor+1)+" / "+std::to_string(rows);
        if(asking){page.question=loading?"Load this file?":"Save over this file?";page.answers=frontRows();page.answer=cursor_;}
        return page;
    }
    CommandPage commandPageNow()const{
        CommandPage page;page.id=int(page_);page.rows=frontRows();page.cursor=cursor_;page.notice=notice_;
#ifdef SERAPH_LAN_SAVE_TRANSFER
        if(page_==FrontPage::saveTransfer){
            page.title="Save Transfer";page.hint=lanHint();
            if(lanPage_==LanPage::network){
                page.code=lanStatus_.code;
                if(lanSending_&&lanSendingCard_)page.file=fileEntry("Sending",*lanSendingCard_);
            }
            return page;
        }
#endif
        if(page_==FrontPage::pause){page.title="Pause";page.over=story_&&!stopped_;return page;}
        if(page_==FrontPage::debug){
            page.title="Debug Tools";if(story_)page.note="Map "+std::to_string(story_->mapId)+"  Frame "+std::to_string(story_->frame);
            return page;
        }
        page.title=stopped_?developer()?"Gameplay stopped":"Something went wrong":"FFSeraph";
        // Players get a plain explanation; the technical reason stays in the
        // report (and on screen in Developer mode).
        if(stopped_&&!developer()){
            page.notice.clear();
            page.hint=stopRecovery_?"Your game was saved just before this point. Continue from there, or return to the title.":
                "Continue lets you choose a save to load, or return to the title.";
        }
        return page;
    }
    // Where the logo stands: its place in the 640x384 picture, and the
    // picture's place on the page, which moves up and shrinks as needed for a
    // menu under it.
    static constexpr std::array<double,4> logoInPicture{120,48,400,246};
    struct TitlePlace {std::array<double,4> picture;Rect logo;bool below=false;};
    TitlePlace titlePlace(const PartyPageStyle& style,const UiSpace& space)const{
        const auto a=layout_.panel.toDesign(space.originX,space.originY,UiAnchor::center),b=layout_.panel.toDesign(space.originX+100*space.scale,space.originY+100*space.scale,UiAnchor::center);
        const double k=100/(b[0]-a[0]),W=style.width,H=style.height;
        TitlePlace place;
        const std::array<double,4> still{-a[0]*k,-a[1]*k,640*k,384*k};
        const auto logoOf=[&](const std::array<double,4>& at,double shift){
            const double q=at[2]/640;
            return Rect{int(at[0]+(logoInPicture[0]-shift)*q),int(at[1]+logoInPicture[1]*q),int(logoInPicture[2]*q),int(logoInPicture[3]*q)};
        };
        place.below=titleMenuBelow(style,logoOf(still,80));
        if(!place.below)return {still,logoOf(still,80),false};
        const double menu=5*(style.height>style.width?40:style.line+(H<300?4:12))+28;
        const double natural=logoInPicture[3]*k,size=std::clamp((H-menu-8)/natural,0.5,1.0),q=k*size;
        const double top=std::max(4.0,(H-menu-natural*size)/2.5);
        const std::array<double,4> done{W/2-320*q,top-logoInPicture[1]*q,640*q,384*q};
        const double t=intro_?intro_->progress():1.0;
        for(int i=0;i<4;++i)place.picture[std::size_t(i)]=still[std::size_t(i)]+(done[std::size_t(i)]-still[std::size_t(i)])*t;
        place.logo=logoOf(done,0);
        return place;
    }
    SettingsPage settingsPageNow()const{
        SettingsPage page;
        page.id=int(page_);page.cursor=cursor_;page.notice=notice_;
        const bool root=page_==FrontPage::options||page_==FrontPage::partyConfig;
        page.title=configTab()?"Config":root?"Options":page_==FrontPage::display?"Display":page_==FrontPage::graphics?"Graphics":
            page_==FrontPage::gameData?"Game data":page_==FrontPage::boosts?"Boosts":
            page_==FrontPage::controls?"Controls":page_==FrontPage::windowColors?"Window colors":"Gameplay";
        if(configTab()){page.tabs={"Game","FFSeraph","Boosts"};page.tab=boostTab()?2:1;page.note=prompts("{members}: switch");}
        if(page_==FrontPage::controls){controlsPage(page);return page;}
        const auto labels=frontRows();
        for(int i=0;i<int(labels.size());++i){
            SettingsRow row;const auto& text=labels[std::size_t(i)];
            const auto gap=text.find("    ");
            row.label=text.substr(0,gap);
            if(gap!=std::string::npos)row.value=text.substr(gap+4);
            row.adjust=!row.value.empty()&&page_!=FrontPage::gameData;
            if(root){
                const int option=optionRows()[std::size_t(i)];
                if(option==soundtrackRow)row.value=activeSoundtrack()==Soundtrack::original?"Original":"Chiptune";
                if(option==volumeRow)row.value=std::to_string(volume_)+"%";
                if(option==soundRow)row.value=muted_?"Off":"On";
                row.adjust=!row.value.empty();
            }
            if(page_==FrontPage::boosts){
                row.changed=boostRowChanged(gameplay_,i);
                const int id=boostOfRow(i);
                row.enabled=id<StoryBoosts::giftRestore||(story_&&!stopped_&&story_->canGiveBoostGift());
            }
            page.rows.push_back(std::move(row));
        }
        static constexpr const char* about[]{"The game's own music, or the chiptune version.","Volume of everything.","All sound on or off.",
            "Screen fit, zoom, window and full screen.","Keys and buttons.","The colors of every window.","Game speed, resuming and skipping seen scenes.",
            "EXP, AP and gil rates, helpers for battles, and gifts.","Menu look, font, Mobile assets and the second screen.","Checks the exported game files.",""};
        page.hint=root?about[optionRow()]:page_==FrontPage::gameplay?gameplayMenuHint(cursor_):page_==FrontPage::boosts?boostMenuHint(cursor_):
            page_==FrontPage::graphics?graphicsMenuHint(cursor_,mobileAvailable()):page_==FrontPage::display?displayMenuHint(cursor_,display_.presentation):
            page_==FrontPage::windowColors?colorHint():
            page_==FrontPage::gameData?"Recheck reads every gameplay file again, like a first start.":"";
        if(page_==FrontPage::windowColors){
            page.swatches.emplace();page.swatch=int(windowCorner_);
            for(unsigned i=0;i<4;++i)(*page.swatches)[i]=(uiLookCorners()[i]<<8)|255U;
        }
        if(rateBar_){page.slider.shown=true;page.slider.title=boostMenuLabel(rateBar_->row);page.slider.value=rateBar_->times;page.slider.most=boostSliderMost;}
        if(boostAsk_){
            const int row=*boostAsk_;
            page.question=std::string(boostMenuLabel(row))+"? The save will be marked Assisted.";page.answer=boostAnswer_;
        }
        return page;
    }
    FieldMenuPresentation pageView()const{
        auto& self=const_cast<Desktop&>(*this); // only the text measuring and the kept scroll positions change
        const auto frame=pageFrame();
        self.canvas_.ui(frame.space,UiAnchor::topLeft);
        auto style=self.pageStyle(frame.space);style.scroll=&self.settingsScroll_;
        FieldMenuPresentation view;
        if(settingsList()||page_==FrontPage::controls||page_==FrontPage::windowColors)return settingsPage(settingsPageNow(),style);
        bool cards=page_==FrontPage::load||page_==FrontPage::save||page_==FrontPage::overwrite;
#ifdef SERAPH_LAN_SAVE_TRANSFER
        cards=cards||(page_==FrontPage::saveTransfer&&(lanCardPage()||lanPage_==LanPage::overwrite));
#endif
        if(cards)view=filePage(filePageNow(),style);
        else if(titleMenu())view=titlePage({frontRows(),cursor_,notice_,versionLine(),titlePlace(style,frame.space).logo},style);
        else view=commandPage(commandPageNow(),style);
        pageRows_=view.pageRows;
        return view;
    }
    static std::string grouped(int value){
        auto text=std::to_string(value);
        for(int at=int(text.size())-3;at>(value<0?1:0);at-=3)text.insert(std::size_t(at),",");
        return text;
    }
    // Buy, Sell and Exit stand over the list as entries: 0 to 2 while the
    // cursor is on one, else -1. Theirs alone: the shop's model has no such
    // state, so they reach it only as the keys it already takes.
    int shopCommand_=-1;
    std::set<Action> shopHeld_; // directions kept from the list until they are let go
    bool shopListOpen()const{
        return story_&&story_->fieldShopOpen()&&(story_->fieldShop->phase==FieldShop::Phase::buy||story_->fieldShop->phase==FieldShop::Phase::sell);
    }
    template<class Pressed> void shopCommands(StoryInput& input,const Pressed& pressed){
        constexpr std::array<Action,4> directions{Action::up,Action::down,Action::left,Action::right};
        for(auto at=shopHeld_.begin();at!=shopHeld_.end();)at=pressed(*at)?std::next(at):shopHeld_.erase(at);
        const auto hold=[&]{for(auto a:directions)if(pressed(a))shopHeld_.insert(a);menuCue(1);};
        if(!shopListOpen())shopCommand_=-1;
        else{
            const auto& shop=*story_->fieldShop;
            const int stride=shop.selling()?2:1,count=int(shop.rows.size());
            const bool first=shop.cursor<stride,last=!count||shop.cursor/stride==(count-1)/stride;
            const bool up=pending_.count(Action::up)!=0,down=pending_.count(Action::down)!=0;
            if(shopCommand_<0){
                if((up&&first)||(down&&last)){shopCommand_=int(shop.selling());hold();}
            }else if(input.confirm){
                input.confirm=false;input.keys&=~actionMask(Action::confirm);
                if(shopCommand_==2)input.keys|=actionMask(Action::cancel);
                else if((shopCommand_==1)!=shop.selling())input.keys|=fieldShopTabKey;
                else menuCue(1);
                shopCommand_=-1;
            }else if(pending_.count(Action::left)||pending_.count(Action::right)){
                shopCommand_=(shopCommand_+(pending_.count(Action::left)?2:1))%3;hold();
            }else if((up||down)&&count){
                // Down enters the list at its top, Up at its end.
                shopCommand_=-1;
                if(down?first:last)hold();
            }
            if(shopCommand_>=0)for(auto a:directions)if(pressed(a))shopHeld_.insert(a);
        }
        for(auto a:shopHeld_)input.keys&=~actionMask(a);
    }
    ShopPage shopPageNow()const{
        const auto& s=*story_;const auto& shop=*s.fieldShop;const auto& game=s.battlePersistent;
        const auto& money=*s.scene.money;const auto& bag=*s.banks.inventory;
        const auto& counts=bag.counts.at(bag.activeBag);
        const bool spells=shop.definition.magic&&!shop.selling();
        const auto& names=spells?shop.magicNames:shop.itemNames;
        ShopPage page;
        page.title=shop.title;page.gil=grouped(money.wallets.at(money.side))+" "+shop.currency;page.notice=shop.notice;
        page.selling=shop.selling();page.command=shopCommand_;page.cursor=shop.cursor;page.columns=shop.selling()?2:1;
        for(const int id:shop.rows){
            ShopOffer offer;offer.name=names.at(std::size_t(id)).front();
            if(spells){
                const auto spell=game.magic.at(id).view();
                const bool known=(game.sharedMagic.at(game.bagSide).at(std::size_t(id>>3))&(1U<<(id&7)))!=0;
                offer.enabled=!known;offer.price=known?"Known":grouped(spell.i32(0x14));offer.icon=battleSpellListIcon(spell.u8(0x10),!known);
            }else{
                const auto item=game.items.at(id).view();
                offer.enabled=!shop.selling()||fieldShopSellable(item);
                offer.price=offer.enabled?grouped(shop.selling()?fieldShopSellPrice(item):item.i32(0x14)):"--";
                offer.count=std::to_string(counts.at(std::size_t(id)));offer.icon=battleItemListIcon(item.u8(0x10),offer.enabled);
            }
            page.offers.push_back(std::move(offer));
        }
        const int id=shop.cursor>=0&&shop.cursor<int(shop.rows.size())?shop.rows[std::size_t(shop.cursor)]:-1;
        if(id>=0){
            if(!spells)page.owned=std::to_string(counts.at(std::size_t(id)));
            if(names.at(std::size_t(id)).size()>1)page.hint=names[std::size_t(id)][1];
            page.item=names.at(std::size_t(id)).front();
        }
        if(shopCommand_>=0)page.hint=shopCommand_==0?"Buy from the shop.":shopCommand_==1?"Sell from your bag.":"Leave the shop.";
        page.compares=shop.hasEquipmentOffers(game);
        if(const int compared=shop.comparisonItem(game)){
            const auto comparison=fieldShopCompareEquipment(compared,s.scene.partyMembers->ids(),game,s.memberTables);
            page.equipped=std::to_string(comparison.equipped);
            const auto itemName=[&](int item){return item>0&&std::size_t(item)<shop.itemNames.size()&&!shop.itemNames[std::size_t(item)].empty()?shop.itemNames[std::size_t(item)].front():std::string("current gear");};
            const bool weapon=game.items.at(compared).view().u8(0x10)<=14;
            for(const auto& entry:comparison.party){
                ShopMember m;m.member=entry.member;
                const auto image=game.members.at(entry.member).view();
                for(unsigned c=0;c<0x30&&image.u8(c);++c)m.name+=char(image.u8(c));
                constexpr const char* marks[]{"Can't equip","Equal","Better","Worse","Equipped"};
                constexpr std::uint32_t colors[]{0x8295b2ff,0xe4e8f0ff,0x9be9b1ff,0xffadacff,0xffdc8eff};
                m.mark=marks[int(entry.mark)];m.color=colors[int(entry.mark)];
                const auto change=[&](const char* stat,std::int64_t value){
                    if(!value)return;
                    if(!m.change.empty())m.change+="  ";
                    m.change+=std::string(stat)+(value>0?" +":" ")+std::to_string(value);
                };
                change("ATK",entry.attack);change("DEF",entry.defense);change("MDEF",entry.magicDefense);
                const auto primary=weapon?entry.attack:entry.defense?entry.defense:entry.magicDefense;
                m.brief=entry.mark==FieldShopMark::unable?"--":entry.mark==FieldShopMark::equipped?"E":
                    primary?(primary>0?"+":"")+std::to_string(primary):"=";
                if(entry.removedOtherHand)m.detail="Takes off "+itemName(entry.removedOtherHand);
                else if(entry.replacedItem&&entry.mark!=FieldShopMark::equipped)m.detail="For "+itemName(entry.replacedItem);
                page.party.push_back(std::move(m));
            }
        }
        using Phase=FieldShop::Phase;
        page.asking=shop.phase==Phase::buyItem||shop.phase==Phase::buyMagic||shop.phase==Phase::sellItem;
        page.single=spells;page.quantity=shop.quantity;page.total=grouped(shop.total)+" "+shop.currency;
        return page;
    }
    std::map<int,int> shopScroll_;
    FieldMenuPresentation shopView(){
        const auto frame=menuFrame();
        canvas_.ui(frame.space,UiAnchor::topLeft);
        auto style=pageStyle(frame.space);style.scroll=&shopScroll_;
        return shopPage(shopPageNow(),style);
    }
    // The frame of the party menu or a shop, measured for the screen in
    // whole UI pixels.
    MenuFrame menuFrame()const{
        if(!story_||(!story_->fieldShopOpen()&&!story_->fieldMenu.active()))return {layout_.panel,menuPanelBounds(&layout_.panel)};
        return pageFrame();
    }
    MenuFrame pageFrame()const{
        const auto& panel=layout_.panel;
        PixelRect area=panel.clip;
        MenuFrame f{panel,{}};
        const int mx=int(panel.marginX*panel.scale),my=int(panel.marginY*panel.scale);
        if(area.width-2*mx>=320&&area.height-2*my>=240){area.x+=mx;area.y+=my;area.width-=2*mx;area.height-=2*my;}
        f.space=fixedUiSpace(area,partyPageScale(area.width,area.height,display_.presentation.uiScalePercent));
        f.bounds={0,0,f.space.width,f.space.height};f.page=true;
        return f;
    }
    std::optional<Point> partyPointer(Point physical)const{
        const auto f=menuFrame();
        if(!inside(physical,f.space.clip))return {};
        return f.space.toDesign(physical[0],physical[1],f.page?UiAnchor::topLeft:UiAnchor::center);
    }
    MenuCanvas fieldPanel()const{return {PixelRect{0,0,width,height},menuPanelBounds(&layout_.panel)};}
    bool pointShop(Point p,bool pick){
        const auto& shop=*story_->fieldShop;
        const auto view=shopView();
        const bool asking=!view.overlays.empty();
        for(std::size_t i=view.commands.size();i-->0;)if(const auto& c=view.commands[i];inside(p,c.rect)){
            // While a question is open only its own buttons and Back answer.
            if(asking&&c.key==fieldShopTabKey)break;
            if(pick){shopCommand_=-1;if(c.key==0x100000U)pointerTick(0,true);else pointerPulse(c.key);}
            return true;
        }
        if(asking)return true;
        for(const auto& a:view.scrollArrows)if(inside(p,Rect{a.rect[0]-8,a.rect[1]-6,a.rect[2]+14,a.rect[3]+12})){
            if(pick)pointerPulse(actionMask(a.down?Action::down:Action::up));
            return true;
        }
        int target=-1;
        for(const auto& m:view.members)if(inside(p,m.rect))target=m.slot;
        if(target<0||!shopListOpen())return false;
        shopCommand_=-1;
        const int columns=shop.selling()?2:1;
        for(int i=0;i<32&&shop.cursor!=target;++i){
            const int current=shop.cursor,delta=target/columns-current/columns;
            const auto action=delta>0&&current+columns>=int(shop.rows.size())?Action::left:
                delta<0?Action::up:delta>0?Action::down:target<current?Action::left:Action::right;
            pointerPulse(actionMask(action));
            if(!story_||!story_->fieldShopOpen()||story_->fieldShop.operator->()!=&shop||shop.cursor==current)return true;
        }
        if(pick&&shop.cursor==target)pointerTick(0,true);
        return true;
    }
    bool pointParty(Point point,bool pick){
        if(!fieldPage())return false;
        const auto menu=story_->fieldMenu.state.view();
        const int mode=menu.i32(0x10),phase=menu.i32(0x40);
        const auto hit=[&](Rect r){return inside(point,r);};
        {
            // Bar entries (Back, Sort, Optimize, tabs) and member cards take a tap directly.
            const auto view=partyView();
            const bool over=!view.overlays.empty()&&mode!=0; // a question is open over the page
            for(const auto& command:view.commands)if(hit(command.rect)&&(!over||command.key==0x400000U)){
                if(pick){if(command.key==fieldMenuTabKey)input(Action::next);
                    else if(command.key==fieldMenuBoostTabKey)input(Action::previous);
                    else pointerPulse(command.key==fieldMenuMemberKey?actionMask(Action::next):command.key);}
                return true;
            }
            if(!view.members.empty()){
                const bool all=mode==4?menu.i32(0x2b4)!=0:menu.u8(0x2c4)!=0;
                for(const auto& card:view.members)if(hit(card.rect)){
                    for(int i=0;!all&&menu.i32(0x30)!=card.slot&&i<8;++i){
                        pointerPulse(actionMask(card.slot>menu.i32(0x30)?Action::down:Action::up));
                        if(!fieldPage()||menu.i32(0x10)!=mode||menu.i32(0x40)!=phase)return true;
                    }
                    if(pick&&(all||menu.i32(0x30)==card.slot))pointerTick(0,true);
                    return true;
                }
                return false;
            }
        }
        const auto nearest=[&](const FieldMenuPresentation& view){
            return *std::min_element(view.selections.begin(),view.selections.end(),[&](Rect a,Rect b){
                const auto distance=[&](Rect r){
                    const double dx=point[0]-std::clamp(point[0],double(r[0]),double(r[0]+r[2]));
                    const double dy=point[1]-std::clamp(point[1],double(r[1]),double(r[1]+r[3]));
                    return dx*dx+dy*dy;
                };
                return distance(a)<distance(b);
            });
        };
        std::optional<Action> last;
        for(int i=0;i<32&&fieldPage();++i){
            const auto view=partyView();
            for(const auto& arrow:view.scrollArrows)if(hit({arrow.rect[0]-8,arrow.rect[1]-6,arrow.rect[2]+14,arrow.rect[3]+12})){
                if(pick)pointerPulse(actionMask(arrow.down?Action::down:Action::up));
                return true;
            }
            if(view.selections.empty())return false;
            if(std::any_of(view.selections.begin(),view.selections.end(),hit)){
                fieldHoverMiss_.reset();if(pick)pointerTick(0,true);return true;
            }
            const auto focus=nearest(view);
            const Point center{focus[0]+focus[2]/2.0,focus[1]+focus[3]/2.0};
            std::optional<Rect> window;
            for(const auto& candidate:view.windows)if(inside(center,candidate)&&
                (!window||candidate[2]*candidate[3]<(*window)[2]*(*window)[3]))window=candidate;
            // From an entry of the bar the way down leads to the list.
            const bool fromBar=(story_->fieldMenu.itemSortFocus||story_->fieldMenu.commandFocus>=0)&&
                std::any_of(view.lists.begin(),view.lists.end(),hit);
            if(!window||(!hit(*window)&&!fromBar))return false;
            const auto miss=std::make_tuple(focus,int(point[0])/16,int(point[1])/16);
            if(!pick&&i==0&&fieldHoverMiss_==miss)return true;
            const auto next=point[1]<focus[1]?Action::up:point[1]>=focus[1]+focus[3]?Action::down:
                point[0]<focus[0]?Action::left:Action::right;
            const auto opposite=[](Action a){return a==Action::up?Action::down:a==Action::down?Action::up:
                a==Action::left?Action::right:Action::left;};
            if(last&&next==opposite(*last)){fieldHoverMiss_=miss;return true;}
            pointerPulse(actionMask(next));
            if(!fieldPage()||menu.i32(0x10)!=mode||menu.i32(0x40)!=phase)return true;
            const auto after=partyView();
            if(after.selections.empty()||nearest(after)==focus){fieldHoverMiss_=miss;return true;}
            last=next;
        }
        return true;
    }
    bool fieldBackAvailable()const{
        const auto& scene=story_->scene;
        return story_->fieldMenu.active()||story_->fieldShopOpen()||scene.helpInput.active||scene.yesNo.active||
            story_->chapterGateVisible()||story_->clearSave||story_->worldMap;
    }
    bool fieldTextWaiting()const{
        const auto& scene=story_->scene;
        return !fieldBackAvailable()&&!scene.nameInput.active&&
            (scene.message.active()||scene.sentences.awaitingInput()||(story_->loop&&story_->loop->awaitingKey()));
    }
    // The World Map: rows, the tabs and Back. Both the map the game opens and
    // the one of the map button take the same steps as buttons.
    void pointMap(Point p,bool pick){
        const auto current=[&]()->const FieldWorldMap&{return map_?*map_:*story_->worldMap;};
        const auto press=[&](std::uint32_t key){if(map_){if(map_->step(key,[](int){}))map_.reset();menuCue(1);}else pointerPulse(key);};
        const auto view=mapView(current());
        for(const auto& c:view.commands)if(inside(p,c.rect)){if(pick)press(c.key);return;}
        for(const auto& row:view.members)if(inside(p,row.rect)){
            for(int i=0;i<64&&(map_||story_->worldMap)&&current().selection!=row.slot;++i){
                const int before=current().selection;
                press(actionMask(before<row.slot?Action::down:Action::up));
                if(!(map_||story_->worldMap)||current().selection==before)break;
            }
            if(pick&&(map_||story_->worldMap))press(actionMask(Action::confirm));
            return;
        }
    }
    void pointHelp(Point p,bool pick){
        const auto view=helpView();const auto& help=story_->scene.helpInput;
        for(const auto& c:view.commands)if(inside(p,c.rect)){if(pick)pointerPulse(c.key);return;}
        for(const auto& row:view.members)if(inside(p,row.rect)){
            for(int i=0;i<32&&help.active&&help.current==1&&help.column!=row.slot;++i){
                const int before=help.column;pointerPulse(actionMask(before<row.slot?Action::down:Action::up));
                if(help.column==before)break;
            }
            if(pick&&help.active&&help.column==row.slot)input(Action::confirm);
            return;
        }
    }
    void gamePointer(Point physical,bool pick){
        // On a portrait phone the menus are under the picture.
        if(!story_||stopped_||!inside(physical,portrait_?region_:layout_.viewport))return;
        if(paused_){if(pick&&battle())input(Action::confirm);return;}
        if(typed_.typing()){if(pick)typed_.finish();return;}
        if(quick_>=0||vehicleRow_>=0){
            const bool quick=quick_>=0;
            const auto box=quick?battleQuickBox:fieldChoiceBox;
            const int pitch=quick?battleQuickPitch:fieldChoicePitch;
            const auto at=pointerIn(physical,UiFamily::panel,quick?UiAnchor::topLeft:UiAnchor::center);
            if(at&&inside(*at,Rect{box[0]+5,box[1]+5,box[2]-10,pitch*2})){
                (quick?quick_:vehicleRow_)=int((*at)[1]-box[1]-5)/pitch;
                if(pick)input(Action::confirm);
            }
            return;
        }
        if(battle()){
            if(!pointBattle(physical,pick)&&pick&&!story_->battleMenuPointable())input(Action::confirm);
            return;
        }
        const auto& scene=story_->scene;
        if(map_||story_->worldMap){
            if(const auto at=pagePointer(physical))pointMap(*at,pick);
            return;
        }
        if(story_->fieldMenu.active()&&!story_->fieldShopOpen()){
            if(const auto at=partyPointer(physical))pointParty(*at,pick);
            return;
        }
        if(story_->fieldShopOpen()){
            if(const auto at=partyPointer(physical))pointShop(*at,pick);
            return;
        }
        if(scene.nameInput.active){
            // A tap or click picks a letter or command; the name itself
            // opens the system keyboard where there is one.
            if(const auto at=pagePointer(physical)){
                const auto view=nameView();
                for(const auto& cell:view.members)if(inside(*at,cell.rect)){
                    nameScreen_.cursor=cell.slot;if(pick)nameChoose();
                    return;
                }
                if(pick&&nameScreen_.keyboard&&inside(*at,view.view)){
                    nameScreen_.cursor=nameGridCells+int(NameCommand::keyboard);nameChoose();
                }
            }
            return;
        }
        if(scene.helpInput.active){
            if(const auto at=pagePointer(physical))pointHelp(*at,pick);
            return;
        }
        if(scene.yesNo.active){
            const auto& choice=scene.yesNo;
            if(const auto at=pointerIn(physical,UiFamily::overlay,corner(choice.rect))){
                const auto& r=choice.rect;
                if(inside(*at,Rect{r[0]+5,r[1]+5,r[2]-10,48*choice.visibleRows()})){
                    const int target=choice.first+int((*at)[1]-r[1]-5)/48;
                    for(int i=0;i<choice.visibleRows()&&scene.yesNo.active&&choice.cursor!=target;++i)
                        pointerPulse(actionMask(choice.cursor<target?Action::down:Action::up));
                    if(pick&&scene.yesNo.active&&choice.cursor==target)pointerTick(0,true);
                }
            }
            return;
        }
        const auto pointChoice=[&](Rect box,int pitch,int selected){
            const auto at=pointerIn(physical,UiFamily::panel,UiAnchor::center);
            if(!at||!inside(*at,Rect{box[0]+5,box[1]+5,box[2]-10,pitch*2}))return;
            const int target=int((*at)[1]-box[1]-5)/pitch;
            if(target!=selected)pointerPulse(actionMask(target<selected?Action::up:Action::down));
            if(pick)pointerTick(0,true);
        };
        if(story_->chapterGateVisible()){
            pointChoice({350,190,278,84},35,scene.connect->selection);
            return;
        }
        if(story_->clearSave&&!story_->clearSaveAwaitingResult()&&story_->clearSave->state!=1){
            pointChoice({245,235,150,79},34,story_->clearSave->selection);
            return;
        }
        if(pick&&story_->scriptButtonsShown()){
            for(const auto& b:*scene.scriptButtons)if(b){
                const Rect r{b->x,b->y,b->width,b->height};
                if(pointerHit(physical,UiFamily::overlay,corner(r),r)){scriptButton(b->id);return;}
            }
        }
        if(pick&&fieldTextWaiting())input(Action::confirm);
    }
    void pointerWheel(const SDL_MouseWheelEvent& wheel){
        if(pointerEnabled_&&menuPage()){
            const int by=std::clamp<int>(wheel.y,-7,7);
            if(rateBar_)rateBar_->times=std::clamp(rateBar_->times+by,1,boostSliderMost);
            else if(!boostAsk_)cursor_=std::clamp(cursor_-by,0,std::max(0,(page_==FrontPage::load||page_==FrontPage::save?fileRows():page_==FrontPage::controls?int(bindingRows_.size())+3:int(frontRows().size()))-1));
            return;
        }
        if(!pointerEnabled_||page_!=FrontPage::game||!story_||paused_||stopped_||map_||quick_>=0||vehicleRow_>=0)return;
        const int steps=std::clamp<int>(wheel.y,-8,8);
        const int count=wheel.direction==SDL_MOUSEWHEEL_FLIPPED?-steps:steps;
        if(!count)return;
        if(battle()){
            const auto index=battleList();if(!index)return;
            const auto& rows=story_->battleControls.rows.at(*index);
            if(rows.cursor<0||rows.values.empty())return;
            const int row=std::clamp(rows.cursor-count*std::max(1,rows.columns),0,int(rows.values.size())-1);
            if(row!=rows.cursor){battleHover_.reset();battlePointer(int(*index),row,false);}
        }else if(fieldPage()||story_->fieldShopOpen()){
            for(int i=0;i<std::abs(count)&&(fieldPage()||story_->fieldShopOpen());++i)
                pointerPulse(actionMask(count>0?Action::up:Action::down));
        }
    }
    // --- Lists under a finger (ListRoll in menu_motion.h) -------------------
    // A drag moves the list, not the cursor; the cursor only comes along to
    // stay in view, so that buttons go on from there. Dragging is never a tap.
    enum class ListKind {own,party,shop,battle,map,help};
    struct Grab {FieldMenuPresentation::ListView view;ListKind kind;unsigned index;double y;bool moved;};
    struct Roll {ListRoll list;FieldMenuPresentation::ListView view;ListKind kind;unsigned index;};
    std::optional<Grab> grab_;std::optional<Roll> roll_;
    ListSlide slide_;
    bool pointerTouch_=false;
    static double most(const FieldMenuPresentation::ListView& v){return double(v.rows-v.visible)*v.rowHeight;}
    // The list at a point and the point's height in its units.
    std::optional<Grab> listAt(Point physical){
        std::optional<Point> at;FieldMenuPresentation view;Grab grab{};
        if(page_!=FrontPage::game){
            if(!menuPage())return {};
            at=pagePointer(physical);view=pageView();grab.kind=ListKind::own;
        }else if(!story_||paused_||stopped_)return {};
        else if(battle()){
            const auto index=battleList();
            if(!index||!*index||!battlePage_||battlePage_->down||!inventoryPage())return {};
            const auto& page=*battlePage_;const auto& rows=story_->battleControls.rows.at(*index);
            at=battlePoint(physical,battlePageAnchor());grab.kind=ListKind::battle;grab.index=*index;
            const int count=(int(rows.values.size())+page.columns-1)/std::max(1,page.columns);
            if(count>page.visible)view.listViews.push_back({0,page.list,page.rowHeight,count,page.visible,page.columns,rows.cursor,double(battlePageFirst_*page.rowHeight),false});
        }else if(story_->fieldShopOpen()){
            if(!shopListOpen())return {};
            at=partyPointer(physical);view=shopView();grab.kind=ListKind::shop;
        }else if(fieldPage()){at=partyPointer(physical);view=partyView();grab.kind=ListKind::party;}
        else if(map_||story_->worldMap){at=pagePointer(physical);view=mapView(map_?*map_:*story_->worldMap);grab.kind=ListKind::map;}
        else if(story_->scene.helpInput.active){at=pagePointer(physical);view=helpView();grab.kind=ListKind::help;}
        else return {};
        if(at)for(const auto& v:view.listViews)if(inside(*at,v.rect)){grab.view=v;grab.y=(*at)[1];return grab;}
        return {};
    }
    std::optional<Point> listPoint(ListKind kind,Point physical)const{
        // The same units as in listAt, also outside the page.
        if(kind==ListKind::own||kind==ListKind::map||kind==ListKind::help)return pagePointer(physical,false);
        if(kind==ListKind::battle)return battlePoint(physical,battlePageAnchor());
        const auto f=menuFrame();return f.space.toDesign(physical[0],physical[1],f.page?UiAnchor::topLeft:UiAnchor::center);
    }
    // Whether a press on a list was taken: it stops one that still rolls.
    bool grabList(Point physical){
        grab_.reset();
        auto found=listAt(physical);
        if(!found){endRoll();return false;}
        const bool stops=roll_&&roll_->kind==found->kind&&roll_->view.id==found->view.id;
        if(stops){
            found->moved=true;found->y+=roll_->list.offset(); // y + offset stays constant under a finger
            roll_->list.hold(roll_->list.offset(),menuClock());
        }else{endRoll();found->y+=found->view.offset;}
        grab_=std::move(found);
        return stops;
    }
    void dragList(Point physical){
        const auto at=listPoint(grab_->kind,physical);
        if(!at)return;
        const double offset=grab_->y-(*at)[1];
        if(!grab_->moved){
            if(std::abs(offset-grab_->view.offset)<7)return;
            grab_->moved=true;grab_->y+=offset<grab_->view.offset?-7:7; // no jump where the drag begins
            pressedRow_.reset();pressedGame_=false;
            roll_=Roll{{},grab_->view,grab_->kind,grab_->index};
            roll_->list.hold(grab_->view.offset,menuClock());
        }
        if(roll_){roll_->list.move(grab_->y-(*at)[1],menuClock(),most(roll_->view));rollStep();}
    }
    // The finger is off; true when it moved the list and was no tap.
    bool dropList(){
        const bool moved=grab_&&grab_->moved;
        if(moved&&roll_)roll_->list.release(menuClock(),roll_->view.rowHeight,most(roll_->view));
        grab_.reset();
        return moved;
    }
    void endRoll(){roll_.reset();slide_={};}
    int rollCursor(){
        if(!roll_)return -1;
        const auto& r=*roll_;
        switch(r.kind){
        case ListKind::own:return page_!=FrontPage::game&&menuPage()?cursor_:-1;
        case ListKind::shop:return shopListOpen()?story_->fieldShop->cursor:-1;
        case ListKind::battle:{
            const auto index=story_&&page_==FrontPage::game&&battle()?battleList():std::nullopt;
            return index&&*index==r.index?story_->battleControls.rows.at(*index).cursor:-1;
        }
        case ListKind::map:return page_==FrontPage::game&&story_&&(map_||story_->worldMap)?std::max(0,(map_?*map_:*story_->worldMap).selection):-1;
        case ListKind::help:return story_&&page_==FrontPage::game&&story_->scene.helpInput.active&&(r.view.id==611)==helpReading()?
            helpReading()?helpTop_:story_->scene.helpInput.column:-1;
        case ListKind::party:
            if(fieldPage())for(const auto& v:partyView().listViews)if(v.id==r.view.id)return v.cursor;
            return -1;
        }
        return -1;
    }
    void rollStep(){
        if(!roll_)return;
        roll_->list.step(menuClock());++inputSerial_;
        const auto view=roll_->view;const auto kind=roll_->kind;
        const double offset=roll_->list.offset(),top=offset/view.rowHeight;
        slide_={kind==ListKind::battle?-1:view.id,offset};
        if(kind==ListKind::battle)battlePageFirst_=int(std::lround(top));
        if(view.id==611)helpTop_=int(std::lround(top)); // a text has no cursor to bring along
        const int first=int(std::ceil(top-0.45)),last=int(std::floor(top+0.45))+view.visible-1;
        int cursor=rollCursor();
        if(cursor<0){endRoll();return;}
        for(int i=0;i<4;++i){
            const int row=cursor/view.columns,step=row<first?1:row>last?-1:0;
            if(!step||view.id==611)break;
            if(kind==ListKind::map&&map_)map_->step(actionMask(step>0?Action::down:Action::up),[](int){});
            else if(kind==ListKind::own)cursor_=std::clamp(cursor_+step,0,view.rows-1);
            else if(kind==ListKind::battle){
                const int count=int(story_->battleControls.rows.at(roll_->index).values.size());
                battleHover_.reset();battlePointer(int(roll_->index),std::clamp(cursor+step*view.columns,0,count-1),false);
            }else pointerPulse(actionMask(step>0?Action::down:Action::up));
            const int now=rollCursor();
            if(now<0||now==cursor)break;
            cursor=now;
        }
        if(roll_&&roll_->list.resting()){
            // The list keeps its place by its first row from here on.
            const int at=int(std::lround(top));
            if(kind==ListKind::own||kind==ListKind::map||kind==ListKind::help)settingsScroll_[view.id]=at;
            else if(kind==ListKind::shop)shopScroll_[view.id]=at;
            else if(kind==ListKind::party)partyScroll_[view.id]=at;
            endRoll();
        }
    }
    void disarmPointer(){
        grab_.reset();endRoll();
        pointerEnabled_=false;ignoreClick_=false;pressedRow_.reset();pressedGame_=false;
        fieldHoverMiss_.reset();battleHover_.reset();
    }
    void pointer(const SDL_Event& e){
        if(e.type==SDL_MOUSEWHEEL){pointerWheel(e.wheel);return;}
        const bool motion=e.type==SDL_MOUSEMOTION;
        const auto physical=pointerPixels(motion?e.motion.x:e.button.x,motion?e.motion.y:e.button.y);
        const auto point=pagePointer(physical);
        if(capturingBinding_){ // a tap takes back the wait for a key or button
            if(e.type==SDL_MOUSEBUTTONDOWN&&pointerEnabled_){capturingBinding_=false;capturePad_.reset();capturedChord_=0;ignoreClick_=true;return;}
            if(e.type==SDL_MOUSEBUTTONUP)ignoreClick_=false;
            return;
        }
        if(motion){
            if(!pointerEnabled_)return;
            if(grab_){dragList(physical);return;}
            if(rateBar_){if(rateBar_->drag)dragRate(pagePointer(physical,false).value_or(Point{0,0}));return;}
            if(page_==FrontPage::game)gamePointer(physical,false);
            else if(point)if(const auto row=rowAt(*point);row&&*row>=0)cursor_=*row;
            return;
        }
        const bool left=e.button.button==SDL_BUTTON_LEFT,right=e.button.button==SDL_BUTTON_RIGHT;
        if(!left&&!right)return;
        if(e.type==SDL_MOUSEBUTTONDOWN){
            pointerTouch_=e.button.which==SDL_TOUCH_MOUSEID;
            if(!pointerEnabled_){pointerEnabled_=true;ignoreClick_=true;return;}
            if(ignoreClick_)return;
            if(rateBar_&&point&&left){
                const auto bar=pageView().slider;
                if(inside(*point,Rect{bar[0]-10,bar[1]-10,bar[2]+20,bar[3]+20})){rateBar_->drag=true;dragRate(*point);return;}
            }
            if(left&&!rateBar_&&!boostAsk_&&grabList(physical)){pressedRow_.reset();pressedGame_=false;return;}
            pressedGame_=page_==FrontPage::game;
            pressedRow_=!pressedGame_&&point?rowAt(*point):std::nullopt;
            if(pressedRow_&&left&&*pressedRow_>=0)cursor_=*pressedRow_;
            return;
        }
        if(ignoreClick_){ignoreClick_=false;return;}
        if(!pointerEnabled_)return;
        if(left&&dropList()){pressedRow_.reset();pressedGame_=false;return;}
        if(rateBar_&&rateBar_->drag){rateBar_->drag=false;return;}
        const auto origin=pressedRow_;pressedRow_.reset();
        const bool inGame=pressedGame_&&page_==FrontPage::game;
        pressedGame_=false;
        if(inGame){
            if(left)gamePointer(physical,true);
            else if(story_&&!paused_&&(map_||quick_>=0||vehicleRow_>=0||run_||story_->battleMenuPointable()||fieldBackAvailable()))
                input(Action::cancel);
            return;
        }
        if(!point||page_==FrontPage::game)return;
        if(right){input(Action::cancel);return;}
        const auto target=rowAt(*point);
        if(origin&&origin==target){
            pickSetting(*origin);
        }
    }
    std::array<double,2> pointerPixels(int x,int y)const{
        if(!window_)return {double(x),double(y)}; // an Android second display: surface pixels
        int w=0,h=0;SDL_GetWindowSize(window_,&w,&h);
        return {double(x)*region_.width/std::max(1,w),double(y)*region_.height/std::max(1,h)};
    }
    void event(const SDL_Event& e){
        if(e.type==SDL_QUIT||e.type==SDL_APP_TERMINATING){live_=false;return;}
#ifdef CONSOLE_UPDATES
        if(updates_.visible()&&(e.type==SDL_MOUSEMOTION||e.type==SDL_MOUSEBUTTONDOWN||
            e.type==SDL_MOUSEBUTTONUP||e.type==SDL_MOUSEWHEEL||e.type==SDL_FINGERDOWN||
            e.type==SDL_FINGERMOTION||e.type==SDL_FINGERUP))return;
#endif
#ifdef SERAPH_ROCKNIX_R36S
        if(updatePrompt_&&(e.type==SDL_MOUSEMOTION||e.type==SDL_MOUSEBUTTONDOWN||
            e.type==SDL_MOUSEBUTTONUP||e.type==SDL_MOUSEWHEEL))return;
#endif
        if(e.type==SDL_WINDOWEVENT&&e.window.event==SDL_WINDOWEVENT_FOCUS_LOST){
            keys_.clear();pad_.clear();pending_.clear();disarmPointer();fingers_.clear();touchHeld_.clear();
        }
        if(e.type==SDL_KEYDOWN||e.type==SDL_CONTROLLERBUTTONDOWN||e.type==SDL_FINGERDOWN||e.type==SDL_MOUSEBUTTONDOWN||
           e.type==SDL_MOUSEWHEEL)noteInput();
        // Back from the Wii U's HOME Menu: the windows' pictures are gone.
        if(consolePlatform()==ConsolePlatform::wiiu&&e.type==SDL_WINDOWEVENT&&e.window.event==SDL_WINDOWEVENT_SHOWN){
            statusShown_.clear();secondAsleep_=false;++inputSerial_;
        }
        if(gamePadMirrors()&&(e.type==SDL_FINGERDOWN||e.type==SDL_FINGERMOTION||e.type==SDL_FINGERUP||
            e.type==SDL_MOUSEMOTION||e.type==SDL_MOUSEBUTTONDOWN||e.type==SDL_MOUSEBUTTONUP)){
            // The GamePad shows the TV's picture: its touches belong there.
            SDL_Event touch=e;
            const Uint32 main=SDL_GetWindowID(window_);
            int w=1,h=1,gw=1,gh=1;
            SDL_GetWindowSize(window_,&w,&h);SDL_GetWindowSize(second_->window,&gw,&gh);
            Uint32& from=e.type==SDL_MOUSEMOTION?touch.motion.windowID:
                e.type==SDL_MOUSEBUTTONDOWN||e.type==SDL_MOUSEBUTTONUP?touch.button.windowID:touch.tfinger.windowID;
            if(from==second_->id){
                from=main;
                if(e.type==SDL_MOUSEMOTION){touch.motion.x=e.motion.x*w/gw;touch.motion.y=e.motion.y*h/gh;}
                else if(e.type==SDL_MOUSEBUTTONDOWN||e.type==SDL_MOUSEBUTTONUP){touch.button.x=e.button.x*w/gw;touch.button.y=e.button.y*h/gh;}
                event(touch);
                return;
            }
        }
        if(second_){
            // Taps on the second screen act on the windows it shows; SDL
            // sends them as mouse events too, so the finger events go unused.
            const Uint32 from=e.type==SDL_FINGERDOWN||e.type==SDL_FINGERMOTION||e.type==SDL_FINGERUP?e.tfinger.windowID:
                e.type==SDL_MOUSEMOTION?e.motion.windowID:e.type==SDL_MOUSEBUTTONDOWN||e.type==SDL_MOUSEBUTTONUP?e.button.windowID:
                e.type==SDL_MOUSEWHEEL?e.wheel.windowID:0;
            const bool mouse=e.type==SDL_MOUSEMOTION||e.type==SDL_MOUSEBUTTONDOWN||e.type==SDL_MOUSEBUTTONUP||e.type==SDL_MOUSEWHEEL;
            if(from&&from==second_->id&&!screensSwapped()){
                if(mouse)secondPointer(e);
                return;
            }
            if(from&&from==second_->id){
                // Swapped: the game is on the second screen. Its taps act as
                // clicks on the game, in that screen's own size.
                if(mouse){
                    const bool tap=e.type==SDL_MOUSEMOTION?e.motion.which==SDL_TOUCH_MOUSEID:
                        e.type!=SDL_MOUSEWHEEL&&e.button.which==SDL_TOUCH_MOUSEID;
                    exchangeScreens();
                    if(tap||!window_)pointerEnabled_=true;
                    try{pointer(e);}catch(const std::exception& error){if(page_==FrontPage::game&&story_)stop(error);}
                    exchangeScreens();
                }
                return;
            }
        }
        if(e.type==SDL_FINGERDOWN||e.type==SDL_FINGERMOTION||e.type==SDL_FINGERUP){
            if(!statusScreenInput(e.tfinger.windowID))touch(e.tfinger,e.type);
            return;
        }
        if((e.type==SDL_MOUSEMOTION&&statusScreenInput(e.motion.windowID))||
           ((e.type==SDL_MOUSEBUTTONDOWN||e.type==SDL_MOUSEBUTTONUP)&&statusScreenInput(e.button.windowID))||
           (e.type==SDL_MOUSEWHEEL&&statusScreenInput(e.wheel.windowID)))return;
        // Taps arrive as mouse clicks too: ignore them while a finger is on
        // the pad, and let a tap elsewhere act at once (no arming click).
        const bool touchMouse=(e.type==SDL_MOUSEMOTION&&e.motion.which==SDL_TOUCH_MOUSEID)||
            ((e.type==SDL_MOUSEBUTTONDOWN||e.type==SDL_MOUSEBUTTONUP)&&e.button.which==SDL_TOUCH_MOUSEID);
        if(touchMouse&&!fingers_.empty())return;
        if(touchMouse)pointerEnabled_=true;
        if(e.type==SDL_MOUSEMOTION||e.type==SDL_MOUSEBUTTONDOWN||e.type==SDL_MOUSEBUTTONUP||e.type==SDL_MOUSEWHEEL){
            try{pointer(e);}
            catch(const std::exception& error){
                if(page_==FrontPage::game&&story_)stop(error);
                else notice_=error.what();
            }
            return;
        }
        if(e.type==SDL_CONTROLLERDEVICEADDED)connect(e.cdevice.which);
        if(e.type==SDL_CONTROLLERDEVICEREMOVED){
            controllers_.erase(e.cdevice.which);
            pad_.erase(e.cdevice.which);
            if(capturePad_==e.cdevice.which){capturePad_.reset();capturedChord_=0;}
        }
        if(e.type==SDL_KEYDOWN||e.type==SDL_KEYUP){
            const auto code=e.key.keysym.scancode;
            if(e.type==SDL_KEYUP){keys_.erase(code);return;}
            const auto physical=portableKey(e.key.keysym.sym);
            padPrompt_=false;disarmPointer();touchPad_=settings_.touchPad;
            if(capturingBinding_){
                if(e.key.repeat)return;
                if(physical==desktop::keyEscape&&bindController_){capturingBinding_=false;capturePad_.reset();capturedChord_=0;}
                else if(!bindController_&&physical)changeBinding(physical,false);
                return;
            }
            if(page_==FrontPage::controls&&bindController_&&physical==desktop::keyDelete&&cursor_<int(bindingRows_.size())){
                if(DesktopControls::validPad(0,bindingRows_[cursor_]))changeBinding(0,true);
                return;
            }
            if(nameEditing_&&story_&&physical==desktop::keyBack&&!story_->scene.nameInput.text.empty()){
                auto value=story_->scene.nameInput.text;value.pop_back();editName(value);return;
            }
            const auto action=keyboard(physical);
            if(!action)return;
            if(nameEditing_&&*action!=Action::confirm&&physical!=desktop::keyEscape&&
                ((physical>='A'&&physical<='Z')||(physical>='0'&&physical<='9')||physical==desktop::keySpace))return;
            // Held directions repeat from tick(), the same for keys and pads.
            if(!e.key.repeat){keys_[code]=*action;input(*action);}
        }
        if(e.type==SDL_TEXTINPUT&&nameEditing_&&story_){
            auto value=story_->scene.nameInput.text;
            for(const unsigned char c:std::string(e.text.text))if(c>=32&&c<127&&value.size()<6)value+=char(c);
            editName(value);
            nameScreen_.toDone(); // typing leaves Enter on Done
            // The Wii U sends the whole name on OK and leaves its keyboard open.
            if(consolePlatform()==ConsolePlatform::wiiu)SDL_StopTextInput();
        }
        if(e.type==SDL_CONTROLLERBUTTONDOWN||e.type==SDL_CONTROLLERBUTTONUP){
            const bool nintendo=nintendoLayout(e.cbutton.which);
            const auto bit=nintendo?exchangeXY(portableButton(e.cbutton.button)):portableButton(e.cbutton.button);
            if(!bit)return;
            if(e.type==SDL_CONTROLLERBUTTONDOWN&&controls_.controller){
                padPrompt_=true;disarmPointer();touchPad_=settings_.touchPad;nintendoPadPrompts=nintendo;padFamily=controllerFamily(e.cbutton.which);
            }
            auto& state=pad_[e.cbutton.which];
            if(e.type==SDL_CONTROLLERBUTTONDOWN)state.buttons|=bit;
            else state.buttons&=~bit;
            samplePad(e.cbutton.which,state);
        }
        if(e.type==SDL_CONTROLLERAXISMOTION){
            using namespace desktop;
            auto& state=pad_[e.caxis.which];
            const auto axis=e.caxis.axis;
            const int value=e.caxis.value;
            const auto before=state.raw();
            if(axis==SDL_CONTROLLER_AXIS_TRIGGERLEFT||axis==SDL_CONTROLLER_AXIS_TRIGGERRIGHT){
                const unsigned bit=axis==SDL_CONTROLLER_AXIS_TRIGGERLEFT?leftTrigger:rightTrigger;
                if(value>=(controllerTriggerPress*32767+254)/255)state.axes[2]|=bit;
                else state.axes[2]&=~bit;
            }else if(axis==SDL_CONTROLLER_AXIS_LEFTX||axis==SDL_CONTROLLER_AXIS_LEFTY){
                const auto index=axis==SDL_CONTROLLER_AXIS_LEFTX?0:1;
                if(std::abs(value)<=controllerStickDeadZone)state.axes[index]=0;
                else
                    state.axes[index]=index==0?(value>0?padDpadRight:padDpadLeft):(value>0?padDpadDown:padDpadUp);
            }
            if(state.raw()!=before){
                if(controls_.controller&&(state.raw()&~before)){padPrompt_=true;disarmPointer();touchPad_=settings_.touchPad;}
                samplePad(e.caxis.which,state);
            }
        }
    }
    // ---- Name screen (app_name_screen.h)
    NameScreen nameScreen_;
    static bool systemKeyboard(){
#if defined(__ANDROID__) || defined(__SWITCH__) || defined(__3DS__) || defined(__vita__) || defined(__PS4__) || defined(__WIIU__) || defined(__PS3__) || defined(__XSDK__)
        return SDL_HasScreenKeyboardSupport()==SDL_TRUE;
#else
        return false; // a computer types directly
#endif
    }
    void nameChoose(){
        auto& name=story_->scene.nameInput;
        if(name.stage!=1)return;
        if(!nameScreen_.onCommand()){
            if(int(name.text.size())>=nameLength){menuCueInGame(3);return;}
            editName(name.text+nameScreen_.letter());menuCueInGame(1);
            if(int(story_->scene.nameInput.text.size())>=nameLength)nameScreen_.toDone();
            return;
        }
        switch(nameScreen_.command()){
        case NameCommand::upper:nameScreen_.page=0;menuCueInGame(1);break;
        case NameCommand::lower:nameScreen_.page=1;menuCueInGame(1);break;
        case NameCommand::symbols:nameScreen_.page=2;menuCueInGame(1);break;
        case NameCommand::erase:nameErase();break;
        case NameCommand::restore:{StoryInput restore;restore.kind=StoryInput::Kind::restore;recordInput(restore);break;}
        case NameCommand::done:pending_.insert(Action::confirm);break; // the original's accept, with its own sounds
        case NameCommand::keyboard:
            // The system keyboard returns a whole name, so it starts empty.
            editName("");SDL_StopTextInput();SDL_StartTextInput();break;
        }
    }
    void nameErase(){
        const auto& text=story_->scene.nameInput.text;
        if(text.empty()){menuCueInGame(3);return;}
        editName(text.substr(0,text.size()-1));menuCueInGame(1);
    }
    void nameAction(Action action){
        if(story_->scene.nameInput.stage!=1)return;
        const int before=nameScreen_.cursor,page=nameScreen_.page;
        switch(action){
        case Action::up:nameScreen_.move(0,-1);break;
        case Action::down:nameScreen_.move(0,1);break;
        case Action::left:nameScreen_.move(-1,0);break;
        case Action::right:nameScreen_.move(1,0);break;
        case Action::previous:nameScreen_.turnPage(-1);break;
        case Action::next:nameScreen_.turnPage(1);break;
        case Action::confirm:nameChoose();return;
        case Action::cancel:case Action::menu:nameErase();return;
        case Action::pause:case Action::minimap:nameScreen_.toDone();break; // Start, or Tab on a keyboard
        default:return;
        }
        if(before!=nameScreen_.cursor||page!=nameScreen_.page)menuCueInGame(1);
    }
    // A menu sound while the game runs: through the game's own reservation.
    void menuCueInGame(int id){
        if(story_)story_->scene.soundEffectReservation=FieldSoundEffectReservation{id,2,true,false};
    }
    // --- The game's own screens in the menu look (scene_pages.h) -----------
    FieldMenuPresentation nameView(){
        const auto& name=story_->scene.nameInput;const auto frame=pageFrame();
        canvas_.ui(frame.space,UiAnchor::topLeft);
        NamePage page;page.caption=name.caption;page.name=name.text;page.length=nameLength;page.columns=nameGridColumns;
        for(const char* c=namePages[std::size_t(nameScreen_.page)];*c;++c)page.letters.push_back(*c==' '?"SP":std::string(1,*c));
        for(int i=0;i<nameScreen_.commands();++i)page.commands.push_back(NameScreen::commandLabel(NameCommand(i)));
        page.cursor=nameScreen_.cursor;page.current=nameScreen_.page;
        if(story_->battlePersistent.members.count(name.member))page.member=name.member;
        page.hint=padPrompt_||consolePlatform()!=ConsolePlatform::none?prompts("{cancel} Erase  {members} Page  {pause} Done"):
            touchPad_?std::string():"Type or pick letters  "+buttons::key(desktop::keyTab)+" Done";
        auto view=namePage(page,pageStyle(frame.space));
        nameScreen_.commandRows=view.pageRows;
        return view;
    }
    // Retail places on the World Map name no message; an entrance is called
    // by the map it leads to.
    std::string worldPlaceName(const FieldWorldMapPlace& place){
        auto text=story_->worldMapText(place.message);
        if(!text.empty())return text;
        const std::string nowhere="Unknown location";
        if(!saveLocations_)saveLocations_.emplace(settings_.root);
        if(place.event>=0&&std::size_t(place.event)<story_->local.size())
            for(const int map:fieldEventDestinations(story_->local[std::size_t(place.event)]))
                if(text=saveLocations_->name(map,{},*story_->banks.story);text!=nowhere)return text;
        return nowhere;
    }
    FieldMenuPresentation mapView(const FieldWorldMap& map){
        const auto frame=pageFrame();
        canvas_.ui(frame.space,UiAnchor::topLeft);
        MapPage page;page.tab=map.tab;page.cursor=map.highlighted()>=0?map.selection:-1;
        for(const int place:map.list)page.places.push_back(worldPlaceName(map.places.at(std::size_t(place))));
        page.hint=prompts("{horizontal} List  {members} Zoom");
        auto style=pageStyle(frame.space);style.scroll=&settingsScroll_;
        return mapPage(page,style);
    }
    void world(const FieldWorldMap& map){
        const auto menu=mapView(map);const auto frame=pageFrame();
        drawPage(menu,frame);
        // The map itself, in its square: the original's 384x384 view.
        const auto& v=menu.view;const double k=v[2]/384.0;
        const auto at=[&](std::array<float,2> p){return std::array<int,2>{v[0]+int(std::lround(p[0]*k)),v[1]+int(std::lround(p[1]*k))};};
        const auto corner=at(map.point(0,0));const auto scale=map.scale();
        canvas_.clip(v);
        canvas_.image(map.image,{corner[0],corner[1],std::max(1,int(map.image.width*scale[0]*k)),std::max(1,int(map.image.height*scale[1]*k))});
        const auto player=at(map.point(map.player[0],map.player[1]));
        icon(0xa5,player[0],player[1]);
        for(const auto& marker:map.vehicles){const auto p=at(map.point(marker.x,marker.y));icon(marker.icon,p[0],p[1]);}
        if(map.highlighted()>=0){
            // The chosen place, framed; the frame blinks as a waiting hand does.
            const auto& place=map.places.at(std::size_t(map.highlighted()));
            const auto a=at(map.point(place.x,place.y)),b=at(map.point(place.x+place.width,place.y+place.height));
            const Rect r{a[0]-3,a[1]-3,std::max(6,b[0]-a[0]+6),std::max(6,b[1]-a[1]+6)};
            if(!motionOn()||std::fmod(motionNow_,handBlink*2)<handShown*2)for(int ring=0;ring<2;++ring){
                const Rect o{r[0]-ring,r[1]-ring,r[2]+2*ring,r[3]+2*ring};const auto tone=ring?0x3a1c08ffU:0xff4a30ffU;
                canvas_.fill({o[0],o[1],o[2],1},tone);canvas_.fill({o[0],o[1]+o[3]-1,o[2],1},tone);
                canvas_.fill({o[0],o[1],1,o[3]},tone);canvas_.fill({o[0]+o[2]-1,o[1],1,o[3]},tone);
            }
        }
        canvas_.restoreClip();
    }
    // Help reads line by line here: the text is wrapped for the screen, so
    // the original's pages of 17 lines are only where a topic opens.
    int helpTop_=0,helpKey_=-1,helpHeld_=0;
    bool helpReading()const{return story_&&page_==FrontPage::game&&story_->scene.helpInput.active&&story_->scene.helpInput.current==2;}
    FieldMenuPresentation helpView(){
        const auto& help=story_->scene.helpInput;const auto& catalog=story_->scene.helpCatalog;
        const auto frame=pageFrame();
        canvas_.ui(frame.space,UiAnchor::topLeft);
        HelpPage page;page.reading=help.current==2;page.cursor=help.column;
        for(const auto& column:catalog.columns)page.topics.push_back(column.title);
        if(page.reading){
            const auto& topic=catalog.columns.at(std::size_t(help.column));
            page.title=topic.title;page.lines=topic.lines;page.hint=prompts("{vertical} Read  {cancel} Back");
        }
        auto style=pageStyle(frame.space);style.scroll=&settingsScroll_;
        const int key=page.reading?help.column*64+help.page:-1;
        if(key!=helpKey_){
            helpKey_=key;helpTop_=0;helpHeld_=0;
            if(key>=0&&help.page>0){
                const auto view=helpPage(page,style).listViews.at(0);
                helpTop_=view.rows*help.page*17/std::max(1,int(page.lines.size()));
            }
        }
        page.top=helpTop_;
        auto view=helpPage(page,style);
        if(page.reading)helpTop_=view.listViews.at(0).cursor;
        return view;
    }
    // The last topic is the privacy policy, a link the game cannot open.
    void helpTopics(StoryInput& input){
        const auto& help=story_->scene.helpInput;
        if(!input.confirm||help.current!=1||help.column!=14)return;
        input.confirm=false;input.keys&=~actionMask(Action::confirm);
        menuCue(4);notice_="The privacy policy is a web page and cannot be shown here.";
    }
    // Buttons while a topic is open: up and down by a line, left, right and
    // Confirm by a page; Confirm at the end goes back, as Cancel does.
    template<class Pressed> void readHelp(StoryInput& input,const Pressed& pressed){
        const auto view=helpView();const auto& lines=view.listViews.at(0);
        const int last=std::max(0,lines.rows-lines.visible),before=helpTop_,page=std::max(1,lines.visible-1);
        int step=0;
        for(const auto& [action,by]:std::array<std::pair<Action,int>,4>{{{Action::up,-1},{Action::down,1},{Action::left,-page},{Action::right,page}}})if(pressed(action))step=by;
        helpHeld_=step?helpHeld_+1:0;
        if(step&&(helpHeld_==1||(helpHeld_>10&&helpHeld_%2==0)))helpTop_=std::clamp(helpTop_+step,0,last);
        input.keys&=~0xf0000U;
        if(input.confirm){
            input.confirm=false;input.keys&=~actionMask(Action::confirm);
            if(helpTop_<last)helpTop_=std::min(last,helpTop_+page);else input.keys|=actionMask(Action::cancel);
        }
        if(helpTop_!=before&&(helpHeld_<=1||helpHeld_%6==0))menuCue(1);
    }
    void editName(const std::string& value){
        StoryInput input;input.kind=StoryInput::Kind::name;input.text=value;recordInput(input);
    }
    void recordInput(const StoryInput& input){
        if(capture_&&!story_->debugProfile)capture_->attempting(input);
        const auto dispatch=applyStoryInput(*story_,input);
        if(dispatch.service){
            const auto& service=*dispatch.service;
            throw Unsupported("Pending field service "+std::to_string(service.opcode)+" at event "+
                std::to_string(service.location.event)+" block "+std::to_string(service.location.block)+
                " offset "+std::to_string(service.location.sourceOffset));
        }
        if(recording_){
            const bool expire=recording_->actions==StorySuspend::maxInputs;
            recording_->append(input);
            if(expire&&capture_)capture_->startNativeSession();
        }
        if(capture_&&!story_->debugProfile){
            if(recording_&&recording_->actions<=StorySuspend::maxInputs)capture_->succeeded(*story_,recording_->save.journal);
            else capture_->succeeded(*story_,{});
        }
    }
    // Gameplay assists reach the game only as a recorded input (exact replays).
    void syncAssists(){
        if(!story_||stopped_||story_->retainedBoundary)return;
        try{
            if(story_->assists.encounters!=gameplay_.encounters||story_->assists.text!=0){
                StoryInput a;a.kind=StoryInput::Kind::assists;a.amount=gameplayAssistAmount(gameplay_);recordInput(a);
            }
            for(int id=0;id<StoryBoosts::settingCount;++id){
                const int value=gameplay_.boosts.values[std::size_t(id)];
                if(story_->battlePersistent.boosts.values[std::size_t(id)]==value)continue;
                StoryInput a;a.kind=StoryInput::Kind::boost;a.amount=StoryBoosts::input(id,value);recordInput(a);
            }
        }catch(const std::exception& e){if(!settings_.smoke.empty())throw;stop(e);}
    }
    void step(const StoryInput& input){
        recordInput(input);
        if(story_->battleGame.current==1){
            story_.reset();audio_.reset();open(FrontPage::title);return;
        }
        if(audio_){
            const auto& config=story_->battlePersistent;
            audio_->setCategoryVolumes(config.configBgmVolume,config.configSeVolume);
            audio_->setSoundtrack(config.configSoundtrack>=0?Soundtrack(config.configSoundtrack):soundtrack_);
            audio_->synchronize(story_->scene);
        }
        hostRequest();
    }
    void stop(const std::exception& error,StoryStopKind kind=StoryStopKind::host){
        stopped_=true;notice_=error.what();
        stopRecovery_=latestNativeRecovery(reports(),identity()).has_value();
        std::ostringstream diagnostic;
        diagnostic<<"FFSeraph "<<checkpointRuntime<<" frame="<<story_->frame<<" map="<<story_->mapId
            <<" generation="<<story_->mapGeneration<<" "<<notice_<<'\n';
        std::cerr<<diagnostic.str();
        if(capture_&&!story_->debugProfile){
            if(story_->pendingService)kind=StoryStopKind::pendingService;
            else if(story_->retainedBoundary&&*story_->retainedBoundary==notice_)kind=StoryStopKind::runtime;
            if(recording_&&recording_->actions<=StorySuspend::maxInputs)
                capture_->stopped(*story_,recording_->save.journal,notice_,kind,diagnostic.str());
            else capture_->stopped(*story_,{},notice_,kind,diagnostic.str());
        }else if(!capture_){
            std::error_code ec;fs::create_directories(reports(),ec);
            if(!ec)std::ofstream(reports()/"stop-history.log",std::ios::app)<<diagnostic.str();
        }
        open(FrontPage::title);
    }
    // On FFSeraph's own pages a held direction moves again after 350 ms,
    // then every 90 ms, for keys, pads and touch buttons alike.
    std::optional<Action> frontHeld_;
    std::chrono::steady_clock::time_point frontHeldNext_{};
    // `test` (the self-test): one call notes the held direction, the next
    // repeats it at once. The self-test otherwise runs without the clock.
    void repeatFrontDirection(bool test=false){
        if(!settings_.smoke.empty()&&!test)return;
        std::optional<Action> held;int count=0;
        if(page_!=FrontPage::game&&!capturingBinding_)for(auto a:{Action::up,Action::down,Action::left,Action::right}){
            const auto match=[&](const auto& key){return key.second==a;};
            if(std::any_of(keys_.begin(),keys_.end(),match)||padHeld(bindingFor(a))||touchHeld_.count(a)!=0){held=a;++count;}
        }
        if(count!=1)held.reset();
        const auto now=std::chrono::steady_clock::now();
        if(held!=frontHeld_){frontHeld_=held;frontHeldNext_=test?now:now+std::chrono::milliseconds(350);return;}
        if(!held||now<frontHeldNext_)return;
        frontHeldNext_=now+std::chrono::milliseconds(90);
        input(*held);
    }
    void tick(){
        for(auto& [id,state]:pad_)samplePad(id,state);
        repeatFrontDirection();
        rollStep();
#ifdef SERAPH_LAN_SAVE_TRANSFER
        if(page_==FrontPage::saveTransfer)lanPoll();
#endif
        if(page_==FrontPage::title&&intro_)intro_->advance();
        if(!story_||page_!=FrontPage::game||paused_||map_||vehicleRow_>=0)return;
        if(quick_>=0&&!quickAvailable())quick_=-1;
        syncAssists();
        StoryInput input;
        const auto pressed=[&](Action a){
            if(pending_.count(a))return true;
            const auto match=[&](const auto& key){return key.second==a;};
            return std::any_of(keys_.begin(),keys_.end(),match)||padHeld(bindingFor(a))||touchHeld_.count(a)!=0;
        };
        if(quick_<0){
            // The original accepted a name on any key (its only key was OK).
            // The name screen keeps the directions for its grid; Done alone
            // sends the confirm that accepts.
            if(!story_->scene.nameInput.active)for(auto a:{Action::up,Action::down,Action::left,Action::right})
                if(pressed(a))input.keys|=actionMask(a);
            input.confirm=pending_.count(Action::confirm)!=0;
            if(input.confirm)input.keys|=actionMask(Action::confirm);
            const auto menu=story_->fieldMenu.state.view();
            const int screen=menu.i32(0x10),phase=menu.i32(0x40);
            if(story_->fieldMenu.active()){
                // Sort, Optimize and Remove all are entries on the pages themselves.
                const bool equip=screen==5&&(phase==1||phase==10),ability=screen==2&&(phase==0||phase==0x14);
                if(screen==0&&phase==1){
                    if(pressed(Action::previous))input.keys|=actionMask(Action::up);
                    if(pressed(Action::next))input.keys|=actionMask(Action::down);
                }else if(screen==6||equip||ability||((screen==1||screen==4)&&phase<=1)){
                    if(pressed(Action::previous))input.keys|=actionMask(Action::previous);
                    if(pressed(Action::next))input.keys|=actionMask(Action::next);
                }
            }else if(story_->worldMap){
                if(pressed(Action::previous))input.keys|=actionMask(Action::previous);
                if(pressed(Action::next))input.keys|=actionMask(Action::next);
            }
            if(dashAvailable()){
                input.keys|=fieldSafeDashMotorInput;
                if((input.keys&0xf0000U)&&pressed(Action::dash))input.keys|=fieldDashInput;
            }else if(pending_.count(Action::cancel)||pending_.count(Action::menu)){
                if(!battle()&&(story_->scene.message.active()||story_->scene.sentences.awaitingInput())&&
                    !story_->scene.yesNo.active&&!story_->fieldMenu.active())input.confirm=true;
                else input.keys|=actionMask(Action::cancel);
            }
            if(story_->battleGame.current==3)input.keys|=fieldSafeDashMotorInput;
            if(helpReading()&&story_->scene.helpInput.stage==1)readHelp(input,pressed);
            else if(story_->scene.helpInput.active)helpTopics(input);
            if(story_->fieldShopOpen())shopCommands(input,pressed);
            else{shopCommand_=-1;shopHeld_.clear();}
            if(story_->fieldMenu.active())input.keys|=partyMenuInput();
            if(run_&&quickAvailable())input.keys|=battleRunHeldInput;else run_=false;
            if(battleBack_){
                const auto menu=story_->battle.view();
                if(!story_->battleMenuPointable()||menu.u64(0x6e20)!=battleBack_->actor||
                    menu.i32(0x6e18)!=battleBack_->mode||bool(menu.u8(0x7c4c))!=battleBack_->targeting)battleBack_.reset();
                else if(menu.i32(0x6e30)<=1){
                    input.keys=actionMask(Action::cancel);input.confirm=false;battleBack_.reset();
                }
            }
        }
        {
            // Fast-forward replaces player input with auto-advance (recorded as usual).
            const auto skip=fastForward_.advance(*story_);
            if(fastForward_.active()){
                input=StoryInput{};
                if(skip.confirm){input.confirm=true;input.keys|=actionMask(Action::confirm);}
                if(story_->battleGame.current==3)input.keys|=fieldSafeDashMotorInput;
            }
        }
        // A page still being typed takes the first press for itself.
        if(fastForward_.active())typed_.finish();
        else if(typed_.typing()&&(input.confirm||(input.keys&(actionMask(Action::confirm)|actionMask(Action::cancel))))){
            typed_.finish();input.confirm=false;input.keys=0;
        }else if(typed_.typing()&&story_->scene.yesNo.active)input.keys=0;
        pending_.clear();
        try{step(input);}
        catch(const std::exception& e){if(!settings_.smoke.empty())throw;stop(e);}
        typeText();
        if(story_&&fastForward_.dirty()&&!SceneFastForward::sceneRunning(*story_))flushSeen();
    }
    // The dialogue page on screen: its lines, and whether the player ends it.
    struct TextPage {std::vector<std::string> lines;std::uint64_t id=0;bool waits=false;};
    TextPage textPage()const{
        TextPage page;
        if(!story_)return page;
        const auto& s=*story_;const auto& scene=s.scene;const auto& message=scene.message;
        std::uint64_t place=0;
        if(battle()){
            const auto v=s.battle.view();
            if(!v.u8(0x7d78))return page;
            const auto first=v.u32(0x7d8c);const auto& lines=s.battleScene.bottomMessageLines;
            for(unsigned i=0;i<4&&std::size_t(first)+i<lines.size();++i)page.lines.push_back(lines[first+i]);
            place=2+std::uint64_t(first)*4;page.waits=true;
        }else if(message.active()&&scene.messageConstants){
            const int size=scene.messageConstants->u8(0x70),first=message.words[FieldMessage::page]*size;
            for(int i=0;i<std::min<int>(size,message.words[FieldMessage::shown]);++i)
                if(first+i>=0&&std::size_t(first+i)<message.lines.size())page.lines.push_back(message.lines[first+i]);
            place=1+std::uint64_t(first)*4;
            // Pages that close or turn by themselves, or stay while the scene
            // goes on, are shown whole.
            const int flags=message.words[FieldMessage::flags];
            page.waits=scene.yesNo.active||(message.words[FieldMessage::mode]==3&&(flags&4)&&!(flags&9)&&!message.words[FieldMessage::automatic]);
        }else return page;
        std::uint64_t hash=1469598103934665603ULL^place;
        for(const auto& line:page.lines)for(unsigned char c:line+'\n')hash=(hash^c)*1099511628211ULL;
        page.id=hash|1;
        return page;
    }
    void typeText(){
        if(!story_){typed_.step(0,0,0,false);return;}
        const auto page=textPage();
        int letters=0;for(const auto& line:page.lines)letters+=TypedText::letters(line);
        typed_.step(page.id,letters,story_->battlePersistent.configMessageSpeed,settings_.matrix.empty()&&settings_.shots.empty()&&page.waits&&!fastForward_.active());
    }
    std::set<fs::path> excludedArtworkSet()const{
        return settings_.artworkOptions.empty()?std::set<fs::path>{}:excludedArtwork(settings_.artworkOptions);
    }
    void artworkNotice(std::string text){
        artworkNotice_=std::move(text);artworkNoticeUntil_=std::chrono::steady_clock::now()+std::chrono::seconds(3);
    }
    bool mobileAvailable()const{return overlay_&&!overlay_->empty();}
    fs::path graphicsFile()const{
        return settings_.smoke.empty()?settingsHome()/"graphics-options.txt":settings_.smoke/"graphics-options.txt";
    }
    // The menu look and font from Options, Graphics.
    void applyLook(){
        uiLook=UiLook(std::clamp(graphics_.look,0,int(uiLookKeys.size())-1));
        canvas_.useFace(graphics_.font);
        if(second_)second_->canvas.useFace(graphics_.font);
    }
    // The fonts beside PixelMplus12: Press Start 2P and Fusion Pixel 12 (which
    // has Greek and Cyrillic) from the package, and a player's own font.ttf (or font-<pixels>.ttf, such as font-8.ttf for an
    // 8 px design) in the folder that holds the saves folder.
    void findFonts(){findFonts(canvas_);}
    void findFonts(Canvas& canvas){
        const auto package=canvas.fontFile().parent_path();
        canvas.addFace(package/"PressStart2P-Regular.ttf",8,"Press Start 2P");
        canvas.addFace(package/"FusionPixel12-Subset.ttf",12,"Fusion Pixel 12");
        std::error_code error;
        for(fs::directory_iterator at(settingsHome(),error),end;!error&&at!=end;at.increment(error)){
            const auto name=at->path().filename().u8string();
            const auto extension=at->path().extension().u8string();
            if(name.rfind("font",0)!=0||(extension!=".ttf"&&extension!=".otf"))continue;
            int pixels=12;
            if(name.size()>5&&name[4]=='-')pixels=std::clamp(std::atoi(name.c_str()+5),6,32);
            if(canvas.addFace(at->path(),pixels,"Your font"))break;
        }
    }
    void saveGraphics(){
        if(!settings_.shots.empty()||!settings_.matrix.empty())return;
        try{saveGraphicsPreferences(graphicsFile(),graphics_);}
        catch(const std::exception&){notice_="Graphics options could not be saved.";}
    }
    // Lists the Mobile textures; each is decoded the first time it is drawn.
    void openMobileAssets(const fs::path& folder){
        try{
            auto excluded=excludedArtworkSet();
            if(settings_.card)excluded.insert(settings_.card->ownPictures.begin(),settings_.card->ownPictures.end());
            ArtworkOverlay overlay(folder,excluded);
            if(overlay.empty())throw std::runtime_error("no Mobile textures in "+folder.filename().string());
            overlay_=std::move(overlay);overlayFolder_=folder;
            std::cerr<<"Mobile assets: "<<overlay_->size()<<" textures\n";
        }catch(const std::exception& e){
            artworkError_=std::string("Mobile assets unavailable: ")+e.what();overlay_.reset();
            std::cerr<<artworkError_<<'\n';
        }
    }
    MobileCategoryMask activeArtwork()const{return overlay_?graphics_.active():0;}
    void toggleArtwork(){
        if(!mobileAvailable()){
            artworkNotice(artworkError_.empty()?"No Mobile assets found. Export them with the launcher.":artworkError_);
            return;
        }
        toggleMobileAssets(graphics_);saveGraphics();
        artworkNotice(graphics_.mobile?"Mobile assets":"Android assets");
    }
    void flushSeen(){
        try{fastForward_.flush();}catch(const std::exception&){notice_="Seen-scene records could not be saved.";}
    }
    void icon(int id,int x,int y){
        if(id<0)return;
        if(!hud_)hud_=prepareBattleHudAssets(settings_.root);
        BattleHudDraw draw;draw.kind=BattleHudKind::icon;draw.value=id;draw.rect={x,y,0,0};
        auto command=battleHudIcon(*hud_,draw);
        if(command.source[2]<=0||command.source[3]<=0)return;
        ImagePixels pixels{command.source[2],command.source[3],std::vector<std::uint8_t>(std::size_t(command.source[2])*command.source[3]*4)};
        const auto position=command.destination;command.destination[0]=command.destination[1]=0;
        drawBattleRectangle(pixels,artworkPixels(hud_->images.at(command.texture)),command);
        canvas_.image(pixels,{int(position[0]),int(position[1]),pixels.width,pixels.height});
    }
    void hud(const std::vector<BattleHudDraw>& draws){
        for(const auto& d:draws){
            const auto& r=d.rect;
            switch(d.kind){
            case BattleHudKind::window:canvas_.panel(r);break;
            case BattleHudKind::border:
                if(d.value==2)canvas_.panel(r,true);
                if(d.value==3){ // The chosen target's row: a frame.
                    constexpr std::uint32_t gold=0xffd040ffU,wash=0xffd04030U;
                    canvas_.fill(r,wash);
                    canvas_.fill({r[0],r[1],r[2],1},gold);canvas_.fill({r[0],r[1]+r[3]-1,r[2],1},gold);
                    canvas_.fill({r[0],r[1],1,r[3]},gold);canvas_.fill({r[0]+r[2]-1,r[1],1,r[3]},gold);
                }
                break;
            case BattleHudKind::icon:icon(d.value,r[0],r[1]);break;
            case BattleHudKind::fill:canvas_.fill(r,d.color);break;
            case BattleHudKind::text:{
                // A draw with a width (the looks' measured columns) keeps to it.
                const bool right=(d.flags&7)==4;
                const int w=r[2]>0?r[2]:right?52:130;
                canvas_.text(d.text,{r[0]-(right?w:0),r[1],w,std::max(20,canvas_.lineHeight(12))},12,d.color,d.flags);
                break;
            }
            }
        }
    }
    // Portrait: draws a battle HUD group with its windows' top-left at band
    // (x, y), windows on its right edge stretched to `width`. Returns the
    // group's bottom in band pixels.
    int placeHud(std::vector<BattleHudDraw> draws,int x,int y,int width){
        int left=1<<20,top=1<<20,right=-(1<<20),bottom=-(1<<20);
        for(const auto& d:draws)if(d.kind==BattleHudKind::window){
            left=std::min(left,d.rect[0]);top=std::min(top,d.rect[1]);
            right=std::max(right,d.rect[0]+d.rect[2]);bottom=std::max(bottom,d.rect[1]+d.rect[3]);
        }
        if(left>right)return y;
        // Re-flow by hand: windows widen to `width`; every other part moves
        // right in proportion to where it sat, keeping its size. A gauge's
        // fill moves with its frame so the two never part.
        const double k=right>left?double(width)/(right-left):1.0;
        const auto shift=[&](int at){return int(std::lround((at-left)*(k-1)));};
        std::vector<int> moved(draws.size(),0);
        for(std::size_t i=0;i<draws.size();++i)moved[i]=shift(draws[i].rect[0]);
        for(std::size_t i=0;i<draws.size();++i){
            if(draws[i].kind!=BattleHudKind::fill)continue;
            for(std::size_t j=0;j<draws.size();++j){
                const auto& g=draws[j].rect;const auto& f=draws[i].rect;
                if(draws[j].kind==BattleHudKind::icon&&std::abs(g[1]-f[1])<12&&f[0]>=g[0]-4&&f[0]<=g[0]+std::max(g[2],64)){moved[i]=moved[j];break;}
            }
        }
        for(std::size_t i=0;i<draws.size();++i){
            auto& r=draws[i].rect;
            if(draws[i].kind==BattleHudKind::window||draws[i].kind==BattleHudKind::border){
                const int x0=r[0]+shift(r[0]),x1=r[0]+r[2]+shift(r[0]+r[2]);
                r[0]=x0;r[2]=x1-x0;
            }else r[0]+=moved[i];
        }
        place_=bandPlace({left,top,right-left,bottom-top},x,y);
        ui();hud(draws);place_.reset();
        return y+bottom-top;
    }
    // The room above the battle windows in whole UI pixels, for what the battle
    // brought. On a portrait phone that is the whole picture.
    MenuFrame resultFrame(bool caption){
        PixelRect area=portrait_?layout_.viewport:layout_.overlay.clip;
        if(!portrait_){
            const int full=area.bottom();
            if(strip_&&!secondScreenUi()){
                ui(UiFamily::overlay,UiAnchor::bottomRight);
                const auto box=canvas_.screenRect(strip_->party);
                area.height=std::max(1,std::min(area.bottom(),int(box.y))-area.y);
            }
            // Messages about what was learned stand at the top.
            if(caption){const int bar=std::min(area.height/3,(full-area.y)/11);area.y+=bar;area.height-=bar;}
        }
        MenuFrame f{layout_.panel,{}};
        f.space=fixedUiSpace(area,partyPageScale(region_.width,region_.height,display_.presentation.uiScalePercent));
        f.bounds={0,0,f.space.width,f.space.height};f.page=true;
        return f;
    }
    void victory(const BattleVictoryResult& result){
        const auto frame=resultFrame(true);
        canvas_.ui(frame.space,UiAnchor::topLeft);
        VictoryPage page;page.totals=result.totals;page.titles=result.titles;page.right=result.right;
        for(const auto& r:result.rows){
            constexpr std::uint32_t up=0xffff00ffU,white=0xffffffffU;
            page.rows.push_back({r.name,r.exp,r.ap,r.expUp||r.apUp?up:white,r.expUp?up:white,r.apUp?up:white});
        }
        drawPage(victoryPage(page,pageStyle(frame.space)),frame,PageGround::none);
    }
    std::optional<unsigned> battleList()const{
        if(!story_->battleMenuPointable()||story_->battle.view().u8(0x7d78))return {};
        const auto v=story_->battle.view();
        const auto actor=battleActorSlot(v.u64(0x6e20));
        if(!actor)return {};
        const int depth=story_->battle.actor(unsigned(*actor)).i32(0x478),mode=v.i32(0x6e18);
        const unsigned index=v.u8(0x7c4c)?depth+3:mode==2||mode==3?depth+1:mode==4||mode==5?5:0;
        const auto& list=story_->battleScene.subLists.at(index);
        return list&&!list->buttons.empty()?std::optional<unsigned>(index):std::nullopt;
    }
    static UiAnchor corner(Rect r){
        const bool right=r[0]+r[2]/2>=width/2,bottom=r[1]+r[3]/2>=height/2;
        return bottom?(right?UiAnchor::bottomRight:UiAnchor::bottomLeft):(right?UiAnchor::topRight:UiAnchor::topLeft);
    }
    bool inventoryPage()const{
        const auto v=story_->battle.view();
        return !v.u8(0x7c4c)&&v.i32(0x6e18)>=2&&v.i32(0x6e18)<=5;
    }
    UiAnchor battleListAnchor(unsigned index)const{
        if(!index&&strip_)return strip_->commandAnchor==BattleStrip::Anchor::left?UiAnchor::bottomLeft:
            strip_->commandAnchor==BattleStrip::Anchor::right?UiAnchor::bottomRight:UiAnchor::bottom;
        return inventoryPage()?UiAnchor::top:corner(story_->battleScene.subLists[index]->rect);
    }
    // The look's list page as last drawn (battle_page.h), and its first row.
    std::optional<BattlePage> battlePage_;
    int battlePageFirst_=0;
    int commandRowsShown()const{return strip_?strip_->commandRows:classicCommandRows;}
    bool battlePageHeader(unsigned index,int row)const{
        const auto& values=story_->battleControls.rows[index].values;
        return row==0&&!values.empty()&&values[0]==-2&&inventoryPage();
    }
    bool battlePageShows(unsigned index,int row)const{
        const auto& page=*battlePage_;
        const auto& values=story_->battleControls.rows[index].values;
        if(inventoryPage()&&row>0&&row<page.columns&&values[0]==-2)return false; // under the header entry
        return page.down||(page.rowOf(row)>=battlePageFirst_&&page.rowOf(row)<battlePageFirst_+page.visible);
    }
    Rect battleListBox(unsigned index)const{
        if(index&&battlePage_)return battlePage_->list;
        if(!index&&strip_)return strip_->command;
        return story_->battleScene.subLists[index]->rect;
    }
    Rect battleRow(unsigned index,int row)const{
        const auto& list=*story_->battleScene.subLists[index];
        if(index&&battlePage_){
            auto cell=battlePage_->cell(row,battlePageFirst_);
            // The Equipment entry heads the item list across its columns.
            if(battlePageHeader(index,row))cell[2]+=(battlePage_->columns-1)*battlePage_->columnWidth;
            return cell;
        }
        if(!index&&strip_){
            return {strip_->commandRowX,strip_->commandTop+(row-firstClassicCommand(story_->battleControls.rows[0],strip_->commandRows))*strip_->commandRow,
                strip_->commandRowWidth,strip_->commandRow};
        }
        auto r=list.buttons.at(row)->rect;r[1]+=int(list.scroll[1]);return r;
    }
    // What the list page needs to know about its rows, measured once per
    // list: a bag holds up to 640 items.
    struct BattlePageMeasure {
        unsigned index=0;int mode=0,font=0;double scale=0;std::vector<int> values;
        int name=0,count=0,help=0;
        bool operator==(const BattlePageMeasure& o)const{
            return index==o.index&&mode==o.mode&&font==o.font&&scale==o.scale&&values==o.values;
        }
    } battlePageMeasure_;
    // Lays out the look's list page for the shown list; false for a target
    // list in landscape, whose place is the battlefield.
    bool layoutBattlePage(unsigned index){
        battlePage_.reset();
        if(!strip_)return false;
        const bool inventory=inventoryPage();
        if(!inventory&&!portrait_)return false;
        const auto& s=*story_;
        const auto v=s.battle.view();const int mode=v.i32(0x6e18);
        const auto& rows=s.battleControls.rows.at(index);const auto& list=*s.battleScene.subLists.at(index);
        ui(UiFamily::overlay,UiAnchor::top);
        BattlePageMeasure m{index,mode,graphics_.font,canvas_.unit(),rows.values};
        if(!(m==battlePageMeasure_)){
            m.count=0;
            for(const auto& button:list.buttons)if(button&&button->id>=0){
                m.name=std::max(m.name,canvas_.measure(button->text,12));
                if(button->count>=0)m.count=canvas_.measure("99",12);
                if(!inventory||button->id<=0)continue;
                const auto& names=mode==2?s.battleControls.spells:s.battleControls.items;
                m.help=std::max(m.help,canvas_.measure(oneLine(names.at(std::size_t(button->id))[1]),12));
            }
            battlePageMeasure_=std::move(m);battlePageFirst_=0;
        }
        BattlePageText t;
        t.line=canvas_.lineHeight(12);t.step=canvas_.linePitch(12);
        const auto hand=canvas_.handRoom();t.handTip=hand[0];t.handBody=hand[1];
        t.columns=rows.columns;t.entries=int(rows.values.size());t.name=std::max(battlePageMeasure_.name,canvas_.measure("AAAAAA",12));t.count=battlePageMeasure_.count;
        t.hands=mode==4||mode==5;t.pointer=pointerEnabled_;
        t.back=canvas_.measure(rows.heading+(pointerEnabled_?"":"  "+picturePrompt(cancelControl)),12);
        // One line measured end to end, with a tenth more for the breaks.
        t.helpLines=[&](int width){return width>0?(battlePageMeasure_.help*11/10+width-1)/width:1;};
        if(mode==2)t.cost=canvas_.measure("MP 999 / 999",12);
        if(inventory){
            if(portrait_)battlePage_=battleBandPage(int(uiLook),t,band_.width,band_.height);
            else{
                const auto& space=layout_.overlay;
                const int tall=height+space.offset(UiAnchor::bottom)[1]-space.offset(UiAnchor::top)[1];
                battlePage_=battlePage(int(uiLook),t,width,tall,strip_->party[0]);
            }
        }else{
            std::vector<int> labels{canvas_.measure(rows.heading,12)};
            for(const auto& button:s.battleControls.targetButtons[index])if(button)labels.push_back(canvas_.measure(targetButtonLabel(index,*button),12));
            if(drawingSecond_)battlePage_=battleTargetPage(t,strip_->enemy,int(rows.values.size()),labels);
            else{
                // The battlefield is the target list; the buttons go under
                // the windows, for fingers.
                battlePage_.emplace();
                if(!pointerEnabled_)labels.clear();
                int x=4;
                const int y=std::max(strip_->party[1]+strip_->party[3],strip_->enemy[1]+strip_->enemy[3])+4;
                for(const int w:labels){battlePage_->buttons.push_back({x,y,w+24,36});x+=w+28;}
            }
        }
        battlePageFirst_=battlePage_->scroll(battlePageFirst_,rows.cursor,int(rows.values.size()));
        return true;
    }
    static std::string oneLine(std::string text){
        for(auto& c:text)if(c=='\n'||c=='\r')c=' ';
        return text;
    }
    std::string targetButtonLabel(unsigned index,const BattleMenuButton& button)const{
        const auto& rows=story_->battleControls.rows.at(index);
        const bool all=rows.cursor>=0&&rows.cursor<int(rows.values.size())&&rows.values[std::size_t(rows.cursor)]<0;
        return button.image==0xa1?(all?"One":"All"):(button.id==-5||button.id==-4?"Enemies":"Allies");
    }
    void scrollMark(int x,int y,bool down){
        for(int i=0;i<4;++i)canvas_.fill({x-i,down?y+3-i:y+i,2*i+1,1},accent);
    }
    void drawBattlePage(unsigned index){
        const auto& page=*battlePage_;const auto& s=*story_;
        const auto v=s.battle.view();const int mode=v.i32(0x6e18);
        const auto& rows=s.battleControls.rows.at(index);const auto& list=*s.battleScene.subLists.at(index);
        const bool inventory=inventoryPage();
        const auto actor=s.battle.actor(unsigned(*battleActorSlot(v.u64(0x6e20))));
        const auto shown=[](const Rect& r){return r[2]>0&&r[3]>0;};
        if(page.party){
            ui(UiFamily::overlay,UiAnchor::bottomRight);
            hud(battlePartyHud(s.battle,5,hud_->animation,false,[&](int id){return s.names.members.at(id);},
                [&](int id){return s.battleSystemMessage(id);},s.battleControls.language,*strip_));
        }
        ui(UiFamily::overlay,battlePageAnchor());
        const int selected=rows.cursor>=0&&rows.cursor<int(rows.values.size())?rows.values[std::size_t(rows.cursor)]:
            mode>=4?actor.i32(0x164+4*(mode-4)):-1;
        std::string cost;
        if(inventory&&mode==2&&selected>0)
            cost="MP "+std::to_string(battleMagicCost(s.battlePersistent,actor,s.battlePersistent.magic.at(selected).view()))+" / "+std::to_string(actor.i32(0x38));
        if(shown(page.title)){
            canvas_.panel(page.title);
            const auto text=mode==2?s.battleControls.commands.at(std::size_t(v.i32(0x6e28)))[0]:mode==3?std::string("Items"):s.battleSystemMessage(0x1b);
            canvas_.text(text,{page.title[0]+12,page.title[1],page.title[2]-24,page.title[3]},12,accent,16);
            if(uiLook==UiLook::ffd)canvas_.text(cost,{page.title[0]+12,page.title[1],page.title[2]-24,page.title[3]},12,ink,20);
        }
        if(shown(page.status)){
            canvas_.panel(page.status);
            const auto numbers="HP "+std::to_string(actor.i32(0x30))+"/"+std::to_string(actor.i32(0x2c))+"  MP "+std::to_string(actor.i32(0x38));
            const int wide=canvas_.measure(numbers,12);
            canvas_.text(s.names.members.at(actor.i32(0x10)),{page.status[0]+12,page.status[1],page.status[2]-32-wide,page.status[3]},12,accent,16);
            canvas_.text(numbers,{page.status[0]+page.status[2]-12-wide,page.status[1],wide+2,page.status[3]},12,ink,16);
        }
        if(shown(page.back)){
            canvas_.panel(page.back);
            canvas_.text(rows.heading+(pointerEnabled_?"":"  "+picturePrompt(cancelControl)),page.back,12,accent,18);
        }
        if(inventory&&mode>=4){
            const auto member=s.battlePersistent.members.at(actor.i32(0x10)).view();
            for(int hand=0;hand<2;++hand){
                const auto& r=page.hands[std::size_t(hand)];const int id=actor.i32(0x164+4*hand);
                const auto tone=equipmentPartSelectable(s.battlePersistent,member,hand)?ink:muted;
                canvas_.panel(r);
                const auto label=s.battleSystemMessage(equipmentTakesBothHands(s.battlePersistent,member,hand)?0x49:0x4a+hand);
                const int wide=canvas_.measure(label,12);
                // The hand being changed is lit; the cursor is on it only
                // while it is not in the list.
                canvas_.text(label,{r[0]+page.inset+10,r[1],wide+2,r[3]},12,hand==mode-4?accent:tone==muted?muted:0xa9bcd4ff,16);
                canvas_.text(id>0?s.battleControls.items.at(std::size_t(id))[0]:"Empty",{r[0]+page.inset+20+wide,r[1],r[2]-page.inset-28-wide,r[3]},12,tone,16);
                if(hand==mode-4&&rows.cursor<0)canvas_.select({r[0]+10,r[1]+3,r[2]-14,r[3]-6});
            }
        }
        if(shown(page.help)){
            canvas_.panel(page.help);
            const int side=!cost.empty()&&uiLook!=UiLook::ffd?canvas_.measure("MP 999 / 999",12)+12:0;
            const auto& names=mode==2?s.battleControls.spells:s.battleControls.items;
            const auto text=selected>0?oneLine(names.at(std::size_t(selected))[1]):
                mode==3?std::string(selected==-2?"Change equipment.":"Choose an item."):std::string();
            canvas_.paragraph(text,{page.help[0]+12,page.help[1]+6,page.help[2]-24-side,page.help[3]-6},12);
            if(side)canvas_.text(cost,{page.help[0]+page.help[2]-12-side,page.help[1]+6,side,20},12,accent,12);
        }
        std::size_t slot=0;
        for(const auto& r:page.buttons){
            canvas_.panel(r);
            std::string label=rows.heading;
            if(slot){
                std::size_t at=0;
                for(const auto& button:s.battleControls.targetButtons[index])if(button&&++at==slot)label=targetButtonLabel(index,*button);
            }
            canvas_.text(label,r,12,slot?ink:accent,18);++slot;
        }
        if(!shown(page.list))return;
        canvas_.panel(page.list);
        canvas_.clip({page.list[0]+4,page.list[1]+4,page.list[2]-8,page.list[3]-8});
        for(int i=0;i<int(list.buttons.size())&&i<int(rows.values.size());++i){
            if(!battlePageShows(index,i))continue;
            const auto& button=*list.buttons[std::size_t(i)];
            const auto cell=battleRow(index,i);
            if(rows.cursor==i)canvas_.select(cell);
            int image=-1;
            if(inventory&&page.icon&&button.id>0)image=mode==2?battleSpellListIcon(s.battlePersistent.magic.at(button.id).view().u8(0x10),button.active):
                battleItemListIcon(s.battlePersistent.items.at(button.id).view().u8(0x10),button.active);
            if(image>=0)icon(image,cell[0]+page.inset,cell[1]+(cell[3]-14)/2);
            const int inset=page.inset+(inventory&&button.id>=0?page.icon:0);
            canvas_.text(button.text,{cell[0]+inset,cell[1],cell[2]-inset-(button.count>=0?page.count+6:0),cell[3]},12,button.active?ink:muted,16);
            if(button.count>=0)canvas_.text(std::to_string(button.count),{cell[0]+cell[2]-page.count-3,cell[1],page.count+1,cell[3]},12,button.active?ink:muted,20);
        }
        canvas_.restoreClip();
        if(!page.down){
            const int total=(int(rows.values.size())+page.columns-1)/page.columns,x=page.list[0]+page.list[2]-9;
            if(battlePageFirst_>0)scrollMark(x,page.list[1]+5,false);
            if(battlePageFirst_+page.visible<total)scrollMark(x,page.list[1]+page.list[3]-9,true);
        }
    }
    void battleMenu(){
        const auto drawn=battleList();
        if(!drawn)return;
        const auto index=*drawn;
        const auto v=story_->battle.view();
        const auto& list=story_->battleScene.subLists.at(index);
        const auto& rows=story_->battleControls.rows.at(index);
        if(!strip_)return;
        const bool compact=!index; // the command window; else a target list in landscape
        if(index&&layoutBattlePage(index)){drawBattlePage(index);return;}
        const auto box=battleListBox(index);
        const bool hidden=targetListHidden();
        if(!compact&&!(hidden&&!pointerEnabled_)){
            // With touch or a mouse the heading stays, as the way back.
            const auto& heading=story_->battleControls.headings.at(index);
            const Rect r=heading?heading->rect:Rect{500,8,136,40};
            ui(UiFamily::overlay,UiAnchor::topRight);
            canvas_.panel(r);
            canvas_.text(rows.heading+(heading&&heading->id==2?"   "+picturePrompt(cancelControl):""),{r[0]+10,r[1],r[2]-20,r[3]},12,accent,16);
        }
        ui(UiFamily::overlay,battleListAnchor(index));
        if(!hidden)canvas_.panel(box);
        if(compact){
            const int hint=strip_->commandHint;
            canvas_.text(rows.heading,{box[0]+10,box[1]+4,box[2]-18-(hint?hint+8:0),std::max(18,canvas_.lineHeight(12))},12,accent,16);
            if(hint)canvas_.text(picturePrompt(shopModeControl)+" Menu",{box[0]+box[2]-8-hint,box[1]+4,hint,18},9,muted,20);
        }
        canvas_.clip({box[0]+4,box[1]+4,box[2]-8,box[3]-8});
        const int first=compact?firstClassicCommand(rows,commandRowsShown()):0;
        const int end=hidden?first:compact?std::min(first+commandRowsShown(),int(list->buttons.size())):int(list->buttons.size());
        for(int i=first;i<end;++i){
            const auto& button=*list->buttons[i];
            if(!compact&&!button.visible)continue;
            const auto row=battleRow(index,i);
            if(rows.cursor==i)canvas_.select(row);
            const int inset=compact?strip_->commandInset:16;
            canvas_.text(button.text,{row[0]+inset,row[1],row[2]-inset-(compact?2:28),row[3]},12,button.active?ink:muted,16);
        }
        canvas_.restoreClip();
        if(v.u8(0x7c4c)&&index>=3&&index<6&&!(hidden&&!pointerEnabled_)){
            // The side and One/All switches: for touch and the mouse only
            // (the directions do the same with buttons).
            for(const auto& button:story_->battleControls.targetButtons[index])if(button){
                const auto r=button->rect;
                ui(UiFamily::overlay,corner(r));
                canvas_.panel(r);
                const bool all=rows.cursor>=0&&rows.cursor<int(rows.values.size())&&rows.values[rows.cursor]<0;
                const auto label=button->image==0xa1?(all?"One":"All"):(button->id==-5||button->id==-4?"Enemies":"Allies");
                canvas_.text(label,r,12,ink,18);
            }
        }
    }
    void drawBattle(){
        const auto& s=*story_;
        const auto mode=s.battle.view().i32(0x6de8)==0?BattleRenderMode::sceneVisibility:BattleRenderMode::setupInspection;
        auto scene=renderBattleStory(s,mode);
        if(!s.battleEnd.completed&&mode!=BattleRenderMode::sceneVisibility){
            if(!hud_)hud_=prepareBattleHudAssets(settings_.root);
            const bool mirrored=(s.battle.view().u32(0x7de8)&4U)!=0;
            for(unsigned i=0;i<13;++i){
                const auto actor=s.battle.actor(i);const auto handle=actor.u64(0x648);
                if(!actor.u8(0)||!handle||handle>s.scene.effects->objects.size())continue;
                const auto& object=s.scene.effects->objects[handle-1];const auto& model=s.battleModels[i];
                const auto position=model.presentation.valid?std::array<float,2>{model.presentation.position[0],model.presentation.position[1]}:
                    std::array<float,2>{object.x,object.y};
                const auto flip=model.presentation.valid?model.presentation.flip:model.placement.flip;
                const auto draw=battleBasicAilmentDraw(s.battle,i,model.visible,position,{0,model.statusOffsetY},flip);
                if(draw)for(const auto& cmd:battleBasicAilmentSprites(*draw,hud_->statusAnimation,mirrored))
                    drawBattleBasicAilmentSprite(scene.pixels,artworkPixels(hud_->images.at(unsigned(cmd.texture-1))),cmd);
            }
        }
        drawnBattleActors_=visibleBattleActorParts(scene);
        std::vector<SceneBox> actors;
        for(const auto& part:drawnBattleActors_)actors.push_back(part.second);
        const auto focus=presentationUnion(actors);
        layout_=presentationFor(false,focus);
        const bool adaptive=display_.presentation.mode==PresentationMode::adaptive;
        if(!portrait_&&adaptive)applyClassicBattleLayout(layout_,display_.presentation,focus);
        hudOverlay_.reset();
        if(!portrait_&&adaptive){
            // Party slots are 0..4; enemies follow.
            std::vector<SceneBox> party;
            for(const auto& part:drawnBattleActors_)if(part.first<5)party.push_back(part.second);
            if(!party.empty()){
                const auto squeezed=classicHudSpace(layout_.overlay,presentationUnion(party));
                if(squeezed.stretchY!=1)hudOverlay_=squeezed;
            }
        }
        if(s.battleEnd.completed){
            if(const auto rgba=battleScreenColor(s.battle,0xa8))canvas_.screen(layout_.effects,*rgba);
        }else if(mode==BattleRenderMode::sceneVisibility)canvas_.screen(layout_.effects,0xffffffffU);
        canvas_.scene(scene.pixels,layout_.battle,{0,0,width,height});
        if(s.battleEnd.completed||mode==BattleRenderMode::sceneVisibility||sceneOnly_)return;
        if(!secondScreenUi())battleWindows();
        place_.reset();hudOverlay_.reset();
        ui();
        battleMessages();
    }
    // The party and enemy windows and the command lists.
    // Lays out the look's enemy, command and party windows: in landscape
    // along the bottom, in a band on portrait phones and second screens.
    void layoutBattleStrip(){
        strip_.reset();battlePage_.reset();
        const auto& s=*story_;
        if(!hud_)hud_=prepareBattleHudAssets(settings_.root);
        if(portrait_)place_=bandPlace({0,0,0,0},0,0); // the band's own units from here on
        ui(UiFamily::overlay,UiAnchor::bottomLeft);
        BattleStripText text;
        text.width=[&](const std::string& value){return canvas_.measure(value,12);};
        for(unsigned slot=0;slot<5;++slot)if(s.battle.actor(slot).u8(0))text.names.push_back(s.names.members.at(s.battle.actor(slot).i32(0x10)));
        if(const auto& list=s.battleScene.subLists.at(0))for(const auto& button:list->buttons)if(button)text.commands.push_back(button->text);
        text.enemies=battleEnemyHudNames(s.battle,[&](int id){return s.battleControls.enemies.at(id);});
        text.actor=s.battleControls.rows.at(0).heading;
        text.hint=canvas_.measure(picturePrompt(shopModeControl)+" Menu",9);
        text.gauge=int(hud_->animation.frames.at(0x88).width);
        text.line=canvas_.lineHeight(12);
        const auto list=battleList();text.commandShown=list&&*list==0;
        const auto hand=canvas_.handRoom();text.handTip=hand[0];text.handBody=hand[1];
        if(drawingSecond_&&list&&*list&&s.battle.view().u8(0x7c4c))
            for(const auto& button:s.battleScene.subLists.at(*list)->buttons)if(button)text.targetName=std::max(text.targetName,canvas_.measure(button->text,12));
        // Under the windows of a phone: the target buttons (layoutBattlePage).
        const int buttons=drawingSecond_?0:40;
        strip_=portrait_?battleBandStrip(int(uiLook),text,band_.width,std::max(240,band_.height-buttons)):battleStrip(int(uiLook),text);
        if(portrait_&&drawingSecond_)secondListPlace_=place_;
    }
    void battleWindows(){
        const auto& s=*story_;
        // A list page is laid out from the top of the screen.
        if(battleList()&&inventoryPage())hudOverlay_.reset();
        layoutBattleStrip();
        if(battlePartyHudVisible(s.battle)){
            if(!hud_)hud_=prepareBattleHudAssets(settings_.root);
            const bool targets=s.battle.view().u8(0x7c4c)!=0;
            const auto memberName=[&](int id){return s.names.members.at(id);};
            const auto enemyName=[&](int id){return s.battleControls.enemies.at(id);};
            const auto systemText=[&](int id){return s.battleSystemMessage(id);};
            auto party=battlePartyHud(s.battle,5,hud_->animation,targets,memberName,systemText,s.battleControls.language,*strip_);
            auto enemies=battleEnemyHud(s.battle,enemyName,*strip_);
            // The chosen target is framed in these windows (its own list is
            // not drawn here: see targetListHidden).
            if(const auto target=battleTarget()){
                const Rect partyRows=strip_->partyRow(0),enemyRows=strip_->enemyRowRect(0);
                for(unsigned slot=0;slot<5;++slot)if(battleTargets(*target,slot)&&s.battle.actor(slot).u8(0))
                    party.push_back({BattleHudKind::border,{partyRows[0],partyRows[1]+int(slot)*partyRows[3],partyRows[2],partyRows[3]},3});
                std::set<int> rows;
                for(unsigned slot=5;slot<13;++slot)if(battleTargets(*target,slot))rows.insert(battleEnemyHudRow(s.battle,slot));
                if(!enemies.empty())for(const int row:rows)if(row>=0)
                    enemies.push_back({BattleHudKind::border,{enemyRows[0],enemyRows[1]+enemyRows[3]*row,enemyRows[2],enemyRows[3]},3});
            }
            if(portrait_){
                // A second screen lists the targets in the enemy window's place.
                hud(party);
                // With no enemy left, FFD's row under the party is free for results.
                const bool empty=uiLook==UiLook::ffd&&enemies.size()<=1;
                if(!(targets&&drawingSecond_)&&!empty)hud(enemies);
                bandBelow_=std::max(strip_->party[1]+strip_->party[3],strip_->enemy[1]+strip_->enemy[3])+8;
                if(uiLook==UiLook::ffd)bandBelow_=strip_->party[1]+strip_->party[3]+4;
            }else{
                if(!enemies.empty()){
                    ui(UiFamily::overlay,UiAnchor::bottomLeft);
                    hud(enemies);
                }
                ui(UiFamily::overlay,UiAnchor::bottomRight);
                hud(party);
            }
        }
        battleMenu();
    }
    // While a target is chosen with buttons, the hand points at it on the
    // battlefield: one combatant, or each one of a whole side.
    // The target row under the cursor while a target is chosen: a slot, or
    // -2 all allies, -4 all opponents, -6 everyone.
    // The look's battle windows as last drawn (battle_strip.h).
    std::optional<BattleStrip> strip_;
    std::optional<int> battleTarget()const{
        const auto& s=*story_;
        if(!s.battle.view().u8(0x7c4c))return {};
        const auto index=battleList();
        if(!index)return {};
        const auto& rows=s.battleControls.rows.at(*index);
        if(rows.cursor<0||rows.cursor>=int(rows.values.size()))return {};
        return rows.values[std::size_t(rows.cursor)];
    }
    static bool battleTargets(int target,unsigned slot){
        return target==int(slot)||target==-6||(target==-4&&slot>=5)||(target==-2&&slot<5);
    }
    // The target list is not drawn beside the battlefield: the hand marks
    // the target there and its name is framed in the bottom windows. A
    // second screen keeps the list, as the place to tap.
    bool targetListHidden()const{return story_->battle.view().u8(0x7c4c)&&!drawingSecond_;}
    void targetHands(){
        if(sceneOnly_)return;
        const auto chosen=battleTarget();
        if(!chosen)return;
        const int target=*chosen;
        std::map<unsigned,SceneBox> boxes;
        for(const auto& [slot,box]:drawnBattleActors_){
            if(!battleTargets(target,slot))continue;
            auto [at,fresh]=boxes.try_emplace(slot,box);
            if(!fresh){auto& b=at->second;b.left=std::min(b.left,box.left);b.top=std::min(b.top,box.top);b.right=std::max(b.right,box.right);b.bottom=std::max(b.bottom,box.bottom);}
        }
        const auto& t=layout_.battle;
        const float scale=float(std::max(1.0,std::floor(t.scale)));
        for(const auto& [slot,box]:boxes)
            canvas_.pointAt(float(t.physicalX(box.left)),float(t.physicalY((box.top+box.bottom)/2)),scale,true);
    }
    // Results, captions and battle messages: always with the battle scene.
    void battleMessages(){
        const auto& s=*story_;
        targetHands();
        if(const auto v=battleVictoryResult(s.battle,5,[&](int id){return s.battleSystemMessage(id);},
            [&](unsigned i){return s.battleResultMemberText(i);})){
            victory(*v);place_.reset();ui();
        }
        if(const auto caption=battleTopMessageText(s.battle)){
            ui(UiFamily::overlay,UiAnchor::top);
            canvas_.panel(band(0,32,UiAnchor::top));canvas_.text(*caption,{10,0,width-20,32},12,ink,18);
        }
        const auto v=s.battle.view();
        if(v.u8(0x7d78)&&portrait_){
            std::vector<std::string> page;
            const auto first=v.u32(0x7d8c);
            const auto& lines=s.battleScene.bottomMessageLines;
            for(unsigned i=0;i<4&&std::size_t(first)+i<lines.size();++i)page.push_back(lines[first+i]);
            bandWindow({},page,bandBelow_,typed_.limit(),battleWindow);
        }else if(v.u8(0x7d78)){
            ui(UiFamily::overlay,UiAnchor::bottom);
            const auto first=v.u32(0x7d8c);
            const auto& lines=s.battleScene.bottomMessageLines;
            int letters=typed_.limit();
            std::vector<std::string> page;
            for(unsigned i=0;i<4&&std::size_t(first)+i<lines.size();++i)page.push_back(lines[first+i]);
            if(smallTextWindow(page))textWindow(10,376,620,{},page,true,letters,battleWindow);
            else openingWindow(battleWindow,{10,276,620,100},[&]{
                for(unsigned i=0;i<4&&std::size_t(first)+i<lines.size();++i)canvas_.text(TypedText::take(lines[first+i],letters),{20,280+22*int(i),600,22},12);
            });
        }
        if(const auto rgba=battleScreenColor(s.battle,0xa8))canvas_.screen(layout_.effects,*rgba);
        ui();
        if(const auto prizes=battleItemResultPresentation(s.battle,[&](int id){return s.battleSystemMessage(id);},
            [&](int id){return std::make_pair(s.battleControls.items.at(id)[0],int(s.battlePersistent.items.at(id).view().u8(0x10)));})){
            const auto frame=resultFrame(false);
            canvas_.ui(frame.space,UiAnchor::topLeft);
            std::vector<SpoilsItem> items;for(const auto& item:prizes->rows)items.push_back({item.name,item.count,item.icon});
            drawPage(spoilsPage(prizes->title,items,pageStyle(frame.space)),frame,PageGround::none);
            ui();
            if(prizes->fade)canvas_.screen(layout_.effects,prizes->fade);
            place_.reset();
        }
        ui(UiFamily::panel,UiAnchor::topLeft);
        if(quick_>=0){
            listPanel(battleQuickBox,{s.battle.autoOn()?"Auto Off":"Auto","Run"},quick_,battleQuickPitch);
            canvas_.text(prompts("{confirm} Select    {cancel} Back"),{20,64,126,14},10,muted,18);
        }else if(run_){canvas_.panel({12,10,142,32});canvas_.text("Cancel   "+picturePrompt(cancelControl),{12,10,142,32},12,ink,18);}
    }
    void listPanel(Rect box,const std::vector<std::string>& rows,int selection,int line=28,int first=0,int shown=-1){
        canvas_.panel(box);
        if(shown<0)shown=int(rows.size());
        for(int i=first;i<std::min(int(rows.size()),first+shown);++i){
            const Rect r{box[0]+5,box[1]+5+(i-first)*line,box[2]-10,line};
            if(i==selection)canvas_.select(r);
            canvas_.text(rows[i],{r[0]+11,r[1],r[2]-22,r[3]},14,i==selection?accent:ink,16);
        }
    }
    // A page of the party menu in the chosen look (party_pages.h).
    void partyPage(){
        const auto menu=partyView(true);
        drawPage(menu,menuFrame());
    }
    // What is behind a page: its own ground; the game, for a page that is one
    // window which opens and closes; or the game, left as it is.
    enum class PageGround {own,window,none};
    void drawPage(const FieldMenuPresentation& menu,const MenuFrame& frame,PageGround ground=PageGround::own){
        const bool over=ground==PageGround::window;
        canvas_.ui(frame.space,UiAnchor::topLeft);
        if(ground==PageGround::own)canvas_.fill({0,0,frame.space.width+1,frame.space.height+1},0x0c183aff);
        const auto above=[&](int i){return std::find(menu.overlays.begin(),menu.overlays.end(),i)!=menu.overlays.end();};
        const auto select=[&](bool top){
            for(const auto& r:menu.selections){
                bool covered=false;const Point centre{r[0]+r[2]/2.0,r[1]+r[3]/2.0};
                for(int i:menu.overlays)covered=covered||inside(centre,menu.windows[std::size_t(i)]);
                if(covered!=top)continue;
                const auto* c=top?nullptr:[&]()->const Rect*{for(const auto& clip:menu.clips)if(r[0]>=clip.rect[0]-4&&r[0]<clip.rect[0]+clip.rect[2]&&r[1]+r[3]>clip.rect[1]&&r[1]<clip.rect[1]+clip.rect[3])return &clip.rect;return nullptr;}();
                if(c)canvas_.clip({c->at(0)-2,c->at(1)-2,c->at(2)+4,c->at(3)+4});
                canvas_.select(r);
                if(c)canvas_.restoreClip();
            }
        };
        const auto clipOf=[&](std::size_t i,bool icons)->const FieldMenuPresentation::Clip*{
            for(const auto& c:menu.clips)if(i>=(icons?c.icon:c.text)&&i<(icons?c.iconEnd:c.textEnd))return &c;
            return nullptr;
        };
        std::optional<Rect> opening; // the part of a window that is still opening
        const auto clipped=[&](std::size_t i,bool icons,const auto& draw){
            const auto* c=clipOf(i,icons);
            if(c)canvas_.clip(c->rect);
            draw();
            if(c){if(opening)canvas_.clip(*opening);else canvas_.restoreClip();}
        };
        const std::size_t split=menu.overlayText<0?menu.text.size():std::size_t(menu.overlayText);
        const auto words=[&](std::size_t from,std::size_t to){
            for(std::size_t i=from;i<to;++i){
                const auto& t=menu.text[i];const Point centre{t.x+t.width/2.0,t.y+t.height/2.0};
                const auto holds=[&](const Rect& r){return inside(centre,r);};
                canvas_.reading(std::none_of(menu.lists.begin(),menu.lists.end(),holds)&&std::none_of(menu.selections.begin(),menu.selections.end(),holds)&&
                    std::none_of(menu.members.begin(),menu.members.end(),[&](const auto& m){return holds(m.rect);}));
                clipped(i,false,[&]{canvas_.text(t.text,{t.x,t.y,t.width,t.height},t.fontSize>14?int(t.fontSize):12,t.color,t.flags);});
            }
            canvas_.reading(false);
        };
        if(over&&!menu.windows.empty()){
            const auto now=openWindow(pauseWindow,menu.windows[0]);
            canvas_.panel(now);
            if(now[3]<menu.windows[0][3]){opening=now;canvas_.clip(now);}
        }else for(int i=0;i<int(menu.windows.size());++i)if(!above(i))canvas_.panel(menu.windows[std::size_t(i)]);
        for(const auto& r:menu.marked){
            // Not where a window over the page covers the hand.
            const Point wrist{r[0]-6.0,r[1]+r[3]/2.0},tip{r[0]+8.0,wrist[1]};
            if(std::none_of(menu.overlays.begin(),menu.overlays.end(),[&](int i){const auto& w=menu.windows[std::size_t(i)];return inside(wrist,w)||inside(tip,w);}))
                canvas_.waiting(r,motionOn());
        }
        select(false);
        for(std::size_t i=0;i<menu.icons.size();++i){const auto& t=menu.icons[i];clipped(i,true,[&]{icon(t[0],t[1],t[2]);});}
        if(!menu.sprites.rgba.empty())canvas_.image(menu.sprites,{0,0,menu.sprites.width,menu.sprites.height});
        if(!menu.faces.empty()){
            ArtworkFrame artwork(overlay_?&*overlay_:nullptr,activeArtwork());
            for(const auto& face:menu.faces)if(face.file==shopFace){
                try{
                    if(!fileArt_)fileArt_.emplace(settings_.root);
                    const auto& image=fileArt_->portrait(story_->battlePersistent.members.at(face.member));
                    canvas_.image(image,{face.at[0],face.at[1],image.width,image.height});
                }catch(const std::exception&){}
            }else if(const auto* card=pageFile(face.file);card&&card->save&&card->save->party[std::size_t(face.member)])try{
                const auto& image=fileArt_->portrait(card->save->party[std::size_t(face.member)]->image);
                canvas_.image(image,{face.at[0],face.at[1],image.width,image.height});
            }catch(const std::exception&){ /* A missing picture cannot make a save unavailable. */ }
        }
        for(const auto& arrow:menu.scrollArrows)scrollMark(arrow.rect[0]+arrow.rect[2]/2+4,arrow.rect[1]+arrow.rect[3]/2-2,arrow.down);
        words(0,split);
        if(menu.overlays.empty()){
            if(ground==PageGround::own)closeWindow(questionWindow);
            for(const auto& f:menu.fills)canvas_.fill(f.rect,f.color);
        }else{
            const auto& window=menu.windows[std::size_t(menu.overlays.front())];
            const auto now=openWindow(questionWindow,window);
            if(now[3]<window[3]){
                canvas_.dropHands();opening=now;canvas_.panel(now);canvas_.clip(now);
                words(split,menu.text.size());
            }else{
                for(int i:menu.overlays)canvas_.panel(menu.windows[std::size_t(i)]);
                select(true);
                for(const auto& f:menu.fills)canvas_.fill(f.rect,f.color);
                words(split,menu.text.size());
            }
        }
        if(opening){canvas_.restoreClip();canvas_.dropHands();}
    }
    // --- Menu motion (menu_motion.h) ---------------------------------------
    enum MotionWindow {questionWindow=1,dialogueWindow,battleWindow,choiceWindow,pauseWindow};
    WindowMotion windows_;PageFade fade_;double motionNow_=0;
    double shotClock_=0;std::optional<bool> motionTest_; // pictures and tests step the clock themselves
    bool motionOn()const{return motionTest_?*motionTest_:graphics_.animations&&settings_.smoke.empty()&&settings_.matrix.empty()&&settings_.shots.empty();}
    double menuClock()const{
        if(!settings_.smoke.empty()||!settings_.matrix.empty()||!settings_.shots.empty())return shotClock_;
        return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-processStart).count();
    }
    const MotionPace& pace()const{return motionPaces[std::size_t(uiLook)];}
    Rect openWindow(int id,Rect r){return windows_.opened(id,r,motionNow_,pace(),motionOn());}
    // The rest of a window that has just closed, in the space it was drawn in.
    void closeWindow(int id){if(const auto r=windows_.closing(id,motionNow_,pace(),motionOn()))canvas_.panel(*r);}
    // A window at r and, once it is open that far, what is in it.
    template<class Contents> void openingWindow(int id,Rect r,const Contents& contents){
        const auto now=openWindow(id,r);
        canvas_.panel(now);
        if(now[3]>=r[3]){contents();return;}
        canvas_.clip(now);contents();canvas_.restoreClip();
    }
    bool motionRunning()const{const double now=menuClock();return roll_||(motionOn()&&(fade_.running(now)||windows_.running(now)));}
    // The page on the main screen, for the fade between two of them; 0 where
    // the game has its own way of changing the picture.
    std::uint64_t pageKey()const{
        constexpr std::uint64_t field=1,party=100,config=party+8;
        if(page_==FrontPage::title)return 500;
        if(configTab())return config;
        if(page_==FrontPage::overwrite)return 400+std::uint64_t(FrontPage::load); // a question over the list
        if(page_==FrontPage::save)return 400+std::uint64_t(FrontPage::load);
        if(page_!=FrontPage::game&&page_!=FrontPage::pause)return menuPage()?400+std::uint64_t(page_):0;
        if(!story_||battle())return 0;
        if(secondScreenUi())return field;
        if(map_||story_->worldMap)return 3;
        if(story_->scene.nameInput.active)return 5;
        if(story_->scene.helpInput.active)return story_->scene.helpInput.current==2?7:6;
        if(story_->fieldShopOpen())return 4;
        if(!story_->fieldMenu.active()&&story_->fieldMenuRequested())return party;
        if(story_->fieldMenu.active())return party+std::uint64_t(std::max(0,story_->fieldMenu.state.view().i32(0x10)));
        return field;
    }
    // The picture before a press that may turn the page, so that it can fade
    // out. Not without a GPU (New 3DS, PS4) and not
    // on the Vita: there the new page only fades in.
    Owned<SDL_Texture,SDL_DestroyTexture> before_{nullptr,SDL_DestroyTexture};
    int beforeWidth_=0,beforeHeight_=0;double beforeAt_=-1;std::uint64_t beforeKey_=0;bool keeping_=false;
    void keepPicture(){
        if constexpr(consolePlatform()==ConsolePlatform::vita)return; // its renderer is fragile about clip areas, see retired_
        if(!motionOn()||second_||keeping_||region_.empty()||(canvas_.software()&&settings_.shots.empty()))return;
        const auto key=pageKey();
        if(!key||fade_.running(menuClock()))return;
        keeping_=true;beforeAt_=-1;
        try{
            if(!before_||beforeWidth_!=region_.width||beforeHeight_!=region_.height){
                before_.reset(checked(SDL_CreateTexture(renderer_,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_TARGET,region_.width,region_.height)));
                beforeWidth_=region_.width;beforeHeight_=region_.height;
                check(SDL_SetTextureBlendMode(before_.get(),SDL_BLENDMODE_NONE));
            }
            check(SDL_SetRenderTarget(renderer_,before_.get()));
            draw();canvas_.hands();
            beforeAt_=menuClock();beforeKey_=key;
        }catch(const std::exception&){before_.reset();} // no picture: the page fades in only
        SDL_SetRenderTarget(renderer_,nullptr);
        keeping_=false;
    }
    bool keptPicture()const{
        return before_&&beforeAt_>=0&&beforeKey_==fade_.key()&&motionNow_-beforeAt_<600&&beforeWidth_==region_.width&&beforeHeight_==region_.height;
    }
    void fieldMenu(){
        if(story_->fieldShopOpen())drawPage(shopView(),menuFrame());
        else partyPage();
    }
    // The prompt as a picture of its key or button, or its name where there
    // is no picture (button_pictures.h).
    std::string picturePrompt(int binding)const{
        if(touchPad_&&!padPrompt_){
            switch(binding){
            case confirmControl:return buttons::touch(buttons::touchConfirm);case cancelControl:return buttons::touch(buttons::touchCancel);
            case partyMenuControl:return buttons::touch(buttons::touchMenu);case pauseControl:return buttons::touch(buttons::touchPause);
            case upControl:return buttons::text(buttons::dpadFirst+1);case downControl:return buttons::text(buttons::dpadFirst+2);
            case leftControl:return buttons::text(buttons::dpadFirst+4);case rightControl:return buttons::text(buttons::dpadFirst+8);
            default:break;
            }
        }
        const auto drawn=bindingPicture(padPrompt_&&controls_.pad[binding],binding);
        return drawn.empty()?prompt(binding):drawn;
    }
    std::string bindingPicture(bool pad,int binding)const{
        return pad?buttons::pad(nintendoPadPrompts?exchangeXY(controls_.pad[binding]):controls_.pad[binding],padFamily):
            buttons::key(controls_.keys[binding]);
    }
    std::string picturePair(int a,int b)const{
        const auto one=picturePrompt(a),two=picturePrompt(b);
        const auto arms=[](const std::string& t){const auto c=t.size()==3?buttons::at(t,0):0;return c>=buttons::dpadFirst&&c<buttons::dpadFirst+16?unsigned(c-buttons::dpadFirst):0U;};
        if(arms(one)&&arms(two))return buttons::text(buttons::dpadFirst+(arms(one)|arms(two)));
        return one+(buttons::any(one)&&buttons::any(two)?"":" / ")+two;
    }
    std::string prompts(std::string text)const{
        const auto prompt=[&](int binding){return picturePrompt(binding);};
        const auto pair=[&](int a,int b){return picturePair(a,b);};
        const auto move=[&]{
            const auto all=picturePair(upControl,downControl),sides=picturePair(leftControl,rightControl);
            const auto a=buttons::at(all,0),b=buttons::at(sides,0);
            return all.size()==3&&sides.size()==3&&a>=buttons::dpadFirst&&a<buttons::dpadFirst+16&&b>=buttons::dpadFirst&&b<buttons::dpadFirst+16?
                buttons::text(buttons::dpadFirst):all+(buttons::any(all)&&buttons::any(sides)?"":" / ")+sides;
        };
        const std::pair<const char*,std::string> replacements[]={
            {"{confirm}",(touchPad_&&!padPrompt_?"Tap / ":"")+prompt(confirmControl)},{"{cancel}",prompt(cancelControl)},{"{menu}",prompt(partyMenuControl)},
            {"{vertical}",pair(upControl,downControl)},{"{horizontal}",pair(leftControl,rightControl)},
            {"{up}",prompt(upControl)},{"{down}",prompt(downControl)},{"{pause}",prompt(pauseControl)},
            {"{members}",pair(previousMemberControl,nextMemberControl)},{"{context}",prompt(shopModeControl)},
            {"{move}",move()},
            {"{optimize}",prompt(optimizeControl)},
            {"{remove}",prompt(removeEquipmentControl)},{"{sort}",prompt(sortControl)} // The Windows tool's pages only.
        };
        for(const auto& entry:replacements)for(auto at=text.find(entry.first);at!=std::string::npos;at=text.find(entry.first,at+entry.second.size()))
            text.replace(at,std::strlen(entry.first),entry.second);
        return text;
    }
    std::function<void()> dialogueSpace_; // where the last dialogue window stood, for its closing
    void dialogue(){
        auto& s=*story_;const auto& scene=s.scene;
        const auto& message=scene.message;
        if(message.active()&&scene.messageConstants&&portrait_){
            // Portrait: the window fills the band's width and the page re-wraps to it.
            const bool speaker=s.work.dialogueControlsScripted?fieldMessageSpeakerVisible(s.work.messageSkipMode,message):message.nameShown;
            const int pageSize=scene.messageConstants->u8(0x70),first=message.words[FieldMessage::page]*pageSize;
            std::vector<std::string> page;
            for(int i=0;i<std::min<int>(pageSize,message.words[FieldMessage::shown]);++i)
                if(first+i>=0&&std::size_t(first+i)<message.lines.size())page.push_back(message.lines[first+i]);
            bandWindow(speaker?message.speaker:std::string{},page,8,typed_.limit(),dialogueWindow);
            dialogueSpace_=[this]{bandUi();};
        }else if(message.active()&&scene.messageConstants&&dialogueGap()){
            // Between the pads: narrower, re-wrapped, on the screen's bottom edge.
            const auto gap=*dialogueGap();
            const bool speaker=s.work.dialogueControlsScripted?fieldMessageSpeakerVisible(s.work.messageSkipMode,message):message.nameShown;
            const int pageSize=scene.messageConstants->u8(0x70),first=message.words[FieldMessage::page]*pageSize;
            std::vector<std::string> page;
            for(int i=0;i<std::min<int>(pageSize,message.words[FieldMessage::shown]);++i)
                if(first+i>=0&&std::size_t(first+i)<message.lines.size())page.push_back(message.lines[first+i]);
            const auto& u=layout_.overlay;
            canvas_.space(u.originX,u.originY,u.scale,u.clip);
            textWindow(gap[0],u.height-8,gap[1],speaker?message.speaker:std::string{},page,true,typed_.limit(),dialogueWindow);
            dialogueSpace_=[this]{const auto& o=layout_.overlay;canvas_.space(o.originX,o.originY,o.scale,o.clip);};
        }else if(message.active()&&scene.messageConstants){
            const int y=s.work.dialogueControlsScripted&&fieldMessageWindowY(message)!=292?0:276;
            ui(UiFamily::overlay,y==0?UiAnchor::top:UiAnchor::bottom);
            dialogueSpace_=[this,y]{ui(UiFamily::overlay,y==0?UiAnchor::top:UiAnchor::bottom);};
            const bool speaker=s.work.dialogueControlsScripted?fieldMessageSpeakerVisible(s.work.messageSkipMode,message):message.nameShown;
            const int pageSize=scene.messageConstants->u8(0x70),first=message.words[FieldMessage::page]*pageSize;
            std::vector<std::string> page;
            for(int i=0;i<std::min<int>(pageSize,message.words[FieldMessage::shown]);++i)
                if(first+i>=0&&std::size_t(first+i)<message.lines.size())page.push_back(message.lines[first+i]);
            if(smallTextWindow(page))textWindow(10,y?376:0,620,speaker?message.speaker:std::string{},page,y!=0,typed_.limit(),dialogueWindow);
            else openingWindow(dialogueWindow,{10,y,620,100},[&]{
            if(speaker)canvas_.text(message.speaker,{20,y+4,600,18},12);
            int letters=typed_.limit();
            for(int i=0;i<std::min<int>(pageSize,message.words[FieldMessage::shown]);++i)
                if(first+i>=0&&std::size_t(first+i)<message.lines.size())
                    canvas_.text(TypedText::take(message.lines[first+i],letters),{20,y+22+i*22,600,22},12);
            });
        }else if(dialogueSpace_){dialogueSpace_();closeWindow(dialogueWindow);}
        const auto& choice=scene.yesNo;
        if(choice.active&&!typed_.typing()){
            ui(UiFamily::overlay,corner(choice.rect));
            std::vector<std::string> rows;
            for(int i=0;i<choice.visibleRows();++i)rows.push_back(choice.labels.at(choice.first+i));
            const auto now=openWindow(choiceWindow,choice.rect);
            if(now[3]<choice.rect[3])canvas_.panel(now);else listPanel(choice.rect,rows,choice.cursor-choice.first,48);
        }
        ui();
        if(s.chapterGateVisible()){
            listPanel({350,190,278,84},{s.fieldSystemMessage(0x215),s.fieldSystemMessage(0x216)},scene.connect->selection,35);
            if(scene.connect->current==7){canvas_.panel({81,90,478,92});canvas_.paragraph(s.chapterGateSaveNotice(),{96,105,448,64});}
        }
        if(s.clearSave&&!s.clearSaveAwaitingResult()&&s.clearSave->state!=1){
            canvas_.panel({46,96,548,126});canvas_.paragraph(s.clearSavePrompt(),{62,110,516,100});
            listPanel({245,235,150,79},{"Yes","No"},s.clearSave->selection,34);
        }
    }
    // Portrait status strip when the band is free: location, then each
    // active member's HP and MP (a handheld-style second screen).
    void bandStatus(){
        const auto& s=*story_;
        if(band_.height<60)return;
        std::vector<std::string> lines;
        try{
            if(!saveLocations_)saveLocations_.emplace(settings_.root);
            std::optional<int> named;if(s.work.mapNameId)named=s.work.mapNameId;
            lines.push_back(saveLocations_->name(s.mapId,named,*s.banks.story));
        }catch(const std::exception&){}
        try{
            if(!fileArt_)fileArt_.emplace(settings_.root);
            auto& art=*fileArt_;
            const auto& party=s.partyGroups();
            for(int i=0;i<5;++i){
                const int id=party.groups.at(party.active).at(std::size_t(i));
                if(id<0)continue;
                const auto image=s.battlePersistent.members.at(std::size_t(id)).view();
                const auto member=[&](int kind){return fieldMenuMemberText(image,art.tables,kind,art.jobs,[&](int m){return art.messages.at(m);});};
                lines.push_back(s.names.members.at(id)+"   HP "+member(4)+"/"+member(5)+"   MP "+member(6)+"/"+member(7));
            }
        }catch(const std::exception&){}
        if(lines.empty())return;
        bandUi();
        // Five members keep clear of the pad.
        const int row=std::clamp((band_.height-24)/int(lines.size()),canvas_.lineHeight(12)+1,22);
        const int width=band_.width-16,height=int(lines.size())*row+12;
        canvas_.panel({8,8,width,height});
        for(std::size_t i=0;i<lines.size();++i)canvas_.text(lines[i],{20,14+int(i)*row,width-24,row},12,i?ink:accent,16);
    }
    // A text window across the top of the portrait band: an optional title
    // line, then `lines` re-wrapped to the band's width (original line breaks
    // are kept). Returns the window's bottom in band UI pixels.
    int bandWindow(const std::string& title,const std::vector<std::string>& lines,int top=8,int letters=INT_MAX,int id=0){
        bandUi();
        // Where the room under `top` is too small, over what stands there.
        const int height=textWindowHeight(textWindowLines(band_.width-16,lines).size(),!title.empty());
        return textWindow(8,std::clamp(band_.height-height,0,top),band_.width-16,title,lines,false,letters,id);
    }
    // A line of text is taller than the design's 22 units on a small screen.
    int textWindowPitch(){return std::max(22,canvas_.lineHeight(12)+1);}
    int textWindowHead(bool title){return title?std::max(22,canvas_.lineHeight(12)+5):4;}
    int textWindowHeight(std::size_t lines,bool title){return std::max(textWindowHead(title)+int(lines)*textWindowPitch()+8,100);}
    std::vector<std::string> textWindowLines(int width,const std::vector<std::string>& lines){
        std::vector<std::string> wrapped;std::string rest;
        for(std::size_t i=0;i<lines.size();++i){
            auto parts=canvas_.wrap(rest.empty()?lines[i]:rest+' '+lines[i],width-24,12);rest.clear();
            if(parts.empty())parts.emplace_back();
            // Words that do not fit go in front of the next line, where that
            // one goes on with the sentence.
            if(parts.size()>1&&i+1<lines.size()&&!lines[i+1].empty()&&lines[i+1][0]>='a'&&lines[i+1][0]<='z'){rest=parts.back();parts.pop_back();}
            wrapped.insert(wrapped.end(),parts.begin(),parts.end());
        }
        return wrapped;
    }
    // The original's 620x100 message window has no room for this text.
    bool smallTextWindow(const std::vector<std::string>& lines){
        return canvas_.lineHeight(12)>18||std::any_of(lines.begin(),lines.end(),[&](const auto& line){return canvas_.measure(line,12)>596;});
    }
    // A dialogue-style window at UI (x, y) in the current space, `width`
    // wide, its lines re-wrapped; `up` grows it upward from y. Returns the
    // edge away from y.
    int textWindow(int x,int y,int width,const std::string& title,const std::vector<std::string>& lines,bool up,int letters=INT_MAX,int id=0){
        const auto wrapped=textWindowLines(width,lines);
        const int pitch=textWindowPitch(),head=textWindowHead(!title.empty()),height=textWindowHeight(wrapped.size(),!title.empty());
        const int top=up?y-height:y;
        const auto words=[&]{
            if(!title.empty())canvas_.text(title,{x+12,top+4,width-24,head-4},12);
            for(std::size_t i=0;i<wrapped.size();++i)canvas_.text(TypedText::take(wrapped[i],letters),{x+12,top+head+int(i)*pitch,width-24,pitch},12);
        };
        if(id)openingWindow(id,{x,top,width,height},words);
        else{canvas_.panel({x,top,width,height});words();}
        return up?top:top+height;
    }
    // Landscape with the pad over the game: the free width between the D-pad
    // and the buttons at the bottom, in overlay canvas pixels, when the usual
    // 620-wide dialogue window would touch the pad.
    std::optional<std::array<int,2>> dialogueGap()const{
        if(portrait_||!touchPad_)return {};
        const auto l=touchPadLayout(region_.width,region_.height,picture());
        if(touchPadBeside(l,picture()))return {};
        const auto& u=layout_.overlay;
        const double left=l.dpad.x+l.dpad.width+8,right=std::min(l.cancel.x,l.confirm.x)-8;
        const double windowLeft=u.originX+(u.width-620)/2.0*u.scale,windowRight=windowLeft+620*u.scale;
        if(left<=windowLeft&&right>=windowRight)return {};
        const int x=int(std::ceil((left-u.originX)/u.scale)),w=int(std::floor((right-u.originX)/u.scale))-x;
        if(w<200)return {};
        return std::array<int,2>{x,w};
    }
    void drawField(){
        auto& s=*story_;const auto& scene=s.scene;
        if(!sceneOnly_&&(map_||s.worldMap)){world(map_?*map_:*s.worldMap);return;}
        if(!sceneOnly_&&scene.nameInput.active){drawPage(nameView(),pageFrame());return;}
        if(!sceneOnly_&&scene.helpInput.active){drawPage(helpView(),pageFrame());return;}
        if(!sceneOnly_&&(s.fieldMenu.active()||s.fieldShopOpen())&&!secondScreenUi()){fieldMenu();return;}
        const auto& transform=layout_.field;
        auto area=transform.logical;
        const bool plain=!s.fieldSceneReleased&&!s.battleOpeningStage&&s.effectPlayer.runtime->active.empty();
#ifdef __3DS__
        if(plain){
            const auto visible=visibleSceneArea(transform);
            if(!visible.empty())area=visible;
        }
#endif
        const bool counter=!sceneOnly_&&std::any_of(s.effectPlayer.runtime->active.begin(),s.effectPlayer.runtime->active.end(),
            [&](int id){return s.effectPlayer.isScreenCounter(id);});
        const FieldRenderArea renderArea{area.x,area.y,area.width,area.height,counter};
        const auto image=display_.presentation.fieldPerspective?renderFieldPerspective(s,constants_,renderArea):renderFieldView(s,constants_,renderArea);
        const auto& pixels=image.pixels;
        canvas_.scene(pixels,transform,pixels.width==area.width&&pixels.height==area.height?area:PixelRect{0,0,pixels.width,pixels.height},plain);
        if(sceneOnly_)return;
        ui(UiFamily::overlay,UiAnchor::topRight);
        if(minimap_&&s.map.optionDc33)
            if(const auto mini=fieldMiniMapOverlay(s,constants_))canvas_.image(*mini,{514,52,mini->width,mini->height});
        if(const auto name=fieldMapNamePresentation(s.work.mapNameEnabled,s.work.mapNameId,[&](int i){
            return i>0&&std::size_t(i)<s.mapNames.size()?s.mapNames[i]:std::string{};})){
            ui(UiFamily::overlay,UiAnchor::top);
            canvas_.panel(band(8,36,UiAnchor::top));canvas_.text(name->text,{10,8,width-20,36},12,ink,18);
        }
        if(counter){ui(UiFamily::overlay,UiAnchor::topLeft);canvas_.panel({8,8,240,56});}
        for(int i=0;i<16;++i){
            const auto& slot=scene.sentences.slots().at(i);
            if(!slot.state)continue;
            const auto& c=slot.command;
            const bool counterText=counter&&c.x==4&&c.y==4&&c.width==128&&c.height==52;
            ui(UiFamily::overlay,counterText?UiAnchor::topLeft:UiAnchor::center);
            const int dx=counterText?12:0,dy=counterText?14:0;
            canvas_.clip({c.x+dx,c.y+dy,c.width,c.height});
            for(const auto& line:scene.sentences.drawLines(i)){
                const int left=line.alignment==0?line.anchorX-180:line.alignment==2?line.anchorX-360:line.anchorX;
                canvas_.text(line.text,{left+dx,line.y+dy,360,22},12,(line.rgb<<8)|255,line.alignment==0?2:line.alignment==2?4:0);
            }
            canvas_.restoreClip();
        }
        for(const auto rgba:fieldFadeLayers(scene.fade,constants_))canvas_.screen(layout_.effects,rgba);
        if(portrait_&&!scene.message.active())bandStatus();
        dialogue();
        if(s.scriptButtonsShown())for(const auto& b:*scene.scriptButtons)if(b){
            ui(UiFamily::overlay,corner({b->x,b->y,b->width,b->height}));
            canvas_.panel({b->x,b->y,b->width,b->height});
            canvas_.text(s.scriptButtonLabel(*b),{b->x,b->y,b->width,b->height},12,ink,18);
        }
        if(vehicleRow_>=0){
            ui();
            std::string name="Vehicle";
            for(const auto& b:*scene.scriptButtons)if(b&&b->select)name=s.scriptButtonLabel(*b);
            listPanel(fieldChoiceBox,{"Interact",name},vehicleRow_,fieldChoicePitch);
        }
    }
    std::string versionLine()const{
        if(!settings_.card)return checkpointRuntime;
        const auto& v=settings_.card->game.version;
        return (v.empty()?"":"Version "+v+"   ")+std::string("FFSeraph ")+checkpointRuntime;
    }
    void drawTitle(){
        const auto frame=pageFrame();
        const auto place=titlePlace(pageStyle(frame.space),frame.space);
        if(intro_->slideAside(!place.below))intro_->pixels();
        const auto& pixels=intro_->pixels();
        canvas_.ui(frame.space,UiAnchor::topLeft);
        canvas_.fill({0,0,frame.space.width+1,frame.space.height+1},intro_->background());
        const auto& at=place.picture;
        const auto box=[&](double x,double y,double w,double h){return Rect{int(std::lround(x)),int(std::lround(y)),int(std::lround(w)),int(std::lround(h))};};
        const auto logo=box(at[0]+(logoInPicture[0]-intro_->shift())*at[2]/640,at[1]+logoInPicture[1]*at[2]/640,
            logoInPicture[2]*at[2]/640,logoInPicture[3]*at[2]/640);
        if(intro_->animated())canvas_.painting(pixels,box(at[0],at[1],at[2],at[3]));
        else if(settings_.card){
            // The page behind it turns from black to white as the menu comes.
            std::uint32_t rgb=255;const double t=intro_->progress();
            for(const int shift:{24,16,8})rgb|=std::uint32_t(std::lround(255+(int((0x20243000U>>shift)&255U)-255)*t))<<shift;
            if(pixels.width>0&&pixels.height>0)canvas_.titlePicture(pixels,logo);
            else canvas_.gameTitle(settings_.card->game.title,settings_.card->author,logo,rgb);
        }else if(pixels.width>0&&pixels.height>0){
            const double q=at[2]/640,factor=std::min(418./pixels.width,272./pixels.height)*q;
            const double w=pixels.width*factor,h=pixels.height*factor;
            canvas_.painting(pixels,box(at[0]+(320-intro_->shift())*q-w/2,at[1]+172*q-h/2,w,h));
        }else canvas_.text("FFSeraph",box(at[0]+(110-intro_->shift())*at[2]/640,at[1]+125*at[2]/640,420*at[2]/640,82*at[2]/640),32,accent,18);
        if(intro_->ready())drawPage(pageView(),frame,PageGround::none);
        else if(intro_->prompt()){
            ui();
            canvas_.text(touchPad_&&!padPrompt_?"Tap to start":prompts("Press {confirm} to start"),{20,316,600,32},16,ink,18);
        }
    }
    void drawFront(){
        if(titleMenu()){drawTitle();return;}
        if(menuPage()){
            const bool over=page_==FrontPage::pause&&story_&&!stopped_;
            if(over)canvas_.screen(layout_.effects,0x00000090);
            drawPage(pageView(),pageFrame(),over?PageGround::window:PageGround::own);
            return;
        }
        canvas_.fill({0,0,width,height},0x101b39ff);
        if(page_==FrontPage::storyInspector||page_==FrontPage::battleInspector){
            const bool inBattle=page_==FrontPage::battleInspector;
            canvas_.panel({0,0,width,height});
            canvas_.text(inBattle?"Battle Inspector":"Story Inspector",{18,9,600,31},19);
            if(!story_)canvas_.text("Open a game to inspect it.",{18,50,600,27});
            else if(inBattle){
                const auto view=inspectDebugBattle(*story_,revealEnemies_,stopped_?notice_:std::string{});
                canvas_.paragraph(view.location+"   "+view.wait,{18,48,602,42},12);
                canvas_.paragraph(view.queue,{18,96,602,40},12,muted);
                for(int i=0;i<std::min(9,int(view.roster.size()));++i)
                    canvas_.text(view.roster[i],{22,140+20*i,596,18},12);
            }else{
                const auto view=inspectDebugStory(*story_,stopped_?notice_:std::string{});
                canvas_.paragraph(view.location+"   "+view.wait,{18,48,602,42},12);
                canvas_.paragraph(view.recent,{18,96,602,40},12,muted);
                for(int i=0;i<std::min(9,int(view.nearby.size()));++i)
                    canvas_.text(debugStoryTriggerLabel(view.nearby[i]),{22,140+20*i,596,18},12);
            }
            const auto hint=inBattle?"{confirm} Toggle enemy details    {cancel} Back":"{cancel} Back";
            canvas_.text(prompts(hint),{18,347,602,26},12,accent,16);
            return;
        }
        if(page_==FrontPage::stopHistory){
            canvas_.panel({0,0,width,height});
            canvas_.text("Stop History",{20,10,600,32},20,ink,16);
            if(stops_.empty())canvas_.text("No automatic stops have been recorded.",{20,59,600,22});
            const int first=std::max(0,cursor_-5);
            for(int i=first;i<std::min(first+6,int(stops_.size()));++i){
                const auto& stop=stops_[i];
                const Rect row{12,49+49*(i-first),616,46};
                if(i==cursor_)canvas_.select(row);
                canvas_.text("#"+std::to_string(stop.sequence)+"   Map "+std::to_string(stop.map)+
                    "   Frame "+std::to_string(stop.frame),{24,row[1]+4,592,19},12,accent);
                canvas_.text(stop.reason,{24,row[1]+24,592,17},12);
            }
            canvas_.text(prompts("{vertical} Select    {confirm} Resume session    {cancel} Back"),{24,350,590,24},12);
            canvas_.text(notice_,{24,373,590,11},10,accent);
            return;
        }
    }
#ifdef SERAPH_ROCKNIX_R36S
    void drawUpdatePrompt(){
        if(!updatePrompt_)return;
        const auto& prompt=*updatePrompt_;
        ui();
        canvas_.panel({56,108,528,168});
        canvas_.text("FFSeraph update",{70,121,500,24},18,accent,18);
        canvas_.text(prompt.error?"The update could not be installed.":prompt.text,
            {70,157,500,25},14,ink,18);
        if(prompt.error)canvas_.text("Details are in rocknix.log.",{70,184,500,22},14,muted,18);
        canvas_.text(prompt.offer?prompts("{confirm} Install update       {cancel} Later"):
            prompts("{confirm} OK"),{70,230,500,24},14,ink,18);
    }
#endif
    void draw(){
        if(keeping_){drawFrame();return;}
        check(SDL_GetRendererOutputSize(renderer_,&region_.width,&region_.height));
        motionNow_=menuClock();canvas_.clock(motionNow_);
        fade_.page(pageKey(),motionNow_,pace(),motionOn(),keptPicture());
        if(story_&&!story_->fieldMenu.active()&&story_->fieldMenuRequested())fade_.wait(motionNow_);
        if(fade_.showsBefore(motionNow_)){
            canvas_.space(0,0,1,{0,0,region_.width,region_.height});
            canvas_.clear();
            check(SDL_RenderCopy(renderer_,before_.get(),nullptr,nullptr));
        }else drawFrame();
        if(const double dark=fade_.dark(motionNow_);dark>0){
            canvas_.hands();
            canvas_.space(0,0,1,{0,0,region_.width,region_.height});
            canvas_.screen({0,0,region_.width,region_.height},std::uint32_t(std::lround(dark*255)));
        }
    }
    void drawFrame(){
        canvas_.clear();
        armCursor();
        check(SDL_GetRendererOutputSize(renderer_,&region_.width,&region_.height));
        if(region_.empty())return;
        drawnBattleActors_.clear();
        // Whether the field could show more map; Screen fit decides if it does.
        const bool expandable=story_&&story_->battleGame.current==3&&
            !story_->battleOpeningStage&&!story_->fieldSceneReleased&&!story_->fieldShopOpen();
        place_.reset();
        layout_=presentationFor(expandable,{},true);
        if(page_==FrontPage::title&&intro_){
            auto& panel=layout_.panel;
            panel.stretchX=panel.stretchY=std::min(panel.stretchX,panel.stretchY);
        }
        ui();
        if(page_==FrontPage::pause&&story_&&!stopped_){
            // The pause menu stands over the game.
            ArtworkFrame artwork(overlay_?&*overlay_:nullptr,activeArtwork());
            if(battle())drawBattle();else drawField();
            canvas_.dropHands();place_.reset();
        }
        if(page_!=FrontPage::game){drawFront();drawArtworkNotice();drawFrameRate();drawTouchPad();return;}
        ArtworkFrame artwork(overlay_?&*overlay_:nullptr,activeArtwork());
        if(battle())drawBattle();else drawField();
        canvas_.ui(pageFrame().space,UiAnchor::topLeft);closeWindow(pauseWindow);
        ui();
        if(paused_){canvas_.panel({242,161,156,54});canvas_.text("Pause",{242,161,156,54},18,ink,18);}
        if(!sceneOnly_&&story_)ui(UiFamily::overlay,UiAnchor::topRight); // Badges: top-right of the picture.
        if(!sceneOnly_&&story_&&fastForward_.active()){
            canvas_.panel({566,4,70,22});canvas_.text(">> "+std::to_string(SceneFastForward::speed)+"x",{566,4,70,22},14,accent,18);
        }else if(!sceneOnly_&&story_&&!paused_&&sceneSkip()&&fastForward_.available(*story_)){
            canvas_.panel({526,4,110,22});canvas_.text("Seen scene  >>",{526,4,110,22},12,muted,18);
        }else if(gameplay_.gameSpeed>1&&!sceneOnly_){ // Speed indicator; never in scene-only captures.
            canvas_.panel({586,4,50,22});canvas_.text(std::to_string(gameplay_.gameSpeed)+"x",{586,4,50,22},14,accent,18);
        }
        ui();
        if(!notice_.empty()){
            const auto now=std::chrono::steady_clock::now();
            if(notice_!=toastShown_){toastShown_=notice_;toastSince_=now;}
            if(settings_.smoke.empty()&&now-toastSince_>std::chrono::milliseconds(2500)){notice_.clear();toastShown_.clear();}
            else{
                ui(UiFamily::overlay,UiAnchor::top);
                canvas_.panel({120,48,400,30});canvas_.text(notice_,{120,48,400,30},12,accent,18);
                ui();
            }
        }
        drawArtworkNotice();drawFrameRate();
        drawTouchPad();
    }
    // B is the shared Cancel/Dash button, as on keyboards and controllers:
    // held in the free field it dashes, elsewhere it cancels.
    Action touchAction(TouchControl c)const{
        if(c==TouchControl::cancel&&dashAvailable()&&page_==FrontPage::game)return Action::dash;
        return touchKey(c);
    }
    static Action touchKey(TouchControl c){
        switch(c){
        case TouchControl::up:return Action::up;case TouchControl::down:return Action::down;
        case TouchControl::left:return Action::left;case TouchControl::right:return Action::right;
        case TouchControl::confirm:return Action::confirm;case TouchControl::cancel:return Action::cancel;
        case TouchControl::menu:return Action::menu;default:return Action::pauseMenu;
        }
    }
    void touchRelease(SDL_FingerID id){
        const auto found=fingers_.find(id);if(found==fingers_.end())return;
        const auto key=touchKey(found->second);
        for(const auto action:{touchAction(found->second),key,key==Action::cancel?Action::dash:key}){
            const auto held=touchHeld_.find(action);
            if(held!=touchHeld_.end()){touchHeld_.erase(held);break;}
        }
        fingers_.erase(found);
    }
    void touch(const SDL_TouchFingerEvent& f,Uint32 type){
        // The Vita's rear touch pad is held during play, and SDL repeats a
        // resting finger's position every frame. Only a new touch on the
        // screen itself shows the on-screen controls again.
        if(SDL_GetTouchDeviceType(f.touchId)!=SDL_TOUCH_DEVICE_DIRECT)return;
        // The New 3DS and the Wii U GamePad have their buttons around the
        // touch screen: a touch there is a click.
        if(consolePlatform()==ConsolePlatform::wiiu||consolePlatform()==ConsolePlatform::nintendo3ds)return;
        if(type==SDL_FINGERDOWN)touchPad_=true;
        if(type==SDL_FINGERUP){touchRelease(f.fingerId);return;}
        if(!touchPad_)return;
        const auto layout=touchPadLayout(region_.width,region_.height,picture());
        auto hit=touchHit(layout,int(f.x*region_.width),int(f.y*region_.height));
        // Menus show the D-pad, A and B; taps elsewhere act as clicks.
        if(page_!=FrontPage::game&&(hit==TouchControl::menu||hit==TouchControl::pause))hit=TouchControl::none;
        const auto known=fingers_.find(f.fingerId);
        if(type==SDL_FINGERMOTION){
            // Sliding on the D-pad changes direction; leaving a control releases it.
            if(known==fingers_.end()||known->second==hit)return;
            if(!touchDirection(known->second)||!touchDirection(hit)){touchRelease(f.fingerId);return;}
            touchRelease(f.fingerId);
        }
        if(hit==TouchControl::none)return;
        fingers_[f.fingerId]=hit;
        const auto action=touchAction(hit);
        touchHeld_.insert(action);
        input(action);
    }
    // The game picture as drawn: the framed battle or field, the whole
    // viewport for an expanded field, or the 640x384 menu block.
    PixelRect picture()const{
        if(page_==FrontPage::game&&story_)return battle()?layout_.battle.clip:layout_.field.clip;
        const auto& u=layout_.panel;
        return {int(std::lround(u.originX+(u.width-presentationNativeWidth)/2*u.scale)),
            int(std::lround(u.originY+(u.height-presentationNativeHeight)/2*u.scale)),
            int(std::lround(presentationNativeWidth*u.scale)),int(std::lround(presentationNativeHeight*u.scale))};
    }
    void drawTouchPad(){
        if(!touchPad_||sceneOnly_||region_.empty())return;
        const auto l=touchPadLayout(region_.width,region_.height,picture());
        const bool game=page_==FrontPage::game;
        canvas_.space(0,0,1,{0,0,region_.width,region_.height});
        const auto held=[&](TouchControl c){
            return std::any_of(fingers_.begin(),fingers_.end(),[&](const auto& f){return f.second==c;});
        };
        constexpr std::uint32_t idle=0xffffff38,lit=0xffe8a970;
        const int c=l.cell,x=l.dpad.x,y=l.dpad.y;
        canvas_.fill({x+c,y,c,3*c},idle);canvas_.fill({x,y+c,c,c},idle);canvas_.fill({x+2*c,y+c,c,c},idle);
        if(held(TouchControl::up))canvas_.fill({x+c,y,c,c},lit);
        if(held(TouchControl::down))canvas_.fill({x+c,y+2*c,c,c},lit);
        if(held(TouchControl::left))canvas_.fill({x,y+c,c,c},lit);
        if(held(TouchControl::right))canvas_.fill({x+2*c,y+c,c,c},lit);
        const int label=std::max(12,c/2/12*12);
        const auto button=[&](const PixelRect& r,TouchControl control,const char* text){
            canvas_.fill({r.x,r.y,r.width,r.height},held(control)?lit:idle);
            int size=label;while(size>12&&canvas_.measure(text,size)>r.width-4)size-=12; // a wide font
            canvas_.text(text,{r.x,r.y,r.width,r.height},size,0xffffffd0,2|16);
        };
        button(l.confirm,TouchControl::confirm,"A");
        button(l.cancel,TouchControl::cancel,"B");
        if(game){
            button(l.menu,TouchControl::menu,"Menu");
            button(l.pause,TouchControl::pause,"II");
        }
        ui();
    }
    // A device package (game_data_package.h): check the copy before play.
    // force measures again even when an earlier check was recorded.
    std::optional<GameDataCheck> dataCheck_;
    long long dataCheckMs_=0;
    void checkGameData(bool force){
        const auto started=std::chrono::steady_clock::now();
        auto shown=started-std::chrono::seconds(1);
        int percent=-1;
        const auto screen=[&](std::size_t done,std::size_t total){
            // Redraw when the number changes, at most a few times a second.
            const int now=total?int(done*100/total):100;
            const auto clock=std::chrono::steady_clock::now();
            if(now==percent||(now<100&&clock-shown<std::chrono::milliseconds(150)))return;
            percent=now;shown=clock;
            SDL_PumpEvents();
            int w=0,h=0;
            check(SDL_GetRendererOutputSize(renderer_,&w,&h));
            const double scale=std::min(w/double(width),h/double(height));
            canvas_.space((w-width*scale)/2,(h-height*scale)/2,scale,{0,0,w,h});
            canvas_.clear();
            canvas_.panel({56,140,528,104});
            canvas_.text(percent<0||(done==0&&total<=1)?"Checking game data":
                "Checking game data  "+std::to_string(now)+"%",{72,146,496,92},16,ink,18);
#ifdef __WIIU__
            showBothScreens();
#else
            SDL_RenderPresent(renderer_);
#endif
        };
        GameDataCheckOptions options;
        options.record=settings_.saveDir.parent_path()/"game-data-check.txt";
        if(force){std::error_code ignored;fs::remove(options.record,ignored);}
        if(consoleFullscreen||force){
            std::cerr<<"Checking game data export\n";
            screen(0,1);
            options.progress=screen;
        }
        const auto check=verifyGameDataPackage(settings_.root.parent_path(),options);
        dataCheck_=check;dataCheckMs_=millisecondsSince(started);
        if(consoleFullscreen)std::cerr<<"Game data check: "<<(check.ok?"OK":"Failed")
            <<(check.remembered?" (checked before)":"")<<" in "<<std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now()-started).count()<<" ms\n";
        for(const auto& problem:check.problems)std::cerr<<"Game data: "<<problem<<'\n';
        if(check.ok){
            // The export measured both identities of this data and the
            // check confirmed the copy, so saves and recovery copies use the
            // manifest instead of reading every file again. The artwork
            // fingerprint, information only, is not measured here (0).
            if(settings_.root.filename()=="game"){
                identity_.emplace(check.manifest.replay,check.manifest.content);
                if(settings_.card)identity_->game=settings_.card->game;
                assets_=0;
            }
            packageProblem_.clear();
        }else packageProblem_=check.problems.front()+(check.problems.size()>1?
            " ("+std::to_string(check.problems.size())+" problems; see the log)":"");
        for(const auto& problem:check.mobileProblems)std::cerr<<"Mobile assets: "<<problem<<'\n';
        if(check.ok&&settings_.overlay.empty()&&!check.manifest.mobile.empty()&&!overlay_){
            if(check.mobileOk)openMobileAssets(settings_.root.parent_path()/"mobile");
            else artworkError_="Mobile assets are incomplete; copy the mobile folder again.";
        }
    }
    std::vector<std::string> gameDataRows()const{
        std::vector<std::string> rows;
        const bool package=fs::exists(settings_.root.parent_path()/gameDataManifestName);
        const auto mib=[](std::uint64_t bytes){return std::to_string((bytes+(1u<<19))>>20)+" MiB";};
        if(package&&dataCheck_){
            const auto& c=*dataCheck_;
            rows.push_back("Game data    "+std::string(c.ok?"OK":"Problem: "+packageProblem_));
            rows.push_back("Last check    "+(c.remembered?std::string("checked before, sizes only"):
                "read every file, "+std::to_string(dataCheckMs_)+" ms"));
            std::uint64_t bytes=0;for(const auto& f:c.manifest.files)bytes+=f.size;
            rows.push_back("Files    "+std::to_string(c.manifest.files.size())+", "+mib(bytes));
            char id[17];std::snprintf(id,sizeof id,"%016llx",static_cast<unsigned long long>(c.manifest.content));
            rows.push_back("Content identity    "+std::string(id));
            rows.push_back("Exported by    FFSeraph "+(c.manifest.runtime.empty()?std::string("?"):c.manifest.runtime));
        }else{
            rows.push_back("Game data    "+settings_.root.filename().string());
            rows.push_back("Last check    by the launcher");
        }
        if(mobileAvailable()){
            unsigned kinds=0;for(unsigned bits=overlay_->categories();bits;bits&=bits-1)++kinds;
            rows.push_back("Mobile assets    "+std::to_string(overlay_->size())+" textures, "+std::to_string(kinds)+" of "+
                std::to_string(mobileCategoryCount)+" kinds");
            rows.push_back("Mobile in memory    "+mib(overlay_->decodedBytes()));
        }else rows.push_back("Mobile assets    "+(artworkError_.empty()?std::string("not found"):artworkError_));
        rows.push_back("Recheck now");rows.push_back("Back");
        return rows;
    }
    // Options > Graphics > Frame rate: the last half second, top right.
    std::string frameRateText_;
public:
    void attachSecondScreen(SDL_Window* window,SDL_Renderer* renderer,const fs::path& font){
        second_.emplace(SecondScreen{nullptr,window,renderer,Canvas(renderer,font),SDL_GetWindowID(window),{}});
        findFonts(second_->canvas);second_->canvas.useFace(graphics_.font);
    }
private:
    // The status page: location, gil and play time, the party, and the area
    // map; in battle the party's battle windows. It is drawn on the screen
    // without the game, a few times a second or when its text changes.
    void drawSecondScreen(){
        if(!second_)return;
        const auto page=secondPage();
        if(page!=SecondPage::status){
            wakeSecond();
            const auto now=std::chrono::steady_clock::now();
            // Redrawn after input at once, otherwise ten times a second for
            // the gauges and cursor; the 3DS draws without a GPU.
            if(inputSerial_==secondSerial_&&now-secondAt_<std::chrono::milliseconds(100))return;
            secondSerial_=inputSerial_;secondAt_=now;
            exchangeScreens();
            const auto keepRegion=region_;const auto keepLayout=layout_;const auto keepBand=band_;const auto keepPlace=place_;
            const bool keepPortrait=portrait_;
            try{
                check(SDL_GetRendererOutputSize(renderer_,&region_.width,&region_.height));region_.x=region_.y=0;
                layout_=presentationFor(false);place_.reset();hudOverlay_.reset();
                drawingSecond_=true;
                canvas_.space(0,0,1,{0,0,region_.width,region_.height});
                canvas_.clear();
                armCursor();
                canvas_.fill({0,0,region_.width,region_.height},0x0c183aff);
                if(page==SecondPage::fieldMenu)fieldMenu();
                else{
                    // The portrait band's layouts: party and enemy windows
                    // across the top, commands under them, all at whole scale.
                    portrait_=true;secondListPlace_.reset();
                    band_=fixedUiSpace({0,0,region_.width,region_.height},std::max(1,std::min(region_.width/320,region_.height/240)));
                    battleWindows();
                }
                place_.reset();hudOverlay_.reset();
                presentScreen();
                secondRegion_=region_;secondLayout_=layout_;
            }catch(const std::exception& e){std::cerr<<"Second screen: "<<e.what()<<'\n';}
            drawingSecond_=false;
            region_=keepRegion;layout_=keepLayout;band_=keepBand;place_=keepPlace;portrait_=keepPortrait;
            exchangeScreens();
            statusShown_.clear();
            return;
        }
        drawStatusScreen();
    }
    // Any input wakes the second screen; the status page sleeps after a
    // minute without it when the player allows.
    // Pointer input on the second screen, in its own layout. A vertical drag
    // scrolls the list under it a row per 24 pixels and is not a tap.
    std::optional<int> secondDragY_;bool secondDragged_=false;
    void secondPointer(const SDL_Event& e){
        if(secondPage()==SecondPage::status||secondRegion_.empty())return;
        SDL_Event event=e;
        if(e.type==SDL_MOUSEBUTTONDOWN&&e.button.button==SDL_BUTTON_LEFT){secondDragY_=e.button.y;secondDragged_=false;}
        if(e.type==SDL_MOUSEMOTION&&secondDragY_&&!grab_&&(e.motion.state&SDL_BUTTON_LMASK)){
            const int rows=(e.motion.y-*secondDragY_)/24;
            if(!rows)return;
            secondDragged_=true;*secondDragY_+=rows*24;
            event={};event.type=SDL_MOUSEWHEEL;event.wheel.y=rows;event.wheel.direction=SDL_MOUSEWHEEL_NORMAL;
        }
        if(e.type==SDL_MOUSEBUTTONUP){
            const bool dragged=secondDragged_;secondDragY_.reset();secondDragged_=false;
            if(dragged){pressedRow_.reset();pressedGame_=false;return;}
        }
        exchangeScreens();
        const auto keepRegion=region_;const auto keepLayout=layout_;const bool keepPortrait=portrait_;
        const auto keepBand=band_;
        region_=secondRegion_;layout_=secondLayout_;portrait_=secondPage()==SecondPage::battle;drawingSecond_=true;
        if(portrait_)band_=fixedUiSpace({0,0,region_.width,region_.height},std::max(1,std::min(region_.width/320,region_.height/240)));
        pointerEnabled_=true;ignoreClick_=false;
        try{pointer(event);}
        catch(const std::exception& error){if(page_==FrontPage::game&&story_)stop(error);else notice_=error.what();}
        drawingSecond_=false;
        region_=keepRegion;layout_=keepLayout;portrait_=keepPortrait;band_=keepBand;
        exchangeScreens();
    }
public:
#ifdef __ANDROID__
    // The Android second display: (re)built when its surface changes; its
    // touches become mouse events from that screen.
    static constexpr Uint32 androidSecondId=0xfffffff0U;
    void pollAndroidSecond(){
        namespace a=seraph::android;
        if(const auto change=a::takeSecondSurfaceChange()){
            const auto font=canvas_.fontFile();
            second_.reset();statusShown_.clear();secondAsleep_=false;secondRegion_={};
            if(change->width>0&&change->height>0){
                auto* surface=SDL_CreateRGBSurfaceWithFormat(0,change->width,change->height,32,SDL_PIXELFORMAT_RGBA32);
                auto* renderer=surface?SDL_CreateSoftwareRenderer(surface):nullptr;
                if(renderer){
                    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
                    std::shared_ptr<void> owner(surface,[renderer](void* p){SDL_DestroyRenderer(renderer);SDL_FreeSurface(static_cast<SDL_Surface*>(p));});
                    second_.emplace(SecondScreen{owner,nullptr,renderer,Canvas(renderer,font),androidSecondId,
                        [surface]{a::postSecondSurface(surface->pixels,surface->pitch,surface->w,surface->h);}});
                    findFonts(second_->canvas);second_->canvas.useFace(graphics_.font);
                    std::cerr<<"Second display: "<<change->width<<"x"<<change->height<<'\n';
                }else{
                    if(surface)SDL_FreeSurface(surface);
                    std::cerr<<"Second display unavailable: "<<SDL_GetError()<<'\n';
                }
            }else std::cerr<<"Second display removed\n";
        }
        for(const auto& t:a::takeSecondTouches()){
            if(!second_)break;
            SDL_Event e{};
            if(t.action==2){e.type=SDL_MOUSEMOTION;e.motion.windowID=androidSecondId;e.motion.which=SDL_TOUCH_MOUSEID;
                e.motion.x=int(t.x);e.motion.y=int(t.y);e.motion.state=SDL_BUTTON_LMASK;}
            else{e.type=t.action==0?SDL_MOUSEBUTTONDOWN:SDL_MOUSEBUTTONUP;e.button.windowID=androidSecondId;e.button.which=SDL_TOUCH_MOUSEID;
                e.button.button=SDL_BUTTON_LEFT;e.button.x=int(t.x);e.button.y=int(t.y);}
            event(e);
        }
    }
#endif
    void wakeSecond(){
        if(!secondAsleep_)return;
        secondAsleep_=false;statusShown_.clear();
#ifdef __3DS__
        bottomBacklight(true);
#endif
    }
private:
    void noteInput(){
        ++inputSerial_;lastInput_=std::chrono::steady_clock::now();
        if(second_)wakeSecond();
    }
    void drawStatusScreen(){
        if(!second_)return;
        if(graphics_.secondSleep&&graphics_.statusScreen&&!secondAsleep_&&
           std::chrono::steady_clock::now()-lastInput_>std::chrono::minutes(1)){
            // Black first (and the 3DS backlight off), then nothing until input.
            secondAsleep_=true;
            const bool onSecond=!screensSwapped();
            if(onSecond)exchangeScreens();
            canvas_.space(0,0,1,{0,0,1,1});canvas_.clear();presentScreen();
            if(onSecond)exchangeScreens();
#ifdef __3DS__
            if(onSecond)bottomBacklight(false);
#endif
            return;
        }
        if(secondAsleep_)return;
        const bool onSecond=!screensSwapped();
        if(onSecond)exchangeScreens();
        try{statusPage();}catch(const std::exception& e){std::cerr<<"Status screen: "<<e.what()<<'\n';statusShown_="error";}
        if(onSecond)exchangeScreens();
    }
    void statusPage(){
        const auto now=std::chrono::steady_clock::now();
        // Looked at four times a second; the 3DS draws without a GPU.
        if(!statusShown_.empty()&&now-statusChecked_<std::chrono::milliseconds(250))return;
        statusChecked_=now;
        const bool fighting=story_&&page_==FrontPage::game&&battle()&&battlePartyHudVisible(story_->battle);
        std::vector<std::string> lines;     // location, money and time, then a line per member
        std::vector<std::uint32_t> colors;
        std::optional<ImagePixels> mini;
        if(!graphics_.statusScreen)lines.push_back("");
        // The prologue comes before any map: no party or money to show yet.
        else if(!story_||(story_->mapId==0&&!battle()))lines={settings_.card?settings_.card->game.title:"FFSeraph "+std::string(checkpointRuntime)};
        else{
            const auto& s=*story_;
            try{
                if(!saveLocations_)saveLocations_.emplace(settings_.root);
                std::optional<int> named;if(s.work.mapNameId)named=s.work.mapNameId;
                lines.push_back(saveLocations_->name(s.mapId,named,*s.banks.story));
            }catch(const std::exception&){lines.push_back("");}
            const auto minutes=std::min(5999U,s.frame/(30*60));
            const auto time=std::to_string(minutes/60)+":"+(minutes%60<10?"0":"")+std::to_string(minutes%60);
            const auto& money=s.scene.money;
            lines.push_back((money?"Gil "+std::to_string(money->wallets.at(money->side)):std::string())+"|Time "+time);
            colors={accent,ink};
            if(!fighting)try{
                if(!fileArt_)fileArt_.emplace(settings_.root);
                auto& art=*fileArt_;
                const auto& party=s.partyGroups();
                for(int i=0;i<5;++i){
                    const int id=party.groups.at(party.active).at(std::size_t(i));
                    if(id<0)continue;
                    const auto image=s.battlePersistent.members.at(std::size_t(id)).view();
                    const auto member=[&](int kind){return fieldMenuMemberText(image,art.tables,kind,art.jobs,[&](int m){return art.messages.at(m);});};
                    const auto st=image.u32(0x120);
                    const char* status=st&0x80?"KO":st&0x40?"Stone":st&0x20?"Toad":st&0x10?"Mini":st&8?"Silence":st&4?"Zombie":st&2?"Blind":st&1?"Poison":"";
                    lines.push_back(s.names.members.at(id)+"|"+status+"|HP "+member(4)+"/"+member(5)+"   MP "+member(6)+"/"+member(7));
                    colors.push_back(st&0xc0?0xff6868ffU:ink);
                }
            }catch(const std::exception&){}
            if(!fighting&&s.map.optionDc33)mini=fieldMiniMapOverlay(s,constants_);
        }
        std::string shown;
        for(const auto& line:lines)shown+=line+"\n";
        if(mini)shown+="map "+std::to_string(mini->width)+"x"+std::to_string(mini->height)+" "+
            std::to_string(std::hash<std::string_view>{}(std::string_view(reinterpret_cast<const char*>(mini->rgba.data()),mini->rgba.size())));
        // Battle windows animate; elsewhere only a change is drawn.
        if(!fighting&&shown==statusShown_&&now-statusAt_<std::chrono::seconds(5))return;
        statusShown_=shown;statusAt_=now;
        const auto keepRegion=region_;const auto keepLayout=layout_;const auto keepBand=band_;const auto keepPlace=place_;
        check(SDL_GetRendererOutputSize(renderer_,&region_.width,&region_.height));region_.x=region_.y=0;
        // One UI pixel per screen pixel on handheld screens, whole steps on larger windows.
        const int scale=std::max(1,std::min(region_.width/400,region_.height/240));
        band_=fixedUiSpace({0,0,region_.width,region_.height},scale);
        canvas_.space(band_.originX,band_.originY,band_.scale,band_.clip);
        canvas_.clear();
        if(graphics_.statusScreen){
            const int w=band_.width,h=band_.height;
            canvas_.fill({0,0,w,h},0x101b39ff);
            const int top=lines.size()>1?46:28;
            canvas_.panel({4,4,w-8,top-4});
            canvas_.text(lines[0],{12,6,w-24,20},12,lines.size()>1?accent:ink,lines.size()>1?0:18);
            if(lines.size()>1){
                const auto split=lines[1].find('|');
                canvas_.text(lines[1].substr(0,split),{12,24,w/2,20},12,ink);
                canvas_.text(lines[1].substr(split+1),{w/2,24,w/2-12,20},12,ink,4);
            }
            if(fighting){
                auto& s=*story_;
                if(!hud_)hud_=prepareBattleHudAssets(settings_.root);
                const bool targets=s.battle.view().u8(0x7c4c)!=0;
                auto party=battlePartyHud(s.battle,5,hud_->animation,targets,
                    [&](int id){return s.names.members.at(id);},[&](int id){return s.battleSystemMessage(id);},s.battleControls.language,true);
                const int below=placeHud(party,4,top+4,w-8);
                if(below+40<h)placeHud(battleEnemyHud(s.battle,[&](int id){return s.battleControls.enemies.at(id);}),4,below+4,w-8);
            }else if(lines.size()>2){
                const int mapWidth=mini?std::min(mini->width,w/2):0;
                const int rows=int(lines.size())-2,listWidth=w-8-(mini?mapWidth+6:0);
                const int pitch=std::min(38,(h-top-8)/std::max(1,rows));
                canvas_.panel({4,top+2,listWidth,rows*pitch+8});
                for(int i=0;i<rows;++i){
                    const auto& line=lines[std::size_t(i)+2];
                    const auto a=line.find('|'),b=line.find('|',a+1);
                    const int y=top+6+i*pitch;
                    canvas_.text(line.substr(0,a),{12,y,listWidth-16,18},12,ink);
                    canvas_.text(line.substr(a+1,b-a-1),{12,y,listWidth-16,18},12,0xffcc88ffU,4);
                    canvas_.text(line.substr(b+1),{12,y+16,listWidth-16,18},12,colors[std::size_t(i)+2]);
                }
                if(mini)canvas_.image(*mini,{w-4-mapWidth,top+2,mapWidth,mini->height*mapWidth/std::max(1,mini->width)});
            }
        }
        presentScreen();
        region_=keepRegion;layout_=keepLayout;band_=keepBand;place_=keepPlace;
    }
    void drawFrameRate(){
        if(!graphics_.overlay||frameRateText_.empty()||sceneOnly_)return;
        const int width=graphics_.overlay==1?76:300;
        canvas_.panel({632-width,4,width,22});canvas_.text(frameRateText_,{640-width,4,width-14,22},12,ink,16);
    }
    void drawArtworkNotice(){
        if(artworkNotice_.empty()||sceneOnly_||std::chrono::steady_clock::now()>=artworkNoticeUntil_)return;
        canvas_.panel({8,4,360,22});canvas_.text(artworkNotice_,{16,4,344,22},12,ink,16);
    }
public:
    Desktop(Options options,SDL_Window* window,SDL_Renderer* renderer,const fs::path& font)
        :settings_(std::move(options)),window_(window),renderer_(renderer),canvas_(renderer,font),
         constants_(Bytes::load(settings_.root/"field_constant.dat")){
        const auto preferences=loadAudioPreferences(desktopPreferenceSource(
            settingsHome()/"audio-options.txt","opening-audio.cfg"));
        volume_=preferences.volume;muted_=preferences.muted;soundtrack_=preferences.soundtrack;
        gameplay_=loadGameplayPreferences(desktopPreferenceSource(gameplayFile(),"gameplay.cfg"));
        if(fs::exists(settings_.root.parent_path()/gameDataManifestName))checkGameData(false);
        // The launcher passes its imported textures; a desktop folder can
        // also keep them in mobile/ beside the game data.
        if(!overlay_&&artworkError_.empty()){
            if(!settings_.overlay.empty())openMobileAssets(settings_.overlay);
            else if(!fs::exists(settings_.root.parent_path()/gameDataManifestName)&&
                    fs::is_directory(settings_.root.parent_path()/"mobile"))openMobileAssets(settings_.root.parent_path()/"mobile");
        }
        graphics_=loadGraphicsPreferences(graphicsFile());
        findFonts();
        if(graphics_.font>=int(canvas_.faceNames().size()))graphics_.font=0; // the player's own font is gone
        if(settings_.shotLook>=0)graphics_.look=settings_.shotLook;
        if(settings_.shotFont>=0)graphics_.font=settings_.shotFont;
        applyLook();
        // The launcher's "Start with every Mobile category on" (this run only).
        if(settings_.mobileArt){graphics_.mobile=true;graphics_.categories=allMobileCategories;}
        fastForward_.file=(settings_.smoke.empty()?settings_.saveDir.parent_path():settings_.smoke)/"seen-text.txt";
        if(!fastForward_.load())notice_="Seen-scene records could not be read; starting fresh.";
        controls_.file=settingsHome()/"controls.cfg";
        windowColors.file=settingsHome()/"window-colors.cfg";
        if(settings_.smoke.empty()&&settings_.matrix.empty()&&settings_.shots.empty()){
            const auto controlsRead=controls_.load(),colorsRead=windowColors.load();
            if(!controlsRead||!colorsRead)notice_="A desktop preference file could not be read.";
            else if(controls_.migrated&&!controls_.save())notice_="Updated controller bindings could not be saved.";
            // Player defaults (docs/PRESENTATION_DEFAULTS.md): expanded field,
            // no debug chrome, and borderless fullscreen on the first launch.
            display_.expanded=consolePlatform()!=ConsolePlatform::nintendo3ds;
            display_.debug=false;display_.fullscreen=true;
            std::ifstream in(settingsHome()/"preview-display.cfg",std::ios::binary);
            if(!in)applyFullscreen();
            if(in){
                const std::string text((std::istreambuf_iterator<char>(in)),{});
                if(text.size()<=65536)display_=parseDisplayFile(text);
                auto& p=display_.presentation;
                if(consoleFullscreen)display_.fullscreen=true;
                else if(p.windowWidth&&p.windowHeight)SDL_SetWindowSize(window_,p.windowWidth,p.windowHeight);
                if(display_.fullscreen)applyFullscreen();
            }
            applyScreenFitOption();
        }else{
            controls_.file=settings_.smoke/"controls.cfg";
            windowColors.file=settings_.smoke/"window-colors.cfg";
        }
        listBindings();
        for(int i=0;i<SDL_NumJoysticks();++i)connect(i);
#ifdef SERAPH_ROCKNIX_R36S
        padPrompt_=controls_.controller&&!controllers_.empty();
#else
        if(consoleFullscreen)padPrompt_=controls_.controller&&!controllers_.empty();
#endif
        touchPad_=settings_.touchPad;
#ifdef __ANDROID__
        bool controller=false;
        for(int i=0;i<SDL_NumJoysticks();++i)controller=controller||SDL_IsGameController(i);
        if(SDL_GetNumTouchDevices()>0&&!controller)touchPad_=true;
#endif
    }
    int run(){
        if(!settings_.matrix.empty())return presentationMatrix();
        if(!settings_.shots.empty())return deviceShots();
        if(settings_.smoke.empty()||!settings_.load.empty()){
            StoryCaptureConfig config;
            config.directory=reports();config.assets=settings_.root;config.layout=storyFixedWidth10Layout;
            config.portable=true;config.nativeRecovery=true;
            if(!settings_.smoke.empty())config.interval=1;
            if(identity_&&assets_){
                config.knownAssets=*assets_;
                config.knownReplay=identity_->replayFingerprint();
                config.knownContent=identity_->content;
            }
            try{capture_=std::make_unique<StoryCapture>(std::move(config));}
            catch(const std::exception& e){std::cerr<<"Automatic recovery unavailable. "<<e.what()<<'\n';}
        }
        if(!settings_.smoke.empty())return smoke();
#ifdef CONSOLE_UPDATES
        updates_.start(platformDataFolder(),console_update::device("FFSeraph"),UPDATE_VERSION);
#endif
#ifdef SERAPH_ROCKNIX_R36S
        updater_=PlayerUpdate(true);
#else
        PlayerUpdate updater(true);
#endif
        if(!settings_.load.empty())load(settings_.load);
        else if(gameplay_.resumeOnLaunch)resumeLatest();
        if(!story_&&!intro_)open(FrontPage::title);
        using Clock=std::chrono::steady_clock;
        constexpr auto tickLength=std::chrono::nanoseconds(1000000000/30);
        auto next=Clock::now(),shown=next;
        const auto* profileSetting=SDL_getenv("FFSERAPH_PROFILE");
        const bool profile=profileSetting?std::string_view(profileSetting)=="1":pacedDevice;
        auto profileStart=next;
        unsigned frames=0,updates=0,late=0;
        double tickMs=0,drawMs=0,presentMs=0,peakMs=0;
        auto overlayStart=next;unsigned overlayFrames=0;double overlayTick=0,overlayDraw=0,overlayPresent=0;
        const auto millis=[](Clock::duration elapsed){return std::chrono::duration<double,std::milli>(elapsed).count();};
        const auto report=[&](Clock::time_point end){
            if(!frames)return;
            std::ostringstream line;
            const auto elapsed=std::max(1.0,millis(end-profileStart));
            line<<std::fixed<<std::setprecision(1)<<"Frame timing: frames="<<frames
                <<" fps="<<(1000.0*frames/elapsed)<<" updates_hz="<<(1000.0*updates/elapsed)
                <<" tick_ms="<<tickMs/frames<<" draw_audio_ms="<<drawMs/frames
                <<" present_ms="<<presentMs/frames<<" peak_work_ms="<<peakMs<<" over_budget="<<late
                <<" view="<<(page_!=FrontPage::game?"title":battle()?"battle":"field");
            std::cerr<<line.str()<<'\n';
            profileStart=end;frames=updates=late=0;tickMs=drawMs=presentMs=peakMs=0;
        };
        auto logKept=next;
        while(live_){
            if(Clock::now()-logKept>=std::chrono::seconds(2)){logKept=Clock::now();keepDeviceLog();}
            const auto wait=std::chrono::duration_cast<std::chrono::milliseconds>(next-Clock::now());
            SDL_Event e;
            if(SDL_WaitEventTimeout(&e,int(std::clamp<std::int64_t>(wait.count(),0,!pacedDevice&&!second_&&motionRunning()?8:34)))){
                event(e);while(SDL_PollEvent(&e))event(e);
            }
            if(!live_)break;
#ifdef __ANDROID__
            pollAndroidSecond();
#endif
            bool simulate=true;
#ifdef CONSOLE_UPDATES
            updates_.poll(page_==FrontPage::title||(intro_&&intro_->waitingForStart()));
            simulate=!updates_.visible();
#endif
#ifdef SERAPH_ROCKNIX_R36S
            if(!updatePrompt_&&!capturingBinding_&&!nameEditing_){
                updatePrompt_=updater_.nextPrompt();
                if(updatePrompt_&&updatePrompt_->error)std::cerr<<"Update: "<<updatePrompt_->text<<'\n';
            }
            simulate=!updatePrompt_;
#else
            updater.poll(window_);
#endif
            const auto start=Clock::now();
            if(start<next){
                // Menu motion and a rolling list are drawn 60 times a second
                // between two steps of the game, where the device keeps up.
                if(!pacedDevice&&!second_&&motionRunning()&&start-shown>=std::chrono::milliseconds(14)&&next-start>std::chrono::milliseconds(4)){
                    shown=start;rollStep();
                    try{draw();presentScreen();}catch(const std::exception& e){if(!story_||stopped_)throw;stop(e,StoryStopKind::display);}
                }
                continue;
            }
            shown=start;
            int due=1;
            // Drop old drawing deadlines before dropping simulation time.
            // Limit catch-up so an I/O stall cannot monopolize input polling.
            if(pacedDevice&&story_&&page_==FrontPage::game&&!paused_&&!stopped_)
                due=1+int(std::min<std::int64_t>(3,(start-next)/tickLength));
            if(start-next>4*tickLength)next=start-(due-1)*tickLength;
            next+=due*tickLength;
            // Game speed: extra simulation steps, each with its own recorded input.
            for(int step=0;simulate&&step<due*(fastForward_.active()?std::max(SceneFastForward::speed,gameplay_.gameSpeed):gameplay_.gameSpeed);++step){
                tick();
                if(profile)++updates;
                if(!story_||page_!=FrontPage::game||paused_||stopped_)break;
            }
            const bool editing=story_&&page_==FrontPage::game&&story_->scene.nameInput.active;
            if(editing!=nameEditing_){
                nameEditing_=editing;
                const bool system=systemKeyboard();
                if(editing)nameScreen_.reset(system);
                // A computer types straight into the name; phones and
                // consoles open their keyboard from the Keyboard entry.
                if(editing&&!system)SDL_StartTextInput();else SDL_StopTextInput();
            }
            const bool measure=profile||graphics_.overlay;
            const auto beforeDraw=measure?Clock::now():start;
            try{
                if(titleAudio_)titleAudio_->pump();
                if(audio_&&!intro_)audio_->pump(story_?&story_->scene:nullptr);
                if(gameOnSecondScreen())exchangeScreens();
                draw();
#ifdef CONSOLE_UPDATES
                if(updates_.visible()){
                    ui();
                    canvas_.panel({48,96,544,192});
                    canvas_.text(updates_.heading(),{68,113,504,28},18,accent,18);
                    canvas_.text(updates_.detail(),{68,158,504,26},16,ink,18);
                    canvas_.text(updates_.hint(),{68,200,504,26},14,ink,18);
                    canvas_.text(prompts("{confirm} OK    {cancel} Back"),{68,242,504,24},14,muted,18);
                }
#endif
#ifdef SERAPH_ROCKNIX_R36S
                drawUpdatePrompt();
#endif
            }
            catch(const std::exception& e){if(!story_||stopped_)throw;stop(e,StoryStopKind::display);draw();}
            const auto beforePresent=measure?Clock::now():start;
            presentScreen();
            if(swapped_)exchangeScreens();
            if(!gamePadMirrors())drawSecondScreen();
#ifdef __WIIU__
            showBothScreens();
#endif
            if(consoleFullscreen&&!firstFrameLogged_){
                firstFrameLogged_=true;
                std::cerr<<"First frame "<<millisecondsSince(processStart)<<" ms after start\n";
            }
            if(graphics_.overlay){
                const auto end=Clock::now();
                ++overlayFrames;overlayTick+=millis(beforeDraw-start);overlayDraw+=millis(beforePresent-beforeDraw);
                overlayPresent+=millis(end-beforePresent);
                if(end-overlayStart>=std::chrono::milliseconds(500)){
                    std::ostringstream text;text<<std::fixed<<std::setprecision(0)<<1000.0*overlayFrames/millis(end-overlayStart)<<" FPS";
                    if(graphics_.overlay==2)text<<std::setprecision(1)<<"  game "<<overlayTick/overlayFrames<<"  draw "
                        <<overlayDraw/overlayFrames<<"  show "<<overlayPresent/overlayFrames<<" ms";
                    frameRateText_=text.str();
                    overlayStart=end;overlayFrames=0;overlayTick=overlayDraw=overlayPresent=0;
                }
            }else if(!frameRateText_.empty())frameRateText_.clear();
            if(profile){
                const auto end=Clock::now();
                tickMs+=millis(beforeDraw-start);
                drawMs+=millis(beforePresent-beforeDraw);
                presentMs+=millis(end-beforePresent);
                peakMs=std::max(peakMs,millis(end-start));
                ++frames;
                late+=end-start>tickLength;
                if(frames==120)report(end);
            }
        }
        if(profile)report(Clock::now());
        flushSeen();
        return 0;
    }
    int smoke();
    int presentationMatrix();
    int deviceShots();
    int film();
    static SDL_Keycode shotKey(const std::string& name){
        constexpr std::pair<const char*,SDL_Keycode> names[]{{"up",SDLK_UP},{"down",SDLK_DOWN},{"left",SDLK_LEFT},{"right",SDLK_RIGHT},
            {"confirm",SDLK_RETURN},{"cancel",SDLK_BACKSPACE},{"menu",SDLK_ESCAPE},{"map",SDLK_m},{"previous",SDLK_q},{"next",SDLK_e},
            {"pause",SDLK_p}};
        for(const auto& [label,code]:names)if(name==label)return code;
        return 0;
    }
    // A shop of the game's own items for the self-test and pictures: the real
    // offers come with the story's events.
    void standInShop(const std::string& name){
        FieldShopDefinition offers;offers.magic=name=="shop-magic";
        auto& game=story_->battlePersistent;
        const auto texts=battleLocalizedSection(*Bytes::shared(settings_.root/"system_message.msd"),0x1c,2,1);
        const auto named=[&](int id){return std::size_t(id)<texts.size()&&!texts[std::size_t(id)][0].empty();};
        if(offers.magic){for(const auto& [id,spell]:game.magic)if(id>0&&id<120&&spell.view().i32(0x14)>0&&offers.ids.size()<14)offers.ids.push_back(id);}
        else for(const auto& [id,item]:game.items){
            const auto type=item.view().u8(0x10);
            if(id>0&&id<600&&named(id)&&item.view().i32(0x14)>0&&(name=="shop-items"?type==0:type>=1&&type<=24&&id%9==0)&&offers.ids.size()<14)offers.ids.push_back(id);
        }
        story_->scene.money->add(48250);
        story_->scene.prepareShop(offers);story_->fieldShop->open();
        story_->fieldShop->title=offers.magic?"Magic Shop":name=="shop-items"?"Item Shop":"Weapon Shop";
        auto& bag=*story_->banks.inventory;
        if(std::all_of(bag.slots[bag.activeBag].begin(),bag.slots[bag.activeBag].end(),[](int id){return !id;})){
            const int id=offers.magic?1:offers.ids.at(0);
            bag.slots[bag.activeBag][0]=id;bag.counts[bag.activeBag][std::size_t(id)]=2;
        }
        if(name=="shop-sell"){
            int at=0;
            for(const auto& [id,item]:game.items)if(id>0&&id<600&&named(id)&&at<40&&id%7==0&&item.view().u8(0x10)!=25){
                bag.slots[bag.activeBag][std::size_t(at)]=id;bag.counts[bag.activeBag][std::size_t(id)]=1+at++*7%99;}
            pointerPulse(fieldShopTabKey);
        }
    }
    void applyScreenFitOption(){
        for(auto f:{ScreenFit::automatic,ScreenFit::expanded,ScreenFit::pixelPerfect,ScreenFit::pixelCrop,ScreenFit::custom})
            if(settings_.screenFit==screenFitName(f))display_.presentation.fit=f;
    }
};

int Desktop::presentationMatrix(){
    require(!settings_.checkpoint.empty(),"Presentation comparison needs a fixed-width checkpoint");
    StoryReplay replay(readStoryCheckpoint(settings_.checkpoint),assets(),storyFixedWidth10Layout,
        settings_.root,configureStoryFixedWidth10,data());
    while(!replay.step()){}
    game(replay.take());
    const auto before=storyStateFingerprint(*story_);
    fs::create_directories(settings_.matrix);
    display_.expanded=true;
    if(battle()){display_.presentation.battleZoom=BattleZoomMode::manual;display_.presentation.battleScale=2;}
    for(const auto region:desktopParityRegions){
        SDL_SetWindowSize(window_,region.width,region.height);
        const auto name="parity-"+std::to_string(region.width)+"x"+std::to_string(region.height);
        draw();
        require(region_==region,"Presentation comparison window size is unavailable");
        canvas_.capture(settings_.matrix/(name+".bmp"));
        sceneOnly_=true;draw();sceneOnly_=false;
        canvas_.capture(settings_.matrix/(name+"-scene.bmp"));
        std::ofstream geometry(settings_.matrix/(name+".txt"));
        writeDesktopLayoutProbe(geometry,layout_,battle(),story_->frame,story_->mapId);
        require(storyStateFingerprint(*story_)==before,"Presentation comparison changed the game");
        std::cout<<name<<" frame="<<story_->frame<<" map="<<story_->mapId<<'\n';
    }
    return 0;
}

// Player-view screenshots of one save at phone, handheld and PC sizes, with
// the touch pad shown, for checking layouts without the device.
// --shot-film: the menu motion, picture by picture.
int Desktop::film(){
    SDL_SetWindowMinimumSize(window_,1,1);
    SDL_SetWindowSize(window_,settings_.filmWidth,settings_.filmHeight);
    draw();
    motionTest_=true;shotClock_=1000;
    int count=0;
    const auto show=[&](int frames){
        for(int i=0;i<frames;++i){
            shotClock_+=1000.0/60;
            if(count%2)tick();else rollStep();
            draw();canvas_.hands();
            char name[32];std::snprintf(name,sizeof name,"film-%04d.bmp",count++);
            canvas_.capture(settings_.shots/name);
        }
    };
    show(20);
    for(std::size_t at=0;at<settings_.shotFilm.size();){
        const auto end=std::min(settings_.shotFilm.find(',',at),settings_.shotFilm.size());
        const auto name=settings_.shotFilm.substr(at,end-at);at=end+1;
        if(name=="wait"){show(60);continue;}
        if(name=="drag"){
            pointerEnabled_=pointerTouch_=true;draw();
            // The list is found the way a finger finds it.
            int x=0,top=-1,bottom=-1;
            for(int part:{1,2,3})for(int at=0;at<region_.height&&bottom<0;at+=8)if(listAt({region_.width*part/4.0,double(at)})){
                x=region_.width*part/4;top=at;
                while(at<region_.height&&listAt({double(x),double(at)}))at+=8;
                bottom=at;
            }
            if(bottom<0){std::cerr<<"No list to drag\n";continue;}
            SDL_Event e{};
            const auto touch=[&](Uint32 type,double up){
                e={};e.type=type;
                const int y=int(top+(bottom-top)*(0.8-up));
                if(type==SDL_MOUSEMOTION){e.motion.x=x;e.motion.y=y;e.motion.which=SDL_TOUCH_MOUSEID;}
                else{e.button.button=SDL_BUTTON_LEFT;e.button.which=SDL_TOUCH_MOUSEID;e.button.x=x;e.button.y=y;}
                event(e);
            };
            touch(SDL_MOUSEBUTTONDOWN,0);
            for(int i=1;i<=9;++i){touch(SDL_MOUSEMOTION,0.006*i*i);show(1);}
            touch(SDL_MOUSEBUTTONUP,0.006*81);show(75);
            continue;
        }
        SDL_Event e{};e.type=SDL_KEYDOWN;e.key.keysym.sym=shotKey(name);
        if(!e.key.keysym.sym){std::cerr<<"Unknown shot key "<<name<<'\n';continue;}
        e.key.keysym.scancode=SDL_GetScancodeFromKey(e.key.keysym.sym);
        event(e);show(6);e.type=SDL_KEYUP;event(e);show(24);
    }
    show(20);
    std::cout<<count<<" film pictures\n";
    motionTest_.reset();
    return 0;
}
int Desktop::deviceShots(){
    fs::create_directories(settings_.shots);
    if(settings_.load.empty()&&settings_.checkpoint.empty()){
        // New Game, up to its first dialogue page.
        newGame();
        for(int i=0;i<6000&&story_&&!story_->scene.message.active();++i){
            if(i%15==0&&(story_->scene.sentences.awaitingInput()||(story_->loop&&story_->loop->awaitingKey())))input(Action::confirm);
            tick();
        }
        if(!story_||!story_->scene.message.active())std::cerr<<"New Game showed no dialogue yet\n";
    }else if(!settings_.checkpoint.empty()){
        StoryReplay replay(readStoryCheckpoint(settings_.checkpoint),assets(),storyFixedWidth10Layout,
            settings_.root,configureStoryFixedWidth10,data());
        while(!replay.step()){}
        game(replay.take());
    }else load(settings_.load);
    for(int i=0;i<settings_.shotTicks;++i)tick();
    touchPad_=settings_.touchPad;
    display_.expanded=true;display_.debug=false; // Player defaults (the constructor skips preferences here).
    applyScreenFitOption();
    if(settings_.shotLoad)files(FrontPage::load);
    if(settings_.shotItems&&story_&&!battle()&&story_->banks.inventory){
        // Stand-in stock and spells for the party menu's pictures. Shots are never saved.
        auto& bag=*story_->banks.inventory;int at=0;
        for(const auto& [id,record]:story_->battlePersistent.items){
            const auto type=record.view().u8(0x10);
            if(id<=0||at>=90||story_->battleControls.items.at(std::size_t(id))[0].empty())continue;
            if(type&&at%9>=4&&id%7)continue;
            bag.slots[bag.activeBag][std::size_t(at++)]=id;bag.counts[bag.activeBag][std::size_t(id)]=1+at*7%99;
        }
        for(auto& [memberId,member]:story_->battlePersistent.members){
            auto m=member.view();
            for(unsigned i=0;i<32;++i){m.put8(0x5c+i,0xff);m.put8(0x2b4+i,0xff);}
            // Some levels in every job, and JP.
            for(unsigned i=2;i<20;++i){m.put8(0xc4+i,std::uint8_t(5+i%9));m.put8(0xd8+i,std::uint8_t(12+i%9));}
            m.put32(0xc0,12);
        }
        story_->battlePersistent.learnedJobs=~0U;
        if(settings_.shotJob>0)for(const int id:story_->scene.partyMembers->ids())if(id>=0)
            changeFieldJob(story_->battlePersistent.members.at(std::size_t(id)),bag,story_->battlePersistent,story_->memberTables,settings_.shotJob);
    }
    if(settings_.shotMenu&&story_){
        SDL_Event e{};e.type=SDL_CONTROLLERBUTTONDOWN;e.cbutton.button=SDL_CONTROLLER_BUTTON_Y;event(e);
        for(int i=0;i<3;++i)tick();
        e.type=SDL_CONTROLLERBUTTONUP;event(e);
        for(int i=0;i<60&&!(story_->fieldMenu.active()&&story_->fieldMenu.state.view().i32(4)==1);++i)tick();
        if(!story_||!story_->fieldMenu.active()){std::cerr<<"The party menu did not open\n";return 1;}
        for(int n=0;n<settings_.shotMenuConfirm;++n){pointerTick(0,true);for(int i=0;i<30;++i)tick();}
    }
    if(settings_.shotItems&&story_&&battle()){
        // Stand-in stock, and a stand-in magic command in the first row, so
        // that pictures show full lists. Shots are never saved.
        auto& bag=*story_->banks.inventory;int at=0;
        for(const auto& [id,record]:story_->battlePersistent.items){
            (void)record;
            if(id<=0||at>=60||story_->battleControls.items.at(std::size_t(id))[0].empty())continue;
            if(!battleItemSelectable(story_->battlePersistent,2,id,true)&&at%6)continue; // the Item command's own rule
            bag.slots[bag.activeBag][std::size_t(at++)]=id;bag.counts[bag.activeBag][std::size_t(id)]=1+at*7%99;
        }
        auto v=story_->battle.view();
        const auto& commands=story_->battleControls.commands;
        for(std::size_t id=1;id<commands.size()&&id<64;++id)if(commands[id][0]==settings_.shotMagic){
            auto actor=story_->battle.actor(unsigned(*battleActorSlot(v.u64(0x6e20))));
            actor.put32(0x2b4,int(id));actor.put8(0x3b4+unsigned(id),1);actor.put32(0x38,99);
            auto& row=*story_->battleScene.subLists[0]->buttons.at(0);
            row.id=int(id);row.text=commands[id][0];row.active=true;
            for(auto& [memberId,member]:story_->battlePersistent.members)for(unsigned i=0;i<32;++i){member.view().put8(0x5c+i,0xff);member.view().put8(0x2b4+i,0xff);}
            break;
        }
    }
    if(settings_.shotName&&story_&&!battle()){
        // A stand-in for the event that names a character.
        auto& name=story_->scene.nameInput;
        name.caption="Please enter a name.";name.member=0;
        name.text=name.backup=story_->names.members.at(0);
        name.prepared=true;name.open();
        for(int i=0;i<8;++i)tick();
        nameEditing_=true;nameScreen_.reset(systemKeyboard());
    }
    if(!settings_.shotPage.empty()){
        const auto& name=settings_.shotPage;
        const auto title=[&]{open(FrontPage::title);if(intro_){intro_->confirm();intro_->confirm();}};
        const auto newestFile=[&]{for(int i=0;i<normalSaveSlots;++i)if(summaries_[i].save)return i;return 0;};
        if(name=="title"||name=="more"){
            story_.reset();title();more_=name=="more";
        }else if(name=="load"||name=="load-question"){
            title();files(FrontPage::load);
            if(name=="load-question")input(Action::confirm);
        }else if(name=="save"||name=="save-question"){
            files(FrontPage::save);
            if(name=="save-question"){cursor_=newestFile();input(Action::confirm);}
        }else if(name=="pause"){returnPage_=FrontPage::game;open(FrontPage::pause);}
        else if(name=="controls"||name=="controller"){returnPage_=FrontPage::title;open(FrontPage::options);cursor_=4;openSettings(FrontPage::controls);bindController_=name=="controller";}
        else if(name=="colors"){open(FrontPage::options);openSettings(FrontPage::windowColors);cursor_=2;}
        else if(name=="debug")openDebug();
        else if(name.rfind("shop",0)==0)standInShop(name);
        else if(name=="help"||name=="help-topic"){
            auto& scene=story_->scene;
            scene.helpInput.set(2,0,name=="help",scene.helpCatalog);scene.helpInput.open();
            for(int i=0;i<8;++i)tick();
        }else if(name=="dialogue"){
            // The story page whose lines are the longest, as the game wraps it.
            auto& scene=story_->scene;const int size=scene.messageConstants->u8(0x70);
            FieldMessageContent longest;std::size_t most=0;
            for(int id=0;id<20000;++id)try{
                auto page=scene.messageLayout(0,id,396);
                if(page.lines.size()<std::size_t(size))continue;
                std::size_t letters=0;for(int i=0;i<size;++i)letters+=page.lines[std::size_t(i)].size();
                if(letters>most&&!page.speaker.empty()){most=letters;longest=std::move(page);}
            }catch(const std::exception&){}
            std::cerr<<"dialogue of "<<most<<" letters in "<<size<<" lines\n";
            scene.message.set(std::move(longest.lines),std::move(longest.speaker),0,0,0x11,14,true,false,1,*scene.messageConstants);
            scene.message.words[FieldMessage::mode]=scene.message.words[FieldMessage::next]=3;scene.message.words[FieldMessage::shown]=size;
        }else if(name=="battle-message"){
            // The battle page with the most letters.
            std::string longest;std::size_t most=0;
            for(int id=0;id<4000;++id)try{
                const auto text=story_->battleMessageForPreview(id);
                std::istringstream in(text);std::string line;std::size_t letters=0;
                for(int i=0;i<4&&std::getline(in,line);++i)letters+=line.size();
                if(letters>most){most=letters;longest=text;}
            }catch(const std::exception&){}
            std::cerr<<"battle message of "<<most<<" letters\n";
            startBattleBottomMessage(story_->battle,story_->battleScene.bottomMessageLines,longest);
        }else if(name=="victory"||name=="spoils"){
            // Stand-ins for the end of a battle, on a battle checkpoint.
            auto v=story_->battle.view();
            if(name=="victory"){
                v.put32(0x6dfc,3);v.put32(0x6e00,4);v.put32(0x6e04,1);v.put32(0x7e08,123456);v.put32(0x7e04,98765);v.put32(0x7e0c,42);
            }else{
                v.put32(0x6de8,3);int at=0;
                for(const auto& [id,item]:story_->battlePersistent.items)
                    if(at<9&&id>0&&id<640&&id%37==3&&!story_->battleControls.items.at(std::size_t(id))[0].empty()){v.put32(0x7e30+4*at,id);v.put32(0x7e58+4*at,1+at);++at;}
            }
        }
#ifdef SERAPH_LAN_SAVE_TRANSFER
        else if(name.rfind("transfer",0)==0){
            title();open(FrontPage::saveTransfer);lanPage(LanPage::menu);
            if(name!="transfer")lanFiles(true);
            if(name=="transfer-pair"&&!lanCards_.empty()){
                lanSendingCard_=lanCards_[0];lanSending_=true;lanStatus_={};lanStatus_.code="1234 5678";
                lanStatus_.phase=LanSavePhase::pairing;lanPage(LanPage::network);
            }else if((name=="transfer-receive"||name=="transfer-replace")&&!lanCards_.empty()){
                lanIncomingCard_=lanCards_.back();lanFiles(false);
                if(name=="transfer-replace"){lanDestination_=lanSlots_.at(1).number;lanPage(LanPage::overwrite,1);}
            }
        }
#endif
        else throw std::runtime_error("Unknown --shot-page "+name);
    }
    for(std::size_t at=0;at<settings_.shotKeys.size();){
        // Each name is one key press with the default keys, then ten ticks.
        const auto end=std::min(settings_.shotKeys.find(',',at),settings_.shotKeys.size());
        const auto name=settings_.shotKeys.substr(at,end-at);at=end+1;
        SDL_Event e{};e.type=SDL_KEYDOWN;
        e.key.keysym.sym=shotKey(name);
        if(!e.key.keysym.sym){std::cerr<<"Unknown shot key "<<name<<'\n';continue;}
        e.key.keysym.scancode=SDL_GetScancodeFromKey(e.key.keysym.sym);
        event(e);for(int i=0;i<3;++i)tick();
        e.type=SDL_KEYUP;event(e);for(int i=0;i<7;++i)tick();
        if(story_&&battle()&&story_->battle.view().u8(0x7c4c)){
            const auto v=story_->battle.view();
            if(const auto index=battleList()){
                const auto& rows=story_->battleControls.rows.at(*index);
                std::cout<<"key "<<name<<": target mode "<<v.i32(0x7c54)<<" flags "<<v.u32(0x7c50)<<" row "<<rows.cursor<<" value "
                    <<(rows.cursor>=0&&rows.cursor<int(rows.values.size())?rows.values[std::size_t(rows.cursor)]:99)<<" of "<<rows.values.size()<<'\n';
            }
        }else if(story_&&battle())std::cout<<"key "<<name<<": battle screen "<<story_->battle.view().i32(0x6e18)<<'\n';
        else if(story_&&story_->fieldMenu.active()){
            const auto m=story_->fieldMenu.state.view();
            std::cout<<"key "<<name<<": menu screen "<<m.i32(0x10)<<" phase "<<m.i32(0x40)<<" row "<<m.i32(0x28)<<" part "<<m.i32(0x2c)
                <<" list "<<m.i32(0x30)<<" member "<<m.i32(0x38)<<" main "<<m.i32(0x20)<<" command "<<story_->fieldMenu.commandFocus<<" order "<<m.i32(0x2d4)<<'/'<<m.i32(0x2d0)<<'\n';
        }else if(story_&&settings_.shotName)std::cout<<"key "<<name<<": name \""<<story_->scene.nameInput.text<<"\" cell "<<nameScreen_.cursor
            <<" page "<<nameScreen_.page<<(story_->scene.nameInput.active?"":" closed, leader \""+story_->names.members.at(0)+"\"")<<'\n';
    }
    pointerEnabled_=settings_.shotPointer;pointerTouch_=settings_.shotTouch;
    if(!settings_.shotPad.empty()){
        padPrompt_=true;nintendoPadPrompts=settings_.shotPad=="nintendo";
        padFamily=nintendoPadPrompts?buttons::Family::nintendo:settings_.shotPad=="playstation"?buttons::Family::playstation:buttons::Family::xbox;
    }
    if(!settings_.shotFilm.empty())return film();
    constexpr PixelRect sizes[]{{0,0,2244,1080},{0,0,1080,2340},{0,0,1280,720},{0,0,1920,1080},{0,0,960,544},{0,0,640,480},
        {0,0,1280,800},{0,0,1280,1024},{0,0,1024,768},{0,0,2560,1440},{0,0,400,240},{0,0,320,240}};
    SDL_SetWindowMinimumSize(window_,1,1);
    for(const auto& size:sizes){
        SDL_SetWindowSize(window_,size.width,size.height);
        draw();
        const auto name="shot-"+std::to_string(size.width)+"x"+std::to_string(size.height);
        canvas_.capture(settings_.shots/(name+".bmp"));
        std::cout<<name;
        if(settings_.shotTime>0){
            const auto from=std::chrono::steady_clock::now();
            for(int i=0;i<settings_.shotTime;++i){draw();presentScreen();}
            std::cout<<" draw_ms="<<std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-from).count()/settings_.shotTime;
        }
        if(story_)std::cout<<" frame="<<story_->frame<<" battle="<<battle();
        std::cout<<'\n';
    }
    if(settings_.shotTaps&&story_&&fieldPage()){
        int checked=0,missed=0;
        for(const auto& size:{PixelRect{0,0,1280,720},PixelRect{0,0,1080,2340},PixelRect{0,0,400,240},PixelRect{0,0,320,240}}){
            SDL_SetWindowSize(window_,size.width,size.height);draw();pointerEnabled_=true;draw();
            const int screen=story_->fieldMenu.state.view().i32(0x10),phase=story_->fieldMenu.state.view().i32(0x40);
            std::set<Rect> rows;
            const auto note=[&]{const auto view=partyView();if(view.selections.size()==1)rows.insert(view.selections[0]);};
            note();
            for(const auto action:{Action::down,Action::down,Action::down,Action::down,Action::down,Action::down,Action::down,Action::down,Action::down,Action::down,
                Action::right,Action::down,Action::down,Action::right,Action::up,Action::up,Action::up,Action::left}){
                if(screen==8&&(action==Action::left||action==Action::right))continue; // changes a setting
                pointerPulse(actionMask(action));note();
            }
            for(const auto& row:rows){
                const Point middle{row[0]+row[2]/2.0,row[1]+row[3]/2.0};
                if(story_->fieldMenu.state.view().i32(0x40)!=phase||!fieldPage())break;
                const auto view=partyView();
                if(std::none_of(view.lists.begin(),view.lists.end(),[&](Rect r){return inside(middle,r);})&&view.members.empty()&&view.overlays.empty())continue;
                pointParty(middle,false);
                const auto now=partyView();++checked;
                if(std::none_of(now.selections.begin(),now.selections.end(),[&](Rect r){return inside(middle,r);})){
                    ++missed;std::cout<<"missed "<<size.width<<"x"<<size.height<<" screen "<<screen<<" at "<<middle[0]<<","<<middle[1]<<'\n';
                }
            }
        }
        std::cout<<"taps checked "<<checked<<" missed "<<missed<<'\n';
    }
    if(settings_.shotTap>=0&&story_&&battle()){
        // A tap on a row of the shown battle list on a portrait phone.
        SDL_SetWindowSize(window_,1080,2340);draw();
        pointerEnabled_=true;draw();
        if(const auto index=battleList()){
            const auto r=battleRow(*index,settings_.shotTap);
            const auto v=story_->battle.view();
            const auto mode=[&]{return "list "+std::to_string(battleList()?int(*battleList()):-1)+" screen "+std::to_string(v.i32(0x6e18))+" target "+std::to_string(int(v.u8(0x7c4c)));};
            const int x=int(band_.originX+(r[0]+r[2]/2)*band_.scale),y=int(band_.originY+(r[1]+r[3]/2)*band_.scale);
            std::cout<<"portrait tap at "<<x<<","<<y<<": "<<mode();
            SDL_Event e{};e.type=SDL_MOUSEBUTTONDOWN;e.button.windowID=SDL_GetWindowID(window_);e.button.button=SDL_BUTTON_LEFT;e.button.x=x;e.button.y=y;
            event(e);e.type=SDL_MOUSEBUTTONUP;event(e);
            for(int i=0;i<3;++i)tick();
            std::cout<<" -> "<<mode()<<'\n';
        }
    }
    if(second_){
        // The 320x240 second screen: the status page, or the windows moved there.
        statusShown_.clear();statusAt_={};statusChecked_={};secondSerial_=inputSerial_+1;
        drawSecondScreen();
        exchangeScreens();
        canvas_.capture(settings_.shots/"second.bmp");
        exchangeScreens();
        // A tap on Status in the compact party menu, as a check.
        if(secondPage()==SecondPage::fieldMenu&&story_->fieldMenu.state.view().i32(0x10)==0){
            const int colW=(secondRegion_.width-8)/2,x=4+colW+20,y=4+2*20+10;
            const auto before=story_->fieldMenu.state.view().u32(0x20);
            SDL_Event e{};e.type=SDL_MOUSEBUTTONDOWN;e.button.windowID=second_->id;e.button.button=SDL_BUTTON_LEFT;e.button.x=x;e.button.y=y;
            event(e);e.type=SDL_MOUSEBUTTONUP;event(e);
            for(int i=0;i<3;++i)tick();
            const auto v=story_->fieldMenu.state.view();
            std::cout<<"second-screen menu tap at "<<x<<","<<y<<": command "<<before<<" -> "<<v.u32(0x20)<<" page "<<v.i32(0x10)<<'\n';
        }
        // A tap on the second list row of the shown battle list, as a check.
        if(secondPage()==SecondPage::battle&&secondListPlace_){
            if(const auto index=battleList()){
                const auto& rows=story_->battleControls.rows.at(*index);
                const auto r=battleRow(*index,1);const auto& p=*secondListPlace_;
                const int x=int(p.x+(r[0]+r[2]/2)*p.scale*p.kx),y=int(p.y+(r[1]+r[3]/2)*p.scale*p.ky);
                const int before=rows.cursor;
                SDL_Event e{};e.type=SDL_MOUSEBUTTONDOWN;e.button.windowID=second_->id;e.button.button=SDL_BUTTON_LEFT;e.button.x=x;e.button.y=y;
                event(e);e.type=SDL_MOUSEBUTTONUP;event(e);
                for(int i=0;i<3;++i)tick();
                std::cout<<"second-screen tap at "<<x<<","<<y<<": cursor "<<before<<" -> "<<story_->battleControls.rows.at(*index).cursor<<'\n';
            }
        }
    }
    return 0;
}

int Desktop::smoke(){
    fs::create_directories(settings_.smoke);
    // Compare the actual renderer's pixels, including transparent glyph edges.
    constexpr int labelWidth=120,labelHeight=24;
    const auto fontProbe=[&](int scale){
        const SDL_Rect box{0,0,labelWidth*scale,labelHeight*scale};
        std::vector<std::uint32_t> pixels(std::size_t(box.w)*box.h);
        canvas_.space(0,0,scale,{0,0,box.w,box.h});
        canvas_.clear();
        canvas_.text("Sol 71 / 71  Étage",{0,0,labelWidth,labelHeight},12,0xffffffffU,18);
        check(SDL_RenderReadPixels(renderer_,&box,SDL_PIXELFORMAT_RGBA8888,pixels.data(),box.w*int(sizeof(pixels.front()))));
        return pixels;
    };
    const auto native=fontProbe(1),doubled=fontProbe(2);
    require(std::any_of(native.begin(),native.end(),[](auto pixel){return pixel==0xffffffffU;}),
        "Pixel font specimen drew no glyphs");
    for(int y=0;y<labelHeight;++y)for(int x=0;x<labelWidth;++x){
        const auto pixel=native[y*labelWidth+x];
        require(pixel==0x000000ffU||pixel==0xffffffffU,"Pixel font glyph edges are not monochrome");
        for(int dy=0;dy<2;++dy)for(int dx=0;dx<2;++dx)
            require(doubled[(y*2+dy)*labelWidth*2+x*2+dx]==pixel,"Integer UI scale changed a glyph pixel");
    }
    const auto frame=[&](const char* name){
        const auto before=story_?storyStateFingerprint(*story_):0;
        draw();canvas_.capture(settings_.smoke/(std::string(name)+".bmp"));SDL_RenderPresent(renderer_);
        require(!story_||before==storyStateFingerprint(*story_),"Presentation mutated gameplay");
    };
    const auto key=[&](SDL_Keycode code){
        SDL_Event e{};e.type=SDL_KEYDOWN;e.key.keysym.sym=code;e.key.keysym.scancode=SDL_GetScancodeFromKey(code);event(e);
        e.type=SDL_KEYUP;event(e);
    };
    const auto button=[&](Uint8 code){
        SDL_Event e{};e.type=SDL_CONTROLLERBUTTONDOWN;e.cbutton.button=code;event(e);
        e.type=SDL_CONTROLLERBUTTONUP;event(e);
    };
    const auto axis=[&](Uint8 code,int value){
        SDL_Event e{};e.type=SDL_CONTROLLERAXISMOTION;e.caxis.axis=code;e.caxis.value=value;event(e);
    };
    const auto down=[](Uint8 code){
        SDL_Event e{};e.type=SDL_CONTROLLERBUTTONDOWN;e.cbutton.button=code;return e;
    };
    open(FrontPage::title);
#ifdef SERAPH_ROCKNIX_R36S
    updatePrompt_=UpdatePrompt{"FFSeraph v0.2.23 is available.",true};
    padPrompt_=true;
    require(confirmHint()=="A"&&backHint()=="B","ROCKNIX update prompts did not use controller bindings");
    draw();
    drawUpdatePrompt();
    canvas_.capture(settings_.smoke/"rocknix-update.bmp");
    button(SDL_CONTROLLER_BUTTON_B);
    require(!updatePrompt_&&intro_->waitingForStart(),"ROCKNIX update Back leaked into the title");
    updatePrompt_=UpdatePrompt{"FFSeraph v0.2.23 is available.",true};
    button(SDL_CONTROLLER_BUTTON_A);
    require(!updatePrompt_&&intro_->waitingForStart(),"ROCKNIX update Confirm leaked into the title");
#endif
    for(int i=0;i<60;++i){tick();if(titleAudio_)titleAudio_->pump();draw();}
    if(titleAudio_){
        for(int i=0;i<500&&titleAudio_->loading();++i){SDL_Delay(5);titleAudio_->pump();}
        const auto& music=titleAudio_->channels()[0];
        require(music.kind==0&&music.id==1&&music.starts==1,"Title music did not start exactly once");
    }
    require(intro_->animated()&&intro_->prompt(),"Retail title effect did not reach its start prompt");
    const auto logoBounds=[&]{
        const auto& pixels=intro_->pixels();
        int left=640,right=-1,top=384,bottom=-1;
        for(int y=0;y<384;++y)for(int x=0;x<640;++x){
            const auto* rgb=&pixels.rgba[4*(640*y+x)];
            if(*std::max_element(rgb,rgb+3)-*std::min_element(rgb,rgb+3)<64)continue;
            left=std::min(left,x);right=std::max(right,x);
            top=std::min(top,y);bottom=std::max(bottom,y);
        }
        return Rect{left,top,right-left+1,bottom-top+1};
    };
    const auto logo=logoBounds();
    require(logo[0]>90&&logo[0]<170&&logo[1]<85&&logo[2]>300&&logo[3]>180,
        "Title logo was clipped or displaced");
    frame("title");
    key(SDLK_RETURN);
    if(titleAudio_){
        const auto& cue=titleAudio_->channels()[1];
        require(cue.kind==2&&cue.id==1&&cue.starts==1,"Missing title confirmation sound");
    }
    for(int i=0;i<19;++i)tick();
    require(!intro_->ready()&&std::abs(intro_->progress()-0.95)<1e-9,"Title slide changed timing");
    tick();require(intro_->ready()&&!story_,"Title input started gameplay");
    frame("title-menu");
    {
        // The page leaves the title's own picture in view.
        SDL_Color seen{};const auto ground=color(intro_->background());draw();
        const SDL_Rect corner{region_.width-3,2,1,1};
        check(SDL_RenderReadPixels(renderer_,&corner,SDL_PIXELFORMAT_RGBA32,&seen,4));
        require(std::abs(seen.r-ground.r)+std::abs(seen.g-ground.g)+std::abs(seen.b-ground.b)<12,"The title page covers the title's picture");
    }
    {
        // The menu stands beside the logo, or under it, never over it.
        const auto shifted=logoBounds();const auto space=pageFrame().space;
        const auto place=titlePlace(pageStyle(space),space);const auto menu=pageView().lists.at(0);
        require(place.below?menu[1]>=place.logo[1]+place.logo[3]:std::abs(logo[0]-shifted[0]-80)<6&&menu[0]>=place.logo[0]+place.logo[2],
            "Title logo did not clear the menu");
    }
    const auto point=[&](Uint32 type,int x,int y,UiFamily family=UiFamily::panel,UiAnchor anchor=UiAnchor::center,
        Uint8 mouse=SDL_BUTTON_LEFT){
        const auto& panel=family==UiFamily::panel?layout_.panel:layout_.overlay;
        const auto offset=panel.offset(anchor);
        int ww=0,wh=0;SDL_GetWindowSize(window_,&ww,&wh);
        x=int(std::lround((panel.originX+(offset[0]+x*panel.stretchX)*panel.scale)*ww/region_.width));
        y=int(std::lround((panel.originY+(offset[1]+y*panel.stretchY)*panel.scale)*wh/region_.height));
        SDL_Event e{};e.type=type;
        if(type==SDL_MOUSEMOTION){e.motion.x=x;e.motion.y=y;}
        else{e.button.button=mouse;e.button.x=x;e.button.y=y;}
        event(e);
    };
    const auto click=[&](int x,int y,UiFamily family=UiFamily::panel,UiAnchor anchor=UiAnchor::center,Uint8 mouse=SDL_BUTTON_LEFT){
        point(SDL_MOUSEBUTTONDOWN,x,y,family,anchor,mouse);
        point(SDL_MOUSEBUTTONUP,x,y,family,anchor,mouse);
    };
    // The middle of a row of the page on screen, as a point of the 640x384 design.
    const auto rowPoint=[&](int row){
        const auto view=pageView();const auto space=pageFrame().space;
        for(const auto& m:view.members)if(m.slot==row){
            const auto at=layout_.panel.toDesign(space.originX+(m.rect[0]+m.rect[2]/2.0)*space.scale,space.originY+(m.rect[1]+m.rect[3]/2.0)*space.scale,UiAnchor::center);
            return std::array<int,2>{int(std::lround(at[0])),int(std::lround(at[1]))};
        }
        throw std::runtime_error("The page does not show row "+std::to_string(row));
    };
    const auto [tx,ty]=rowPoint(2);
    point(SDL_MOUSEMOTION,tx,ty);
    require(cursor_==0,"Mouse drift moved keyboard focus before activation");
    click(tx,ty);
    require(page_==FrontPage::title&&cursor_==0,"First click activated an option");
    point(SDL_MOUSEMOTION,tx,ty);require(cursor_==2,"Activated mouse could not focus More");
    key(SDLK_UP);point(SDL_MOUSEMOTION,tx,ty);
    require(cursor_==1,"Mouse movement stole keyboard focus");
    key(SDLK_DOWN);key(SDLK_RETURN);
    require(more_&&titleRow()==TitleRow::options,"More did not expose Options");
#ifdef SERAPH_LAN_SAVE_TRANSFER
    key(SDLK_DOWN);key(SDLK_RETURN);
    require(page_==FrontPage::saveTransfer&&lanPage_==LanPage::menu,"More did not open Save Transfer");
    frame("save-transfer");
    key(SDLK_ESCAPE);
    require(page_==FrontPage::title&&more_&&titleRow()==TitleRow::options,"Save Transfer Back lost the title submenu");
#endif
    key(SDLK_RETURN);
    require(page_==FrontPage::options,"Title options did not open");
    {
        // A held direction repeats on FFSeraph's own pages, and lists wrap.
        const int rows=int(frontRows().size()),start=cursor_;
        SDL_Event hold{};hold.type=SDL_KEYDOWN;hold.key.keysym.sym=SDLK_DOWN;hold.key.keysym.scancode=SDL_GetScancodeFromKey(SDLK_DOWN);
        event(hold);
        require(cursor_==(start+1)%rows,"Down did not move the Options cursor");
        repeatFrontDirection(true);repeatFrontDirection(true);
        require(cursor_==(start+2)%rows,"A held Down did not repeat on Options");
        hold.type=SDL_KEYUP;event(hold);
        repeatFrontDirection(true);repeatFrontDirection(true);
        require(cursor_==(start+2)%rows,"A released Down kept repeating");
        key(SDLK_UP);key(SDLK_UP);
        require(cursor_==start,"Options cursor did not return");
        key(SDLK_UP);
        require(cursor_==(start+rows-1)%rows,"Up on the first Options row did not wrap to the last");
        key(SDLK_DOWN);
        require(cursor_==start,"Down on the last Options row did not wrap to the first");
    }
    if(titleAudio_){
        const auto original=soundtrack_;
        for(auto direction:{SDLK_RIGHT,SDLK_LEFT}){
            key(direction);
            for(int i=0;i<500&&titleAudio_->loading();++i){SDL_Delay(5);titleAudio_->pump();}
            const bool alternate=soundtrack_==Soundtrack::chiptune&&std::filesystem::exists(settings_.root/"sndc0_1.ogg");
            require(titleAudio_->channels()[0].file.filename()==(alternate?"sndc0_1.ogg":"snd0_1.ogg"),
                "Title music ignored the selected soundtrack");
        }
        require(original==soundtrack_,"Title soundtrack restoration failed");
    }
    for(int i=0;i<4;++i)key(SDLK_DOWN);
    key(SDLK_RETURN);
    require(page_==FrontPage::controls,"Controls did not open");
    key(SDLK_RETURN);key(SDLK_ESCAPE);
    require(!capturingBinding_&&controls_.keys[upControl]==desktop::keyEscape,"Could not bind Escape as a keyboard key");
    controls_.reset();
    for(int i=0;i<confirmControl;++i)key(SDLK_DOWN);
    key(SDLK_RETURN);key(SDLK_j);
    require(controls_.keys[confirmControl]=='J'&&confirmHint()=="J","Remapped keyboard prompt did not update");
    key(SDLK_RIGHT);
    event(down(SDL_CONTROLLER_BUTTON_A));
    tick();
    require(capturingBinding_&&controls_.pad[confirmControl]==desktop::padA,"Confirm selected itself during capture");
    auto release=down(SDL_CONTROLLER_BUTTON_A);release.type=SDL_CONTROLLERBUTTONUP;event(release);
    event(down(SDL_CONTROLLER_BUTTON_X));tick();
    require(controls_.pad[confirmControl]==desktop::padX&&confirmHint()=="X","Remapped controller prompt did not update");
    require(!capturingBinding_&&cursor_==confirmControl,"Held capture button activated its new binding");
    release=down(SDL_CONTROLLER_BUTTON_X);release.type=SDL_CONTROLLERBUTTONUP;event(release);
    DesktopControls persisted;persisted.file=controls_.file;
    require(persisted.load()&&persisted.keys==controls_.keys&&persisted.pad==controls_.pad,"Portable controls did not round trip");
    frame("controls");
    button(SDL_CONTROLLER_BUTTON_B);key(SDLK_DOWN);button(SDL_CONTROLLER_BUTTON_X);
    require(page_==FrontPage::windowColors,"Remapped Confirm could not open Window Colors");
    key(SDLK_RIGHT);
    require(windowColors.preset==WindowPreset::android,"Android preset did not apply");
    key(SDLK_DOWN);key(SDLK_RIGHT);key(SDLK_DOWN);key(SDLK_e);
    WindowColors persistedColors;persistedColors.file=windowColors.file;
    require(persistedColors.load()&&persistedColors.preset==WindowPreset::custom&&
        persistedColors.corners()[1]==0x404586&&persistedColors.corners()[0]==0x3f4586,
        "Four-corner RGB edit did not persist correctly");
    frame("window-colors");
    key(SDLK_ESCAPE);
    require(page_==FrontPage::options,"Back did not restore Options");
    {
        // Display is the shared app_display_menu.h list; it scrolls on the
        // 640x384 design page and changes presentation only. Confirm is
        // still remapped to J here.
        const auto keep=display_;
        require(cursor_==5,"Window Colors Back did not restore its Options row");
        key(SDLK_UP);key(SDLK_UP);key(SDLK_j);
        require(page_==FrontPage::display&&int(frontRows().size())==int(DisplayMenuRow::count),"Display did not list every setting");
        frame("display");
        // Screen fit and Zoom lead; an advanced row makes the fit Custom.
        key(SDLK_RIGHT);
        require(display_.presentation.fit==ScreenFit::expanded,"Screen fit did not step to Expanded");
        key(SDLK_RIGHT);key(SDLK_RIGHT);
        require(display_.presentation.fit==ScreenFit::pixelCrop,"Screen fit did not reach Pixel-perfect crop");
        frame("display-crop");
        key(SDLK_DOWN);key(SDLK_RIGHT);
        require(display_.presentation.fitZoom==1,"Zoom did not step to 1x");
        key(SDLK_LEFT);
        for(int i=int(DisplayMenuRow::zoom);i<int(DisplayMenuRow::aspect);++i)key(SDLK_DOWN);
        key(SDLK_RIGHT);
        require(display_.presentation.aspect!=keep.presentation.aspect&&display_.presentation.fit==ScreenFit::custom,
                "Display aspect did not change or left the fit as it was");
        for(int i=int(DisplayMenuRow::aspect);i<int(DisplayMenuRow::safeMargin);++i)key(SDLK_DOWN);
        key(SDLK_RIGHT);require(display_.presentation.safeMargin==keep.presentation.safeMargin+8,"Display safe margin did not change");
        frame("display-scrolled");
        key(SDLK_UP);
        for(int i=int(DisplayMenuRow::safeMargin)-1;i<int(DisplayMenuRow::back);++i)key(SDLK_DOWN);
        key(SDLK_j);require(page_==FrontPage::options&&cursor_==3,"Display Back did not restore Options");
        display_=keep;
    }
    {
        // Gameplay options: off by default, saved outside the game save.
        key(SDLK_DOWN);key(SDLK_DOWN);key(SDLK_DOWN);key(SDLK_j);
        require(page_==FrontPage::gameplay&&gameplay_.gameSpeed==1,"Gameplay options did not open at normal speed");
        key(SDLK_RIGHT);
        require(gameplay_.gameSpeed==2&&loadGameplayPreferences(gameplayFile()).gameSpeed==2,"Game speed did not persist");
        frame("gameplay");
        key(SDLK_RIGHT);key(SDLK_RIGHT);require(gameplay_.gameSpeed==1,"Game speed did not wrap to normal");
        key(SDLK_DOWN);key(SDLK_RIGHT);
        require(gameplay_.resumeOnLaunch&&loadGameplayPreferences(gameplayFile()).resumeOnLaunch,"Resume on launch did not persist");
        key(SDLK_LEFT);require(!gameplay_.resumeOnLaunch,"Resume on launch did not turn off");
        key(SDLK_DOWN);require(!gameplay_.sceneSkip,"Seen-scene skip must be off by default");
        key(SDLK_RIGHT);require(gameplay_.sceneSkip&&loadGameplayPreferences(gameplayFile()).sceneSkip,"Seen-scene skip did not persist");
        key(SDLK_LEFT);require(!gameplay_.sceneSkip,"Seen-scene skip did not turn off");
        key(SDLK_DOWN);require(!gameplay_.developer,"Developer mode must be off by default");
        key(SDLK_DOWN);key(SDLK_j);require(page_==FrontPage::options&&cursor_==6,"Gameplay Back did not restore Options");
    }
    {
        // Boosts: rates with a bar past 4x, switches, and gifts that need a game.
        const auto keep=gameplay_;
        const auto saved=[&]{return loadGameplayPreferences(gameplayFile());};
        key(SDLK_DOWN);key(SDLK_j);
        require(page_==FrontPage::boosts&&int(frontRows().size())==int(BoostMenuRow::count)&&gameplay_.boosts.original(),"Boosts did not open at the original values");
        for(int i=0;i<2;++i)key(SDLK_RIGHT);
        require(gameplay_.boosts.values[0]==400&&!rateBar_&&saved().boosts.values[0]==400,"The EXP rate did not step to 4x");
        key(SDLK_RIGHT);require(rateBar_&&rateBar_->times==4,"Pushing past 4x did not open the bar");
        for(int i=0;i<3;++i)key(SDLK_UP);
        key(SDLK_RIGHT);require(rateBar_->times==35,"The bar did not follow the directions");
        frame("boosts-bar");
        key(SDLK_ESCAPE);require(!rateBar_&&page_==FrontPage::boosts&&gameplay_.boosts.values[0]==400,"Cancel did not keep the old rate");
        key(SDLK_RIGHT);
        {
            draw();const auto bar=pageView().slider;const auto space=pageFrame().space;
            const auto at=[&](double part){return std::array<int,2>{int(std::lround(space.originX+(bar[0]+2+(bar[2]-4)*part)*space.scale)),
                int(std::lround(space.originY+(bar[1]+bar[3]/2.0)*space.scale))};};
            const auto mouse=[&](Uint32 type,std::array<int,2> p){SDL_Event e{};e.type=type;
                if(type==SDL_MOUSEMOTION){e.motion.x=p[0];e.motion.y=p[1];}else{e.button.button=SDL_BUTTON_LEFT;e.button.x=p[0];e.button.y=p[1];}event(e);};
            pointerEnabled_=true;
            mouse(SDL_MOUSEBUTTONDOWN,at(0.25));require(rateBar_->drag&&rateBar_->times>20&&rateBar_->times<32,"The bar did not take a press");
            mouse(SDL_MOUSEMOTION,at(1));mouse(SDL_MOUSEBUTTONUP,at(1));
            require(rateBar_&&!rateBar_->drag&&rateBar_->times==100,"The bar did not follow a drag");
        }
        key(SDLK_j);require(!rateBar_&&gameplay_.boosts.values[0]==10000&&saved().boosts.values[0]==10000,"The bar's rate did not persist");
        key(SDLK_LEFT);require(gameplay_.boosts.values[0]==400,"Left did not return from the bar's rate");
        for(int i=0;i<int(BoostMenuRow::encounters);++i)key(SDLK_DOWN);
        key(SDLK_LEFT);require(gameplay_.encounters==2&&saved().encounters==2,"Encounters Off did not persist");
        key(SDLK_DOWN);key(SDLK_j);require(gameplay_.boosts.on(StoryBoosts::noDamage),"No damage did not turn on");
        frame("boosts");
        for(int i=int(BoostMenuRow::noDamage);i<int(BoostMenuRow::giftGil);++i)key(SDLK_DOWN);
        key(SDLK_j);require(!boostAsk_&&!notice_.empty(),"A gift was offered without a game");
        for(int i=int(BoostMenuRow::giftGil);i<int(BoostMenuRow::back);++i)key(SDLK_DOWN);
        key(SDLK_j);require(page_==FrontPage::options&&cursor_==7,"Boosts Back did not restore Options");
        gameplay_=keep;saveGameplay();
    }
    {
        // Graphics: Mobile categories, off by default and saved outside the game save.
        const auto keep=graphics_;
        key(SDLK_DOWN);key(SDLK_j);
        require(page_==FrontPage::graphics&&int(frontRows().size())==int(GraphicsMenuRow::count),"Graphics did not list every category");
        if(mobileAvailable()){
            require(!graphics_.mobile&&!graphics_.categories,"Mobile assets must start off");
            for(int i=cursor_;i<int(GraphicsMenuRow::first)+int(MobileCategory::monsters);++i)key(SDLK_DOWN);
            key(SDLK_RIGHT);
            require(graphics_.active()==mobileCategoryBit(MobileCategory::monsters)&&
                loadGraphicsPreferences(graphicsFile()).active()==graphics_.active(),"A Mobile category did not persist");
        }
        {
            // The look and the font: both change at once and are saved.
            cursor_=int(GraphicsMenuRow::look);key(SDLK_RIGHT);
            require(graphics_.look==(keep.look+1)%menuLookCount&&int(uiLook)==graphics_.look&&
                loadGraphicsPreferences(graphicsFile()).look==graphics_.look,"The menu look did not change or persist");
            frame("graphics-look");
            key(SDLK_LEFT);require(graphics_.look==keep.look,"The menu look did not step back");
            const int fonts=int(canvas_.faceNames().size());
            cursor_=int(GraphicsMenuRow::font);key(SDLK_RIGHT);
            require(graphics_.font==(keep.font+1)%fonts,"The font row did not step through the fonts this install has");
            frame("graphics-font");
            for(int i=1;i<fonts;++i)key(SDLK_RIGHT);
            require(graphics_.font==keep.font,"The font row did not wrap");
        }
        frame("graphics");
        graphics_=keep;saveGraphics();applyLook();
        cursor_=int(GraphicsMenuRow::animations);key(SDLK_RIGHT);
        require(graphics_.animations!=keep.animations&&!motionOn(),"Menu animations did not switch, or the self-test moves");
        key(SDLK_RIGHT);require(graphics_.animations==keep.animations,"Menu animations did not switch back");
        {
            // A finger moves the list: the cursor comes along, the list rolls
            // on, stops under a new touch and rests on a whole row.
            int width=0,height=0;SDL_GetWindowSize(window_,&width,&height);
            SDL_SetWindowSize(window_,400,240);draw();
            const auto touch=[&](Uint32 type,int x,int y){SDL_Event e{};e.type=type;
                if(type==SDL_MOUSEMOTION){e.motion.which=SDL_TOUCH_MOUSEID;e.motion.x=x;e.motion.y=y;}
                else{e.button.which=SDL_TOUCH_MOUSEID;e.button.button=SDL_BUTTON_LEFT;e.button.x=x;e.button.y=y;}event(e);};
            pointerEnabled_=pointerTouch_=true;cursor_=0;settingsScroll_.clear();draw();
            const auto list=[&]{return pageView().listViews.at(0);};
            require(pageView().listViews.size()==1&&list().rows==int(GraphicsMenuRow::count)&&list().offset==0,"The Graphics list has no room to move");
            const int rowH=list().rowHeight,low=list().rect[1]+list().rect[3]-20;
            touch(SDL_MOUSEBUTTONDOWN,150,low);
            for(int i=1;i<=5;++i){shotClock_+=16;touch(SDL_MOUSEMOTION,150,low-10*i);}
            require(list().offset>30&&cursor_>0&&cursor_*rowH>=list().offset-rowH/2,"The list did not follow the finger with its cursor");
            const int row=cursor_;const auto kept=graphics_;
            touch(SDL_MOUSEBUTTONUP,150,low-50);
            require(roll_&&graphics_==kept&&page_==FrontPage::graphics,"The end of a drag was taken for a tap");
            const double let=list().offset;
            shotClock_+=100;rollStep();draw();require(list().offset>let&&cursor_>=row,"The list did not roll on");
            frame("graphics-roll");
            touch(SDL_MOUSEBUTTONDOWN,150,low);const double held=list().offset;
            shotClock_+=300;rollStep();require(roll_&&list().offset==held,"A touch did not stop the list");
            touch(SDL_MOUSEBUTTONUP,150,low);
            for(int i=0;i<200&&roll_;++i){shotClock_+=16;rollStep();}
            require(!roll_&&graphics_==kept,"The list did not come to rest");
            draw();const double rest=list().offset;require(std::fmod(rest,rowH)==0&&cursor_*rowH>=rest,"The list rests between two rows");
            touch(SDL_MOUSEBUTTONDOWN,150,low);touch(SDL_MOUSEBUTTONUP,150,low);
            require(cursor_>row||cursor_==int(GraphicsMenuRow::back)||!(graphics_==kept)||!notice_.empty(),"A tap after a drag did nothing");
            graphics_=keep;saveGraphics();applyLook();notice_.clear();
            if(page_!=FrontPage::graphics)openSettings(FrontPage::graphics);
            disarmPointer();pointerTouch_=false;SDL_SetWindowSize(window_,width,height);draw();
        }
        cursor_=int(GraphicsMenuRow::animations);
        for(int i=cursor_;i<int(GraphicsMenuRow::back);++i)key(SDLK_DOWN);
        key(SDLK_j);require(page_==FrontPage::options&&cursor_==8,"Graphics Back did not restore Options");
    }
    {
        key(SDLK_DOWN);key(SDLK_j);
        require(page_==FrontPage::gameData&&frontRows().back()=="Back","Game data did not open");
        frame("game-data");
        cursor_=int(frontRows().size())-1;key(SDLK_j);
        require(page_==FrontPage::options&&cursor_==9,"Game data Back did not restore Options");
    }
    key(SDLK_ESCAPE);
    require(page_==FrontPage::title&&more_,"Back did not restore the title options parent");
    key(SDLK_ESCAPE);
    require(!more_&&titleRow()==TitleRow::more,"More lost focus on Back");
    key(SDLK_DOWN);
    controls_.reset();saveBindings();pad_.clear();
    axis(SDL_CONTROLLER_AXIS_LEFTY,controllerStickDeadZone);
    require(cursor_==0,"Left stick drift moved title focus");
    axis(SDL_CONTROLLER_AXIS_LEFTY,controllerStickDeadZone+1);
    require(cursor_==1&&padPrompt_&&prompt(partyMenuControl)=="Y"&&prompt(shopModeControl)=="X",
        "Left stick or default controller prompts disagree with Windows");
    axis(SDL_CONTROLLER_AXIS_LEFTY,0);button(SDL_CONTROLLER_BUTTON_DPAD_UP);
    windowColors.preset=WindowPreset::seraph;
    require(windowColors.save(),"Could not restore the scratch color preferences");
    key(SDLK_RETURN);
    require(story_&&page_==FrontPage::game,"Keyboard could not start New Game");
    const auto beforeTitle=storyStateFingerprint(*story_);
    key(SDLK_F10);require(page_==FrontPage::game,"F10 still opens the pause menu");
    key(SDLK_p);require(page_==FrontPage::pause,"The pause menu did not open");
    key(SDLK_p);require(page_==FrontPage::game,"The pause key did not close the pause menu");
    button(SDL_CONTROLLER_BUTTON_START);require(page_==FrontPage::pause&&cursor_==0,"Start did not open the pause menu on Resume");
    for(int i=0;i<4;++i)key(SDLK_DOWN);
    key(SDLK_RETURN);require(page_==FrontPage::title&&story_,"Returning to title discarded the session");
    require(!audio_||titleAudio_,"Title could not share the parked session's audio device");
    button(SDL_CONTROLLER_BUTTON_A);button(SDL_CONTROLLER_BUTTON_A);
    require(intro_->ready()&&titleRow()==TitleRow::resume,"Resume must lead a suspended title");
    key(SDLK_RETURN);require(page_==FrontPage::game&&storyStateFingerprint(*story_)==beforeTitle,"Title Resume changed the running session");
    frame("opening");
    {
        // Game speed key: cycles 1x/2x/4x during play and shows the indicator.
        const auto keep=gameplay_.gameSpeed;const auto state=storyStateFingerprint(*story_);
        key(SDLK_g);require(gameplay_.gameSpeed==stepGameSpeed(keep,1),"Game speed key did not cycle");
        if(gameplay_.gameSpeed>1)frame("opening-speed");
        gameplay_.gameSpeed=keep;saveGameplay();
        require(storyStateFingerprint(*story_)==state,"Game speed key changed the game");
    }
    {
        // Fast-forward key: starts only where the dialogue on screen was seen, and toggles off.
        const auto state=storyStateFingerprint(*story_);
        key(SDLK_f);
        require(fastForward_.active()==fastForward_.available(*story_)||!fastForward_.active(),"Fast-forward started outside a seen scene");
        if(fastForward_.active()){key(SDLK_f);require(!fastForward_.active(),"Fast-forward key did not stop it");}
        notice_.clear();
        require(storyStateFingerprint(*story_)==state,"Fast-forward key changed the game");
    }
    if(!mobileAvailable()){
        key(SDLK_F1);
        require(!graphics_.mobile&&artworkNotice_=="No Mobile assets found. Export them with the launcher.","Artwork switch gave no notice without Mobile assets");
        artworkNoticeUntil_={};
    }
    if(!settings_.load.empty()){
        load(settings_.load);
        for(int i=0;i<240&&!nativeSaveBlocker(*story_).empty();++i)tick();
        const auto block=nativeSaveBlocker(*story_);
        if(!block.empty())throw std::runtime_error(block);
        const auto before=nativeRuntimeFingerprint(*story_);
        frame("field");
        const auto inspectedField=storyStateFingerprint(*story_);
        key(SDLK_F4);for(int i=0;i<4;++i)key(SDLK_DOWN);key(SDLK_RETURN);
        require(page_==FrontPage::storyInspector,"Story Inspector did not open");
        frame("story-inspector");
        key(SDLK_ESCAPE);key(SDLK_ESCAPE);
        require(page_==FrontPage::game&&storyStateFingerprint(*story_)==inspectedField,"Story inspection changed the game");
        key(SDLK_q);tick();
        button(SDL_CONTROLLER_BUTTON_Y);tick();
        // Where a word of the page is drawn, as a point of the 640x384 design.
        const auto wordAt=[&](const std::string& word){
            pointerEnabled_=false;draw();
            const auto view=partyView();const auto space=menuFrame().space;
            for(const auto& t:view.text)if(t.text==word){
                const auto at=layout_.panel.toDesign(space.originX+(t.x+12)*space.scale,space.originY+(t.y+t.height/2.0)*space.scale,UiAnchor::center);
                return std::array<int,2>{int(std::lround(at[0])),int(std::lround(at[1]))};
            }
            throw std::runtime_error("The page does not show "+word);
        };
        const auto menuReady=[&]{return story_->fieldMenu.active()&&story_->fieldMenu.state.view().i32(4)==1;};
        for(int i=0;i<35&&!menuReady();++i)tick();
        require(menuReady(),"Controller did not open the party menu");
        frame("party");
        const auto exactMenu=storyStateFingerprint(*story_);
        key(SDLK_F4);key(SDLK_DOWN);key(SDLK_RETURN);
        require(fs::is_regular_file(sessionPath())&&readNativeSave(sessionPath()).suspend.has_value(),"Exact session was not saved");
        key(SDLK_ESCAPE);
        button(SDL_CONTROLLER_BUTTON_B);tick();
        for(int i=0;i<35&&story_->fieldMenu.active();++i)tick();
        require(!story_->fieldMenu.active(),"Controller did not close the party menu before resuming");
        key(SDLK_F4);key(SDLK_DOWN);key(SDLK_DOWN);key(SDLK_RETURN);
        require(page_==FrontPage::game&&paused_&&story_->fieldMenu.active()&&storyStateFingerprint(*story_)==exactMenu,
            "Exact session did not restore the open party menu");
        key(SDLK_p);
        {
            draw();
            const auto tap=[&](int x,int y){
                if(!pointerEnabled_)click(x,y);
                click(x,y);
            };
            {const auto at=wordAt(oneLine(story_->battleSystemMessage(30)));tap(at[0],at[1]);}
            const auto menu=story_->fieldMenu.state.view();
            for(int i=0;i<12&&menu.i32(0x10)!=8;++i)tick();
            require(menu.i32(0x10)==8,"Party Config did not open");
            frame("config-game");
            if(audio_)for(int i=0;i<500&&audio_->loading();++i){SDL_Delay(5);audio_->pump(&story_->scene);}
            const auto fingerprint=storyStateFingerprint(*story_);
            const auto starts=audio_?audio_->channels()[0].starts:0;
            const auto samples=audio_?audio_->musicFramesPlayed():0;
            key(SDLK_e);
            require(page_==FrontPage::partyConfig&&!pauseAudio()&&frontRows().size()==9,"FFSeraph tab paused music or lost settings");
            frame("config-player");
            if(starts){
                for(int i=0;i<100&&audio_->musicFramesPlayed()==samples;++i)SDL_Delay(5);
                require(audio_->musicFramesPlayed()>samples,"Config tab silenced the live music mixer");
                std::cout<<"config_music_frames="<<samples<<"->"<<audio_->musicFramesPlayed()<<" starts="<<starts<<'\n';
            }
            button(SDL_CONTROLLER_BUTTON_LEFTSHOULDER);
            require(fieldPage()&&menu.i32(0x10)==8,"Left shoulder did not return to Game");
            button(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER);
            require(page_==FrontPage::partyConfig,"Right shoulder did not select FFSeraph");
            for(int i=0;i<3;++i)key(SDLK_DOWN);
            for(auto child:{FrontPage::display,FrontPage::controls,FrontPage::windowColors,FrontPage::gameplay,FrontPage::graphics,FrontPage::gameData}){
                const int row=cursor_;
                key(SDLK_RETURN);
                require(page_==child&&!pauseAudio(),"Config child paused music");
                button(SDL_CONTROLLER_BUTTON_B);
                require(page_==FrontPage::partyConfig&&cursor_==row&&!pauseAudio(),"Lost parent Config selection");
                key(SDLK_DOWN);
            }
            require(storyStateFingerprint(*story_)==fingerprint&&(!audio_||audio_->channels()[0].starts==starts),
                "Switching Config tabs changed gameplay or restarted music");
            for(const auto region:desktopParityRegions){
                SDL_SetWindowSize(window_,region.width,region.height);draw();
                const auto tab=[&](const char* name){
                    // Where the bar shows the tab now: the settings pages and the game's own Config page differ.
                    pointerEnabled_=true;draw();
                    const auto view=fieldPage()?partyView():pageView();const auto space=pageFrame().space;
                    const auto key=std::string(name)=="Game"?settingsTabKey:std::string(name)=="Boosts"?(fieldPage()?fieldMenuBoostTabKey:settingsTabKey+2):
                        fieldPage()?fieldMenuTabKey:settingsTabKey+1;
                    for(const auto& c:view.commands)if(c.key==key){
                        const auto at=layout_.panel.toDesign(space.originX+(c.rect[0]+c.rect[2]/2.0)*space.scale,
                            space.originY+(c.rect[1]+c.rect[3]/2.0)*space.scale,UiAnchor::center);
                        tap(int(std::lround(at[0])),int(std::lround(at[1])));
                        return;
                    }
                    throw std::runtime_error(std::string("No tab ")+name+" at "+std::to_string(region.width)+"x"+std::to_string(region.height));
                };
                tab("Boosts");if(!boostTab())throw std::runtime_error("Boosts tab hit test at "+std::to_string(region.width)+"x"+std::to_string(region.height)+" page "+std::to_string(int(page_)));
                tab("Game");
                if(!fieldPage()||menu.i32(0x10)!=8)throw std::runtime_error("Game tab hit test at "+std::to_string(region.width)+"x"+std::to_string(region.height)+" page "+std::to_string(int(page_)));
                tab("FFSeraph");
                require(page_==FrontPage::partyConfig,"FFSeraph tab hit test");
            }
            const auto music=activeSoundtrack();
            key(SDLK_RIGHT);require(activeSoundtrack()!=music,"Soundtrack setting disagrees with the save");
            key(SDLK_LEFT);require(activeSoundtrack()==music,"Soundtrack restoration failed");
            {
                // Boosts, the third tab, with a game running: a gift asks first, then happens once.
                key(SDLK_e);require(boostTab()&&!pauseAudio()&&int(frontRows().size())==int(BoostMenuRow::back),"The Boosts tab did not follow FFSeraph");
                frame("config-boosts");
                const auto untouched=storyStateFingerprint(*story_);
                for(int i=0;i<int(BoostMenuRow::giftGil);++i)key(SDLK_DOWN);
                key(SDLK_RETURN);require(boostAsk_&&boostAnswer_==1,"A gift did not ask first");
                frame("config-gift");
                key(SDLK_RETURN);require(!boostAsk_&&storyStateFingerprint(*story_)==untouched,"No still gave the gift");
                key(SDLK_e);require(fieldPage()&&menu.i32(0x10)==8,"The Boosts tab did not lead back to Game");
                key(SDLK_q);require(boostTab()&&cursor_==int(BoostMenuRow::giftGil),"Left of Game is not Boosts, or its row was lost");
                key(SDLK_q);require(page_==FrontPage::partyConfig,"Left of Boosts is not FFSeraph");
            }
            key(SDLK_q);key(SDLK_e);
            button(SDL_CONTROLLER_BUTTON_B);
            for(int i=0;i<12&&menu.i32(0x10)!=0;++i)tick();
            require(fieldPage()&&menu.i32(0x10)==0&&!pauseAudio(),"Back did not return to party commands");
        }
        const auto itemsWord=oneLine(story_->battleSystemMessage(25));
        for(const auto region:desktopParityRegions){
            SDL_SetWindowSize(window_,region.width,region.height);draw();
            const auto [x,y]=wordAt(itemsWord);
            const auto menu=story_->fieldMenu.state.view();
            const int initial=menu.i32(0x20);
            click(x,y);
            require(menu.i32(0x10)==0&&menu.i32(0x20)==initial,"First field-menu click activated an entry");
            point(SDL_MOUSEMOTION,x,y);
            require(menu.i32(0x20)==2,"Mouse did not focus Items in the adaptive party menu");
            key(SDLK_UP);tick();
            require(menu.i32(0x20)!=2,"Keyboard could not retake the party menu");
            point(SDL_MOUSEMOTION,x,y);
            require(menu.i32(0x20)!=2,"Mouse drift moved the party menu after keyboard input");
        }
        const auto [itemX,itemY]=wordAt(itemsWord);
        click(itemX,itemY);click(itemX,itemY);
        for(int i=0;i<12&&story_->fieldMenu.state.view().i32(0x10)!=3;++i)tick();
        require(story_->fieldMenu.state.view().i32(0x10)==3,"Clicking Items did not open the inventory");
        frame("mouse-items");
        click(itemX,itemY,UiFamily::panel,UiAnchor::center,SDL_BUTTON_RIGHT);tick();
        for(int i=0;i<12&&story_->fieldMenu.state.view().i32(0x10)!=0;++i)tick();
        require(story_->fieldMenu.state.view().i32(0x10)==0,"Right-click did not return from Items");
        button(SDL_CONTROLLER_BUTTON_B);tick();
        for(int i=0;i<35&&story_->fieldMenu.active();++i)tick();
        require(!story_->fieldMenu.active(),"Controller did not close the party menu");
        for(int i=0;i<60&&!nativeSaveBlocker(*story_).empty();++i)tick();
        const auto afterMenu=nativeSaveBlocker(*story_);
        if(!afterMenu.empty())throw std::runtime_error(afterMenu);
        const auto saved=nativeRuntimeFingerprint(*story_);
        settings_.saveDir=settings_.smoke/("saves-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
        const int slot=story_->debugProfile?debugSaveSlot:0;
        // The Save list as the party menu's Save opens it (the F5 key is gone).
        files(FrontPage::save);
        if(page_!=FrontPage::save)throw std::runtime_error("Native Save list did not open. "+notice_);
        cursor_=slot;
        frame("save-list");
        key(SDLK_RETURN);require(page_==FrontPage::game&&fs::is_regular_file(slotPath(slot)),"Native Save did not write the selected slot");
        key(SDLK_F6);require(page_==FrontPage::game,"F6 still opens the Load list");
        key(SDLK_p);require(page_==FrontPage::pause,"The pause menu did not open");
        key(SDLK_DOWN);key(SDLK_RETURN);require(page_==FrontPage::load,"Native Load list did not open from the pause menu");
        cursor_=slot;
        require(summaries_[slot].save.has_value()&&saveLocations_&&
            saveLocations_->name(1005)=="Crystal Temple 5F","Native save file did not use the shared map catalog");
        frame("load-list");
        key(SDLK_RETURN);require(page_==FrontPage::overwrite&&confirmingLoad_,"Native Load did not ask for confirmation");
        frame("load-confirmation");
        key(SDLK_RETURN);require(page_==FrontPage::game,"Native Load could not open the selected slot");
        require(nativeRuntimeFingerprint(*story_)==saved,"Native save reload changed persistent state");
#ifdef SERAPH_LAN_SAVE_TRANSFER
        if(slot==0){
            const auto existing=readNativeSaveTransfer(slotPath(slot));
            auto incoming=decodeNativeSaveTransfer(existing);
            incoming.kind=NativeSaveKind::quick;
            --incoming.savedAt;
            const auto bytes=encodeNativeSave(incoming);
            open(FrontPage::saveTransfer);
            lanReceive(bytes);
            require(cursor_==1&&!fs::exists(slotPath(1)),"Save Transfer did not select the first empty slot");
            require(lanIncomingCard_&&lanIncomingCard_->save&&lanIncomingCard_->location==summaries_[slot].location&&
                    lanCards_.size()==lanSlots_.size()&&lanCards_[0].save&&!lanCards_[1].save,
                    "Save Transfer did not describe the received save and the slots like Load Game");
            frame("save-transfer-received");
            key(SDLK_UP);key(SDLK_RETURN);
            require(lanPage_==LanPage::overwrite&&cursor_==1&&readNativeSaveTransfer(slotPath(slot))==existing,
                    "Save Transfer overwrote a slot before confirmation");
            frame("save-transfer-replace");
            key(SDLK_RETURN);
            require(lanPage_==LanPage::destination,"Save Transfer did not return to slot choice");
            key(SDLK_DOWN);key(SDLK_RETURN);
            const auto copied=readNativeSave(slotPath(1));
            require(copied.kind==NativeSaveKind::normal&&copied.savedAt==incoming.savedAt&&
                    nativePersistentFingerprint(copied)==nativePersistentFingerprint(incoming),
                    "Save Transfer changed the persistent state of the received copy");
            require(readNativeSaveTransfer(slotPath(slot))==existing,"Save Transfer changed the source file");
            require(!lanIncomingCard_,"Save Transfer kept the received card after saving");
            lanBack();lanFiles(true);
            require(lanPage_==LanPage::source&&lanSlots_.size()==2&&lanCards_.size()==2&&lanCards_[1].save,
                    "Save Transfer's send list did not show the saved files as cards");
            frame("save-transfer-source");
            // The sending page keeps the chosen save in view (no network here).
            lanSendingCard_=lanCards_[0];lanSending_=true;lanStatus_={};lanStatus_.code="1234 5678";
            lanStatus_.phase=LanSavePhase::pairing;lanPage(LanPage::network);
            frame("save-transfer-sending");
            lanBack();
            require(lanPage_==LanPage::menu&&!lanSendingCard_,"Save Transfer kept the sending card after Back");
            key(SDLK_ESCAPE);
            open(FrontPage::game);
            require(nativeRuntimeFingerprint(*story_)==saved,"Installing a copy changed the live party");
        }
#endif
        require(capture_!=nullptr,"Automatic recovery was unavailable");
        for(int i=0;i<240&&!nativeSaveBlocker(*story_).empty();++i)tick();
        for(int i=0;i<3;++i)tick();
        capture_->flush();
        const auto recovery=latestNativeRecovery(reports(),identity());
        require(recovery.has_value(),"No safe field recovery checkpoint was produced");
        const auto recoveryMap=readNativeSave(*recovery).map;
        require(resumeTarget()==recovery,"Resume on launch did not choose the newest checkpoint over older game files");
        const std::string stopReason="SDL smoke display stop";
        const auto beforeStop=storyStateFingerprint(*story_);
        stop(Unsupported(stopReason),StoryStopKind::display);
        capture_->flush();
        {
            // What a player sees (Developer mode off): a friendly page, no debug tools.
            playerView_=true;
            require(page_==FrontPage::title&&frontRows()==std::vector<std::string>{"Continue","Title"}&&stopRecovery_,
                "The player stop page is not Continue / Title with a recovery ready");
            frame("stop-player");
            key(SDLK_F4);require(page_==FrontPage::title,"F4 opened Debug Tools outside Developer mode");
            playerView_=false;
        }
        key(SDLK_F4);require(page_==FrontPage::debug,"Debug Tools did not open from the stopped session");
        key(SDLK_RETURN);require(page_==FrontPage::stopHistory,"Stop History did not open");
        require(std::any_of(stops_.begin(),stops_.end(),[&](const auto& entry){return entry.reason==stopReason;}),
            "Stop History did not show the shared capture bundle");
        frame("stop-history");
        key(SDLK_RETURN);
        require(page_==FrontPage::game&&paused_&&storyStateFingerprint(*story_)==beforeStop,
            "Stop History did not restore the exact native prefix");
        key(SDLK_F4);for(int i=0;i<3;++i)key(SDLK_DOWN);key(SDLK_RETURN);
        require(page_==FrontPage::game&&!stopped_&&story_->mapId==recoveryMap,"Debug recovery did not restore the saved field");
        {
            // Save anywhere: off a save point the save returns to the very spot.
            load(settings_.load);paused_=false;
            for(int i=0;i<240&&!nativeSaveBlocker(*story_).empty();++i)tick();
            gameplay_.boosts.values[StoryBoosts::saveAnywhere]=1;tick();
            require(story_->assists.used&&story_->battlePersistent.boosts.on(StoryBoosts::saveAnywhere),"A boost did not reach the game");
            button(SDL_CONTROLLER_BUTTON_Y);tick();
            for(int i=0;i<35&&!menuReady();++i)tick();
            require(menuReady()&&story_->fieldMenu.saveAllowed,"Save anywhere did not open the Save command");
            std::cout<<"save_anywhere map="<<story_->mapId<<" by_boost="<<story_->fieldMenu.saveBoost<<'\n';
            const auto where=[&]{const auto& a=story_->actors->at(unsigned(story_->lookActorSlot));
                return std::array<int,3>{int(story_->mapId),int(a[FieldActor::pixelX]),int(a[FieldActor::pixelY])};};
            const auto place=where();const auto file=slotPath(2);
            {const auto at=wordAt(oneLine(story_->battleSystemMessage(32)));click(at[0],at[1]);click(at[0],at[1]);}
            for(int i=0;i<12&&page_!=FrontPage::save;++i)tick();
            require(page_==FrontPage::save,"The party menu's Save did not open the save list");
            cursor_=2;key(SDLK_RETURN);
            if(!fs::is_regular_file(file))throw std::runtime_error("Save anywhere did not write its slot. "+notice_);
            if(story_->fieldMenu.saveBoost)require(readNativeSave(file).fieldResume.has_value(),"A save off a save point kept no exact place");
            load(file);
            require(page_==FrontPage::game&&where()==place&&story_->battlePersistent.boosts.on(StoryBoosts::saveAnywhere),
                "A save made anywhere did not return to its place");
            gameplay_.boosts={};paused_=false;tick();
        }
        {
            // A shop: Buy, Sell and Exit are entries above the list.
            load(settings_.load);paused_=false;
            for(int i=0;i<240&&!nativeSaveBlocker(*story_).empty();++i)tick();
            standInShop("shop");
            const auto& shop=*story_->fieldShop;
            const auto press=[&](SDL_Keycode code){key(code);tick();tick();};
            const int count=int(shop.rows.size());
            tick();draw();
            require(shopCommand_<0&&shop.cursor==0&&count>3,"The shop did not open on its first offer");
            press(SDLK_DOWN);require(shop.cursor==1&&shopCommand_<0,"Down did not move in the shop");
            press(SDLK_UP);press(SDLK_UP);require(shop.cursor==0&&shopCommand_==0,"Up from the first offer did not reach Buy");
            frame("shop-command");
            press(SDLK_RIGHT);press(SDLK_RIGHT);require(shopCommand_==2,"Right did not reach Exit");
            press(SDLK_RIGHT);press(SDLK_DOWN);require(shopCommand_<0&&shop.cursor==0,"Down from Buy did not land on the first offer");
            press(SDLK_UP);press(SDLK_UP);require(shopCommand_<0&&shop.cursor==count-1,"Up from Buy did not land on the last offer");
            press(SDLK_DOWN);require(shopCommand_==0,"Down from the last offer did not reach Buy");
            press(SDLK_UP);require(shopCommand_<0&&shop.cursor==count-1,"Up did not go back to the last offer");
            press(SDLK_DOWN);press(SDLK_DOWN);require(shopCommand_<0&&shop.cursor==0,"Down through Buy did not land on the first offer");
            press(SDLK_UP);press(SDLK_RIGHT);press(SDLK_RETURN);
            require(shop.selling()&&shopCommand_<0,"Sell did not open the bag");
            frame("shop-sell");
            press(SDLK_UP);press(SDLK_LEFT);press(SDLK_RETURN);require(!shop.selling(),"Buy did not return to the offers");
            press(SDLK_RETURN);
            if(shop.phase==FieldShop::Phase::buyItem){
                press(SDLK_RIGHT);frame("shop-quantity");
                // The question's own buttons answer a tap.
                pointerEnabled_=true;draw();
                const auto space=menuFrame().space;const auto view=shopView();
                const auto tapKey=[&](std::uint32_t wanted){
                    for(std::size_t i=view.commands.size();i-->0;)if(const auto& c=view.commands[i];c.key==wanted){
                        const auto at=layout_.panel.toDesign(space.originX+(c.rect[0]+c.rect[2]/2.0)*space.scale,space.originY+(c.rect[1]+c.rect[3]/2.0)*space.scale,UiAnchor::center);
                        click(int(std::lround(at[0])),int(std::lround(at[1])));return;
                    }
                    throw std::runtime_error("The shop's question has no button for this");
                };
                frame("shop-quantity-touch");
                const int gil=story_->scene.money->wallets.at(story_->scene.money->side),total=shop.total;
                tapKey(0x100000U);tick();tick();
                require(story_->scene.money->wallets.at(story_->scene.money->side)==gil-total,"The Buy button did not buy");
            }
            press(SDLK_BACKSPACE);for(int i=0;i<4&&shop.phase!=FieldShop::Phase::buy;++i)tick();
            pointerEnabled_=false;
            while(story_->fieldShopOpen()&&shop.cursor>0)press(SDLK_UP);
            if(story_->fieldShopOpen()){
                press(SDLK_UP);press(SDLK_LEFT);require(shopCommand_==2,"Left from Buy did not wrap to Exit");
                press(SDLK_RETURN);
            }
            require(!story_->fieldShopOpen(),"Exit did not leave the shop");
        }
        if(story_->canOpenFieldMenu()&&story_->map.optionDc33&&story_->resources.miniMap()){
            // The World Map of the map button: real names, the tabs, a tap
            // on a row, and nothing of it in the game's own state.
            const auto field=storyStateFingerprint(*story_);
            const auto press=[&](SDL_Keycode code){key(code);tick();tick();};
            key(SDLK_m);require(map_.has_value(),"The map button did not open the World Map");
            for(int tab=0;tab<2;++tab){
                press(tab?SDLK_RIGHT:SDLK_LEFT);draw();
                require(map_->tab==tab,"The World Map did not change its list");
                for(const auto& place:map_->places)if(place.kind==FieldWorldMap::tabKind(tab))
                    require(!worldPlaceName(place).empty(),"A place on the World Map has no name");
                if(map_->list.size()<2)continue;
                const int from=map_->selection;press(SDLK_DOWN);require(map_->selection==from+1,"Down did not walk the places");
                if(!map_->selection)press(SDLK_DOWN);
                frame(tab?"world-map-dungeons":"world-map-towns");
                pointerEnabled_=true;const auto view=mapView(*map_);
                pointMap({view.members[0].rect[0]+20.0,view.members[0].rect[1]+4.0},true);
                require(map_->selection==0,"A tap did not choose a place");pointerEnabled_=false;
            }
            key(SDLK_BACKSPACE);require(!map_&&storyStateFingerprint(*story_)==field,"The World Map changed the game");
        }
        std::cout<<"field_start="<<before<<" native_reload="<<saved<<'\n';
        return 0;
    }else{
        const std::set<unsigned> confirm{533,700,800,1360,2000,2200,3000,3200,3600,3800,4000,4200};
        bool drewBattleEntry=false;int typedPages=0;
        for(unsigned i=0;i<4498;++i){
            if(confirm.count(i)){
                // The name screen: Start jumps to Done, Confirm accepts the default.
                if(story_->scene.nameInput.active){
                    require(nameScreen_.cursor==0,"The name screen did not open on its first letter");
                    button(SDL_CONTROLLER_BUTTON_DPAD_LEFT);
                    require(story_->scene.nameInput.active&&nameScreen_.cursor==nameGridColumns-1,
                        "Left on the name grid's first letter did not wrap, or closed the screen");
                    button(SDL_CONTROLLER_BUTTON_START);
                    require(nameScreen_.cursor==nameScreen_.cells()-1,"Start did not jump to Done on the name screen");
                }
                key(SDLK_RETURN);
            }
            tick();
            if(!typedPages&&typed_.typing()&&typed_.limit()>4){
                // The first press completes a page being typed; the game does not see it.
                const auto page=textPage();
                frame("dialogue-typing");
                key(SDLK_RETURN);tick();++i;
                require(!typed_.typing()&&textPage().id==page.id,"Confirm skipped a page that was still being typed");
                frame("dialogue-typed");++typedPages;
            }
            if(battle()&&!drewBattleEntry){
                require(story_->battle.view().i32(0x6de8)==0&&!story_->resources.battleBackground(),
                    "Opening specimen missed the frame before InitBtl installs its background");
                frame("battle-entry");
                drewBattleEntry=true;
            }
        }
        require(typedPages>0,"The opening's dialogue was not typed out");
        require(drewBattleEntry,"Opening specimen never drew the battle entry frame");
    }
    for(int i=0;i<600&&(!battle()||!story_->battleMenuPointable());++i)tick();
    require(battle()&&story_->battleMenuPointable(),"Retail battle never opened its command menu");
    for(int i=0;i<5;++i)tick();
    frame("battle");
    const auto inspectedBattle=storyStateFingerprint(*story_);
    key(SDLK_F4);for(int i=0;i<5;++i)key(SDLK_DOWN);key(SDLK_RETURN);
    require(page_==FrontPage::battleInspector&&!revealEnemies_,"Battle Inspector did not open with enemy details hidden");
    frame("battle-inspector");
    key(SDLK_RETURN);require(revealEnemies_,"Battle Inspector could not reveal enemy details");
    key(SDLK_ESCAPE);key(SDLK_ESCAPE);
    require(page_==FrontPage::game&&storyStateFingerprint(*story_)==inspectedBattle,"Battle inspection changed the game");
    if(overlay_&&!overlay_->empty()){
        const bool initial=graphics_.mobile;
        key(SDLK_F1);require(graphics_.mobile!=initial&&(!graphics_.mobile||graphics_.categories),"Artwork switch did not activate the imported profile");
        frame("battle-artwork");
        key(SDLK_F1);require(graphics_.mobile==initial,"Artwork switch did not restore the initial profile");
    }
    require(quickAvailable(),"Battle commands unavailable for the quick menu");
    button(SDL_CONTROLLER_BUTTON_X);require(quick_==0,"The map button did not open Auto / Run");
    frame("battle-quick");
    click(battleQuickBox[0]+15,battleQuickBox[1]+15,UiFamily::panel,UiAnchor::topLeft,SDL_BUTTON_RIGHT);
    require(quick_==0,"First click activated Auto / Run");
    click(battleQuickBox[0]+15,battleQuickBox[1]+15,UiFamily::panel,UiAnchor::topLeft,SDL_BUTTON_RIGHT);
    require(quick_==-1,"Right-click did not close Auto / Run");
    // The mouse checks use the game window, so the battle windows stay on it.
    const bool secondWindows=std::exchange(graphics_.statusScreen,false);
    for(const auto region:desktopParityRegions){
        SDL_SetWindowSize(window_,region.width,region.height);draw();
        const auto item=battleRow(0,1),attack=battleRow(0,0);
        const int x=item[0]+item[2]/2,y=item[1]+item[3]/2;
        if(!pointerEnabled_)click(x,y,UiFamily::overlay,UiAnchor::bottom);
        point(SDL_MOUSEMOTION,x,y,UiFamily::overlay,UiAnchor::bottom);tick();
        require(story_->battleControls.rows[0].cursor==1,"Battle mouse hover missed the drawn Item row");
        SDL_Event wheel{};wheel.type=SDL_MOUSEWHEEL;wheel.wheel.y=1;event(wheel);tick();
        require(story_->battleControls.rows[0].cursor==0,"Battle wheel did not move the command highlight");
        key(SDLK_DOWN);tick();
        point(SDL_MOUSEMOTION,attack[0]+attack[2]/2,attack[1]+attack[3]/2,UiFamily::overlay,UiAnchor::bottom);tick();
        require(story_->battleControls.rows[0].cursor==1,"Mouse drift stole the active battle highlight");
        key(SDLK_UP);tick();
    }
    const auto attack=battleRow(0,0);
    const int attackX=attack[0]+attack[2]/2,attackY=attack[1]+attack[3]/2;
    click(attackX,attackY,UiFamily::overlay,UiAnchor::bottom);
    require(!story_->pendingBattlePointer(),"Activation click queued a battle action");
    click(attackX,attackY,UiFamily::overlay,UiAnchor::bottom);tick();
    for(int i=0;i<30&&!story_->battle.view().u8(0x7c4c);++i)tick();
    require(story_->battle.view().u8(0x7c4c),"Attack did not open targeting");
    frame("battle-target");
    bool foundEnemy=false;
    for(const auto& [slot,box]:drawnBattleActors_)if(slot>=5){
        const Point physical{layout_.battle.physicalX((box.left+box.right)/2),
            layout_.battle.physicalY((box.top+box.bottom)/2)};
        const auto index=battleList();require(index.has_value(),"Target list is missing");
        if(battleHit(physical,*index)!=std::pair{7,int(slot)})continue;
        const auto design=layout_.overlay.toDesign(physical[0],physical[1],UiAnchor::center);
        const int x=int(std::lround(design[0])),y=int(std::lround(design[1]));
        point(SDL_MOUSEMOTION,x,y,UiFamily::overlay);
        const auto& pending=story_->pendingBattlePointer();
        require(pending&&pending->list==7&&pending->row==int(slot)&&!pending->pick,"Mouse hover did not resolve the rendered enemy");
        tick();
        require(story_->battle.view().u8(0x7c4c),"Hover on the enemy submitted the action");
        click(x,y,UiFamily::overlay,UiAnchor::center,SDL_BUTTON_RIGHT);tick();
        foundEnemy=true;break;
    }
    require(foundEnemy,"No visible enemy was available for the mouse test");
    for(int i=0;i<60&&story_->battle.view().u8(0x7c4c);++i)tick();
    require(!story_->battle.view().u8(0x7c4c),"Right-click did not cancel targeting");
    graphics_.statusScreen=secondWindows;
    if(second_&&secondWindows){
        draw();drawSecondScreen();
        require(strip_&&secondListPlace_,"The battle windows were not drawn on the second screen");
    }
    key(SDLK_p);const auto paused=story_->frame;tick();
    require(page_==FrontPage::pause&&story_->frame==paused,"The pause menu did not open in battle or did not hold the story clock");
    button(SDL_CONTROLLER_BUTTON_START);tick();
    require(page_==FrontPage::game&&story_->frame>paused,"Controller Start did not close the pause menu and resume the story clock");
    const auto autoBefore=story_->battle.autoOn();
    key(SDLK_m);key(SDLK_RETURN);
    require(story_->battle.autoOn()!=autoBefore,"Keyboard Auto did not reach the battle scheduler");
    key(SDLK_m);key(SDLK_RETURN);
    require(story_->battle.autoOn()==autoBefore,"Auto could not be turned off again");
    if(!story_->battle.autoOn()){key(SDLK_m);key(SDLK_RETURN);}
    for(int i=0;i<1500&&battle();++i){
        if(i%12==0&&!story_->battleMenuPointable())key(SDLK_RETURN);
        tick();
        draw();
    }
    require(!battle()&&page_==FrontPage::game&&!stopped_,"Opening battle did not complete and return to the field");
    frame("battle-field-return");
    std::ostringstream summary;
    summary<<"desktop_smoke frame="<<story_->frame<<" map="<<story_->mapId<<" state="<<storyStateFingerprint(*story_);
    {
        // Help, opened by hand: every line of a topic can be read with
        // buttons and with a finger, and the web link does not stop the game.
        auto& help=story_->scene.helpInput;
        const auto press=[&](SDL_Keycode code){key(code);tick();tick();};
        help.set(0,0,true,story_->scene.helpCatalog);help.open();for(int i=0;i<8;++i)tick();
        press(SDLK_DOWN);press(SDLK_DOWN);require(help.column==2&&help.current==1,"Down did not walk the Help topics");
        frame("help-topics");
        press(SDLK_RETURN);tick();require(helpReading(),"Confirm did not open a Help topic");
        frame("help-text");
        const auto lines=[&]{return helpView().listViews.at(0);};
        const int last=lines().rows-lines().visible;
        if(last>0){
            press(SDLK_DOWN);require(helpTop_==1,"Down did not read on");press(SDLK_UP);require(helpTop_==0,"Up did not read back");
            for(int i=0;i<60&&helpTop_<last;++i)press(SDLK_RIGHT);
            require(helpTop_==last&&helpReading(),"Right did not reach the end of the topic");
            for(int i=0;i<60&&helpTop_>0;++i)press(SDLK_LEFT);
            while(helpTop_<last&&helpReading())press(SDLK_RETURN);
        }
        require(helpReading(),"Confirm left the topic before its end");
        press(SDLK_RETURN);tick();require(!helpReading()&&help.active,"Confirm at the end did not go back to the topics");
        for(int i=0;i<20&&help.column!=14&&int(story_->scene.helpCatalog.columns.size())>14;++i)press(SDLK_UP);
        press(SDLK_RETURN);tick();require(!stopped_&&help.active&&!helpReading(),"The Help web link stopped the game");notice_.clear();
        press(SDLK_BACKSPACE);for(int i=0;i<12;++i)tick();require(!help.active,"Cancel did not close Help");
    }
    std::cout<<summary.str()<<'\n';
    return 0;
}
// Runs without retail data and writes only into a separate diagnostic directory.
int deviceCheck(SDL_Renderer* renderer,const fs::path& font,const fs::path& folder,
    const std::string& help,bool automatic){
    Canvas canvas(renderer,font);
    std::string storage="OK",audio="OK",input="Waiting for a controller button";
    try{
        const auto probe=folder/"storage-check.txt";
        replaceFileContents(probe,std::string("first\n"),{},"Device check");
        replaceFileContents(probe,std::string("second\n"),{true},"Device check");
        const auto read=[](const fs::path& path){
            std::ifstream stream(path,std::ios::binary);
            return std::string(std::istreambuf_iterator<char>(stream),{});
        };
        require(read(probe)=="second\n"&&read(replaceBackupPath(probe))=="first\n",
            "The write or its backup could not be read back.");
    }catch(const std::exception& e){storage=e.what();}

    std::shared_ptr<SdlPlayback> playback;
    std::unique_ptr<AudioOutput> output;
    try{
        check(SDL_InitSubSystem(SDL_INIT_AUDIO));
        output=createLinuxAudioOutput(playback);
        auto clip=std::make_shared<AudioClip>();
        clip->rate=48000;
        clip->channels=1;
        clip->samples.resize(4800);
        for(std::size_t i=0;i<clip->samples.size();++i)
            clip->samples[i]=std::int16_t((i/55)%2?700:-700);
        output->play(0,clip,false);
        for(int i=0;i<60&&!output->framesPlayed(0);++i)SDL_Delay(10);
        require(output->framesPlayed(0)>0,"The audio callback did not consume samples.");
    }catch(const std::exception& e){audio=e.what();}

    std::map<SDL_JoystickID,Owned<SDL_GameController,SDL_GameControllerClose>> pads;
    const auto connect=[&](int index){
        if(!SDL_IsGameController(index))return;
        Owned<SDL_GameController,SDL_GameControllerClose> pad(SDL_GameControllerOpen(index),SDL_GameControllerClose);
        if(pad)pads.insert_or_assign(SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pad.get())),std::move(pad));
    };
    for(int i=0;i<SDL_NumJoysticks();++i)connect(i);
    int w=0,h=0;
    check(SDL_GetRendererOutputSize(renderer,&w,&h));
    require(w>0&&h>0,"The device has no renderer output.");
    SDL_RendererInfo info{};
    check(SDL_GetRendererInfo(renderer,&info));
    const auto video=std::string(info.name?info.name:"SDL")+" "+std::to_string(w)+" x "+std::to_string(h);
    const auto report=[&]{
        const auto text="Video: "+video+"\nStorage: "+storage+"\nAudio callback: "+audio+
            "\nMapped controllers: "+std::to_string(pads.size())+"\nInput: "+input+"\n";
        std::cout<<text;
        try{replaceFileContents(folder/"report.txt",text,{},"Device report");}
        catch(const std::exception& e){std::cerr<<e.what()<<'\n';}
    };
    const auto draw=[&]{
        const double fit=std::min(w/double(width),h/double(height));
        const double scale=fit<1?fit:std::floor(fit);
        canvas.space((w-width*scale)/2,(h-height*scale)/2,scale,{0,0,w,h});
        canvas.clear();
        canvas.panel({24,24,592,336});
        canvas.text("FFSeraph device check",{42,44,556,28},18,accent,16);
        canvas.text(video,{42,92,556,24},14,ink,16);
        canvas.text("Storage and backup  "+std::string(storage=="OK"?"OK":"Failed"),{42,124,556,24},14,ink,16);
        canvas.text("Audio callback  "+std::string(audio=="OK"?"OK":"Failed"),{42,156,556,24},14,ink,16);
        canvas.text(input,{42,188,556,24},14,ink,16);
        canvas.paragraph(help,{42,227,556,70},12,muted);
        canvas.text("Start or Escape to exit",{42,313,556,24},14,ink,16);
    };
    draw();
    if(automatic){
        const SDL_Rect sample{w/2,h/2,1,1};
        std::uint32_t pixel=0;
        check(SDL_RenderReadPixels(renderer,&sample,SDL_PIXELFORMAT_RGBA8888,&pixel,4));
        require((pixel&0xffffff00U)!=0,"The diagnostic panel did not render.");
    }
    SDL_RenderPresent(renderer);
    report();
    if(automatic)return storage=="OK"&&audio=="OK"?0:1;

    SDL_Event event{};
    while(SDL_WaitEvent(&event)){
        if(event.type==SDL_QUIT||event.type==SDL_APP_TERMINATING||
            (event.type==SDL_KEYDOWN&&event.key.keysym.sym==SDLK_ESCAPE))break;
        if(event.type==SDL_CONTROLLERDEVICEADDED)connect(event.cdevice.which);
        if(event.type==SDL_CONTROLLERDEVICEREMOVED)pads.erase(event.cdevice.which);
        if(event.type==SDL_CONTROLLERBUTTONDOWN){
            const auto code=SDL_GameControllerButton(event.cbutton.button);
            const auto* name=SDL_GameControllerGetStringForButton(code);
            const auto bit=portableButton(event.cbutton.button);
            input=std::string("Controller button  ")+(bit?desktop::padButtonName(bit):name?name:"Unknown");
            report();
            if(code==SDL_CONTROLLER_BUTTON_START)break;
        }
        if(event.type==SDL_JOYBUTTONDOWN&&!pads.count(event.jbutton.which)){
            input="Unmapped joystick button  "+std::to_string(event.jbutton.button);
            report();
        }
        draw();
        SDL_RenderPresent(renderer);
    }
    return 0;
}
}
}

#ifdef __ANDROID__
// Runs FFSeraphActivity.requestGameData() (folder picker and copy) and waits
// for it. True when a package was copied; otherwise `why` says what happened.
bool androidImportGameData(std::string& why){
    auto* env=static_cast<JNIEnv*>(SDL_AndroidGetJNIEnv());
    auto activity=static_cast<jobject>(SDL_AndroidGetActivity());
    if(!env||!activity){why="The game data picker is unavailable.";return false;}
    const jclass type=env->GetObjectClass(activity);
    env->DeleteLocalRef(activity);
    const auto request=env->GetStaticMethodID(type,"requestGameData","()V");
    const auto state=env->GetStaticFieldID(type,"importState","I");
    const auto message=env->GetStaticFieldID(type,"importMessage","Ljava/lang/String;");
    if(!request||!state||!message){env->ExceptionClear();why="The game data picker is unavailable.";return false;}
    env->CallStaticVoidMethod(type,request);
    int result=1;
    while((result=env->GetStaticIntField(type,state))==1)SDL_Delay(100);
    if(result!=2){
        if(auto text=static_cast<jstring>(env->GetStaticObjectField(type,message))){
            const char* chars=env->GetStringUTFChars(text,nullptr);
            why=chars?chars:"";
            env->ReleaseStringUTFChars(text,chars);
            env->DeleteLocalRef(text);
        }
        if(why.empty())why="No game data was chosen.";
    }
    env->DeleteLocalRef(type);
    return result==2;
}
#endif
static int runGame(int argc,char** argv){
#ifdef __3DS__
    osSetSpeedupEnable(true);
#endif
    using namespace seraph;
    if(consoleFullscreen){
        // Retain startup and frame diagnostics in the game's folder even when
        // SDL's screen is unavailable.
        std::error_code ignored;
        fs::create_directories(platformDataFolder(),ignored);
        const auto deviceLog=platformDataFolder()/"ffseraph.log";
        if constexpr(consolePlatform()==ConsolePlatform::ps4){
            // OpenOrbis's freopen() reports success but keeps the old descriptor.
            static std::ofstream log(deviceLog,std::ios::binary);
            log<<std::unitbuf;
            if(log)std::cerr.rdbuf(log.rdbuf());
        }else if(!std::freopen(deviceLog.u8string().c_str(),"w",stderr))return 1;
        std::cerr<<"FFSeraph " SERAPH_RELEASE_VERSION "\n";
#if defined(__3DS__) || defined(__SWITCH__) || defined(__PS4__) || defined(__WIIU__) || defined(__PS3__)
        installConsoleCrashReport(deviceLog.u8string().c_str());
#endif
    }
    try{
        if(argc==2&&std::string(argv[1])=="--version"){std::cout<<SERAPH_RELEASE_VERSION<<'\n';return 0;}
        if(argc>1){
            const std::vector<fs::path> args(argv+1,argv+argc);
            if(const auto code=runGameDataPackageCommand(args,checkpointRuntime))return *code;
        }
        if(argc==4&&std::string(argv[1])=="--check-native-save-data"){
            const auto save=readNativeSave(argv[3]);const auto identity=storyGameDataIdentity(argv[2]);const auto data=identity.replayFingerprint();
            std::cout<<std::hex<<std::setfill('0')<<"{\"fingerprint\":\""<<std::setw(16)<<data<<"\",\"expected\":\""<<std::setw(16)<<save.gameData
                <<"\",\"content\":\""<<std::setw(16)<<*identity.content<<"\",\"expectedContent\":\""<<std::setw(16)<<save.gameDataContent.value_or(0)
                <<"\",\"matches\":"<<(nativeSaveGameDataCompatible(save,identity)?"true":"false")
                <<",\"exact\":"<<(save.gameData==data?"true":"false")<<",\"suspended\":"<<(save.suspend?"true":"false")
                <<",\"game\":"<<jsonText(save.game?save.game->title:"")<<",\"problem\":"<<jsonText(nativeSaveGameDataProblem(save,identity))<<"}\n";
            return 0;
        }
        const auto usage="FFSeraphGame [GAME_DATA] [--save-dir DIR] [--settings-dir DIR] [--load-save FILE] [--no-audio]\n"
            "FFSeraphGame --device-check DIR\n"
            "Without GAME_DATA the game uses an FFSeraph-data folder (from the launcher's Export for device...)\n"
            "beside the game or in the current folder, and keeps saves in saves/ next to it.\n";
        if(argc>=2&&std::string(argv[1])=="--help"){std::cout<<usage;return 0;}
        const bool automaticCheck=argc==3&&std::string(argv[1])=="--device-check";
        auto options=automaticCheck?Options{}:parse(argc,argv);
        std::optional<fs::path> probeFolder;
        std::string probeHelp;
        if(automaticCheck){
            probeFolder=fs::u8path(argv[2]);
            probeHelp="Automated check. No game data is used.";
        }
        if(consoleFullscreen&&!probeFolder){
            const auto root=platformDataFolder();
            std::error_code error;
            if(fs::is_regular_file(root/"device-check.enabled",error)){
                probeFolder=root/"device-check";
                probeHelp="Remove device-check.enabled from "+root.string()+" to start the game.";
            }
        }
        if(!probeFolder&&options.root.empty()){
            const std::unique_ptr<char,void(*)(void*)> executable(SDL_GetBasePath(),SDL_free);
            auto bases=deviceLayoutBases(executable?fs::u8path(executable.get()):fs::path());
#ifdef __ANDROID__
            // The app's own folder on shared storage, reachable over USB:
            // Android/data/<app id>/files.
            if(const char* external=SDL_AndroidGetExternalStoragePath())bases.insert(bases.begin(),fs::path(external));
#endif
            auto layout=findDeviceLayout(bases);
#ifdef __ANDROID__
            // No data yet: let the player pick the exported folder (copied into app storage).
            if(!layout){
                std::string why;
                if(androidImportGameData(why))layout=findDeviceLayout(bases);
                else if(!why.empty()){
                    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"FFSeraph",why.c_str(),nullptr);
                    return 1;
                }
            }
#endif
            if(!layout&&consoleFullscreen){
                const auto root=platformDataFolder();
                probeFolder=root/"device-check";
                probeHelp="Copy the exported FFSeraph-data folder into "+root.string()+" to start the game.";
            }else if(!layout){
                const auto message="No game data found. Copy the FFSeraph-data folder from the launcher's "
                    "Export for device... into:\n"+(bases.empty()?std::string("the game's folder"):bases.front().string());
                std::cerr<<message<<'\n'<<usage;
                SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"FFSeraph",message.c_str(),nullptr);
                return 1;
            }
            if(layout){
                options.root=layout->data;
                const auto card=gameCardBeside(options.root);
                if(!options.saveDirGiven){
                    options.saveDir=card?layout->base/"library"/card->game.id/"saves":layout->saves;
                    if(card&&options.settingsDir.empty())options.settingsDir=layout->base;
                }
                std::cerr<<"Game data: "<<layout->data.string()<<'\n';
            }
        }
        if(!probeFolder)try{options.card=gameCardBeside(options.root);}
        catch(const std::exception& error){
            // The launcher starts the game without a console: say it in a window.
            if(options.smoke.empty()&&options.shots.empty()&&options.matrix.empty()&&!std::getenv("SDL_VIDEODRIVER"))
                SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"FFSeraph",error.what(),nullptr);
            throw;
        }
#ifdef __ANDROID__
        SDL_SetHint(SDL_HINT_ACCELEROMETER_AS_JOYSTICK,"0"); // Phones are not controllers.
        SDL_SetHint(SDL_HINT_ORIENTATIONS,"LandscapeLeft LandscapeRight Portrait"); // Owner: both orientations.
#endif
        if(consoleFullscreen)SDL_SetMainReady();
        check(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_GAMECONTROLLER));
        const std::unique_ptr<void,void(*)(void*)> sdl(reinterpret_cast<void*>(1),[](void*){SDL_Quit();});
        if(!probeFolder&&!options.noAudio&&SDL_InitSubSystem(SDL_INIT_AUDIO)<0)
            std::cerr<<"Audio unavailable. "<<SDL_GetError()<<'\n';
        check(TTF_Init());
        const std::unique_ptr<void,void(*)(void*)> ttf(reinterpret_cast<void*>(1),[](void*){TTF_Quit();});
        // Android has no base path: the font is an APK asset, which SDL opens by name.
        const std::unique_ptr<char,void(*)(void*)> base(SDL_GetBasePath(),SDL_free);
        fs::path fontFile=base?fs::u8path(base.get())/"PixelMplus12-Regular.ttf":fs::path("PixelMplus12-Regular.ttf");
        if(consoleFullscreen){
            std::error_code fontError;
            if(consolePlatform()==ConsolePlatform::ps4)fontFile="/app0/PixelMplus12-Regular.ttf";
            if(consolePlatform()==ConsolePlatform::vita)fontFile="app0:/PixelMplus12-Regular.ttf";
            if(consolePlatform()==ConsolePlatform::wiiu)fontFile="/vol/content/PixelMplus12-Regular.ttf"; // the .wuhb bundle
            if(!fs::is_regular_file(fontFile,fontError))
                fontFile=platformDataFolder()/"PixelMplus12-Regular.ttf";
        }
        const auto title=(options.card?options.card->game.title+" - ":std::string{})+"FFSeraph "+checkpointRuntime;
        int windowWidth=1280,windowHeight=768;
#ifdef SERAPH_ROCKNIX_R36S
        if(options.matrix.empty()){
            windowWidth=640;
            windowHeight=480;
        }
#endif
        Uint32 windowFlags=SDL_WINDOW_RESIZABLE|SDL_WINDOW_ALLOW_HIGHDPI;
        if(consoleFullscreen){
            SDL_DisplayMode mode{};
            if(SDL_GetDesktopDisplayMode(0,&mode)==0&&mode.w>0&&mode.h>0){
                windowWidth=mode.w;
                windowHeight=mode.h;
            }else if(consolePlatform()==ConsolePlatform::vita){
                windowWidth=960;
                windowHeight=544;
            }else if(consolePlatform()==ConsolePlatform::nintendo3ds){
                windowWidth=400;
                windowHeight=240;
            }else{
                windowWidth=1280;
                windowHeight=720;
            }
            windowFlags=SDL_WINDOW_FULLSCREEN;
#ifdef __WIIU__
            if(!probeFolder)windowFlags|=SDL_WINDOW_WIIU_PREVENT_SWAP; // Desktop::showBothScreens()
#endif
        }
#ifdef __ANDROID__
        windowFlags|=SDL_WINDOW_FULLSCREEN;
#endif
        if(automaticCheck||!options.smoke.empty()||!options.matrix.empty())windowFlags|=SDL_WINDOW_HIDDEN;
        Owned<SDL_Window,SDL_DestroyWindow> window(checked(SDL_CreateWindow(title.c_str(),SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,
            options.shots.empty()?windowWidth:2400,options.shots.empty()?windowHeight:2400,
            windowFlags)),SDL_DestroyWindow);
        if(!consoleFullscreen)SDL_SetWindowMinimumSize(window.get(),width,height);
        SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY,"nearest");
#ifdef SERAPH_ROCKNIX_R36S
        if(!SDL_GetHint(SDL_HINT_RENDER_DRIVER))SDL_SetHint(SDL_HINT_RENDER_DRIVER,"opengles2");
        // SDL normally disables batching when a renderer is named explicitly.
        if(!SDL_GetHint(SDL_HINT_RENDER_BATCHING))SDL_SetHint(SDL_HINT_RENDER_BATCHING,"1");
#endif
        const auto* driver=SDL_GetHint(SDL_HINT_RENDER_DRIVER);
        const bool software=consolePlatform()==ConsolePlatform::nintendo3ds||consolePlatform()==ConsolePlatform::ps4||
            (driver&&std::string_view(driver)=="software");
        // These flip at the next picture of the TV instead of within one.
        const Uint32 accelerated=SDL_RENDERER_ACCELERATED|
            (consolePlatform()==ConsolePlatform::wiiu||consolePlatform()==ConsolePlatform::ps3||
             consolePlatform()==ConsolePlatform::xbox360?SDL_RENDERER_PRESENTVSYNC:0);
        auto* renderer=SDL_CreateRenderer(window.get(),-1,software?SDL_RENDERER_SOFTWARE:accelerated);
        if(!renderer&&!software){
            std::cerr<<"Accelerated renderer unavailable: "<<SDL_GetError()<<'\n';
            for(int index=0;index<SDL_GetNumRenderDrivers();++index){
                SDL_RendererInfo candidate{};
                if(SDL_GetRenderDriverInfo(index,&candidate)==0&&(candidate.flags&SDL_RENDERER_SOFTWARE)){
                    renderer=SDL_CreateRenderer(window.get(),index,SDL_RENDERER_SOFTWARE);
                    if(renderer)break;
                }
            }
        }
        Owned<SDL_Renderer,SDL_DestroyRenderer> render(checked(renderer),SDL_DestroyRenderer);
        SDL_RendererInfo renderInfo{};
        check(SDL_GetRendererInfo(render.get(),&renderInfo));
        std::cerr<<"SDL video="<<SDL_GetCurrentVideoDriver()<<" renderer="<<renderInfo.name
            <<" accelerated="<<bool(renderInfo.flags&SDL_RENDERER_ACCELERATED)<<'\n';
#ifdef SERAPH_ROCKNIX_R36S
        if(SDL_GL_GetCurrentContext()){
            using GetGlString=const unsigned char*(*)(unsigned);
            const auto getString=reinterpret_cast<GetGlString>(SDL_GL_GetProcAddress("glGetString"));
            constexpr unsigned glRenderer=0x1f01;
            if(const auto* gpu=getString?getString(glRenderer):nullptr)std::cerr<<"OpenGL renderer: "<<gpu<<'\n';
        }
#endif
        check(SDL_SetRenderDrawBlendMode(render.get(),SDL_BLENDMODE_BLEND));
        if(probeFolder)return deviceCheck(render.get(),fontFile,*probeFolder,probeHelp,automaticCheck);
        // The New 3DS touch screen (display 1), or a window that stands in
        // for it. Declared before the game so it outlives the game's canvas.
        Owned<SDL_Window,SDL_DestroyWindow> secondWindow(nullptr,SDL_DestroyWindow);
        Owned<SDL_Renderer,SDL_DestroyRenderer> secondRender(nullptr,SDL_DestroyRenderer);
        // The Wii U's TV and GamePad are two displays.
        if(consolePlatform()==ConsolePlatform::nintendo3ds||consolePlatform()==ConsolePlatform::wiiu||options.secondScreen){
            const bool console=consolePlatform()!=ConsolePlatform::none;
            auto flags=console?Uint32(SDL_WINDOW_FULLSCREEN):Uint32(0);
            if(!options.smoke.empty()||!options.shots.empty()||!options.matrix.empty())flags|=SDL_WINDOW_HIDDEN;
            int secondWidth=320,secondHeight=240;
#ifdef __WIIU__
            flags|=SDL_WINDOW_WIIU_GAMEPAD_ONLY|SDL_WINDOW_WIIU_PREVENT_SWAP;
            secondWidth=854;secondHeight=480;
#endif
            secondWindow.reset(SDL_CreateWindow("FFSeraph status",console?SDL_WINDOWPOS_UNDEFINED_DISPLAY(1):SDL_WINDOWPOS_CENTERED,
                console?SDL_WINDOWPOS_UNDEFINED_DISPLAY(1):SDL_WINDOWPOS_CENTERED,secondWidth,secondHeight,flags));
            if(secondWindow)secondRender.reset(SDL_CreateRenderer(secondWindow.get(),-1,software?SDL_RENDERER_SOFTWARE:accelerated));
            if(secondRender)check(SDL_SetRenderDrawBlendMode(secondRender.get(),SDL_BLENDMODE_BLEND));
            else std::cerr<<"Second screen unavailable: "<<SDL_GetError()<<'\n';
        }
        // On the heap: small handheld main stacks (M1).
        const auto desktop=std::make_unique<Desktop>(std::move(options),window.get(),render.get(),fontFile);
        if(secondRender)desktop->attachSecondScreen(secondWindow.get(),secondRender.get(),fontFile);
        const int code=desktop->run();
        desktop->wakeSecond();
        return code;
    }catch(const std::exception& error){
        std::cerr<<"FFSeraph. "<<error.what()<<'\n';return 1;
    }
}
int main(int argc,char** argv){return seraph::runGameThread(runGame,argc,argv);}
