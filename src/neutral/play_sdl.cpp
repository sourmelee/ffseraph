// Playing a game module in a window (docs/MODULES.md, M3b): the module's first
// map, walked by the first character of its party. Started without arguments,
// the program first lists the modules that lie beside it (shelf.h).
//
// This is a plain window of its own for now: whole-number scale, arrow keys,
// W A S D or a controller, Esc to leave. FFSeraph's display options, bindings
// and touch come when the game shell's window gets a door for the neutral core.
//
// Tab (Start on a controller) opens the module's menu (menu.h). Its pages are
// laid out as Dimensions' own (pages.h) and drawn on FFSeraph's canvas
// (paint_sdl.h) in the look the player chooses on the page Config: FFSeraph's
// three, or the module's own, with which a module that has one begins.
#include "play.h"
#include "battle_art.h"
#include "battle_page.h"
#include "battle_screen.h"
#include "command_line.h"
#include "look_ffseraph.h"
#include "menu.h"
#include "minimap.h"
#include "music_sdl.h"
#include "pages.h"
#include "paint_sdl.h"
#include "portraits.h"
#include "save.h"
#include "scenes.h"
#include "settings.h"
#include "speech.h"
#include "story_play.h"
#include "shelf.h"
#include "travel.h"
#include "walk.h"
#include "../audio_assets.h"
#include "../desktop_controls.h"
#include "../device_layout.h"
#include "../field_control.h"
#include "../frame_pacing.h"
#include "../image_assets.h"
#include "../presentation.h"
#include "../touch_pad.h"
#include "../ui_look.h"
#include <SDL.h>
#include <SDL_ttf.h>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <ctime>
#include <cstring>
#include <exception>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <map>
#include <memory>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace seraph::neutral {
namespace {
struct Sdl {
    Sdl(){if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_GAMECONTROLLER|SDL_INIT_EVENTS)!=0)throw std::runtime_error(std::string("The window could not be opened: ")+SDL_GetError());}
    ~Sdl(){SDL_Quit();}
};
template<class T,void(*Free)(T*)> using Owned=std::unique_ptr<T,void(*)(T*)>;

// Text in the reference font of FFSeraph, which lies beside the program: a
// 12-dot design, drawn at 12 dots and enlarged by whole numbers only.
class Words {
public:
    explicit Words(SDL_Renderer* renderer):renderer_(renderer),font_(nullptr,TTF_CloseFont){
        if(TTF_Init()!=0)return;
        started_=true;
        const std::unique_ptr<char,void(*)(void*)> base(SDL_GetBasePath(),SDL_free);
        const auto path=(base?std::filesystem::u8path(base.get()):std::filesystem::path("."))/"PixelMplus12-Regular.ttf";
        font_.reset(TTF_OpenFont(path.u8string().c_str(),12));
        if(font_)TTF_SetFontHinting(font_.get(),TTF_HINTING_MONO);
    }
    ~Words(){
        drawn_.clear();
        font_.reset();
        if(started_)TTF_Quit();
    }
    Words(const Words&)=delete;
    Words& operator=(const Words&)=delete;
    bool ready() const {return bool(font_);}
    int lineHeight() const {return font_?TTF_FontLineSkip(font_.get()):13;}
    int width(const std::string& text) const {
        int w=0,h=0;
        return font_&&TTF_SizeUTF8(font_.get(),text.c_str(),&w,&h)==0?w:0;
    }
    // At dot x, y of a picture that is shown `scale` times as large.
    void draw(const std::string& text,int x,int y,int scale,SDL_Color ink){
        if(!font_||text.find_first_not_of(' ')==std::string::npos)return;
        const auto key=std::to_string(int(ink.r)<<16|int(ink.g)<<8|int(ink.b))+":"+text;
        auto found=drawn_.find(key);
        if(found==drawn_.end()){
            if(drawn_.size()>600)drawn_.clear(); // lines come and go with every change in the menu
            Owned<SDL_Surface,SDL_FreeSurface> surface(TTF_RenderUTF8_Solid(font_.get(),text.c_str(),ink),SDL_FreeSurface);
            if(!surface)return;
            Line line{Owned<SDL_Texture,SDL_DestroyTexture>(SDL_CreateTextureFromSurface(renderer_,surface.get()),SDL_DestroyTexture),surface->w,surface->h};
            if(!line.texture)return;
            found=drawn_.emplace(key,std::move(line)).first;
        }
        const SDL_Rect to{x*scale,y*scale,found->second.width*scale,found->second.height*scale};
        SDL_RenderCopy(renderer_,found->second.texture.get(),nullptr,&to);
    }
private:
    struct Line {Owned<SDL_Texture,SDL_DestroyTexture> texture;int width,height;};
    SDL_Renderer* renderer_;
    bool started_=false;
    Owned<TTF_Font,TTF_CloseFont> font_;
    std::map<std::string,Line> drawn_;
};

// How the menu's windows are drawn: plainly, or in the module's own look
// (core/look.h) with its frame and its hand from icons/.
class Painter {
public:
    Painter(SDL_Renderer* renderer,const Module& module,const Look* look):renderer_(renderer),frame_(nullptr,SDL_DestroyTexture),hand_(nullptr,SDL_DestroyTexture){
        if(!look)return;
        look_=*look;
        frame_=picture(module,look->frame,nullptr,nullptr);
        int side=0;
        SDL_QueryTexture(frame_.get(),nullptr,nullptr,&side,nullptr);
        if(side!=2*look->corner+1)throw std::runtime_error("The module's icons/"+look->frame+".png is not the frame its table \"look\" describes.");
        hand_=picture(module,look->hand,&handWidth_,&handHeight_);
        if(!look->fill.empty())pattern_=pixels(module,look->fill);
        own_=true;
    }
    bool own() const {return own_;}
    int edge() const {return own_?look_.inset:1;} // dots of the frame at a window's side
    // Where words begin in a window, from its left edge: the hand needs room before them.
    int indent() const {return own_?look_.inset+handWidth_+3:14;}
    SDL_Color ink(bool heading,bool dim) const {
        const auto of=[](const Ink& c){return SDL_Color{c[0],c[1],c[2],255};};
        if(!own_)return dim?SDL_Color{176,184,216,255}:heading?SDL_Color{255,216,96,255}:SDL_Color{240,240,248,255};
        return of(dim?look_.dim:heading?look_.heading:look_.ink);
    }
    void words(Words& font,const std::string& text,int x,int y,int scale,bool heading=false,bool dim=false){
        if(own_&&look_.shadow)font.draw(text,x+1,y+1,scale,{(*look_.shadow)[0],(*look_.shadow)[1],(*look_.shadow)[2],255});
        font.draw(text,x,y,scale,ink(heading,dim));
    }
    // A window of width x height dots at x, y of a picture shown `scale` times as large, which begins at a place of the window.
    void box(int x,int y,int width,int height,int scale,int originX=0,int originY=0){
        if(!own_){
            const SDL_Rect whole{x*scale,y*scale,width*scale,height*scale},inner{(x+1)*scale,(y+1)*scale,(width-2)*scale,(height-2)*scale};
            SDL_SetRenderDrawColor(renderer_,232,232,240,255);
            SDL_RenderFillRect(renderer_,&whole);
            SDL_SetRenderDrawColor(renderer_,16,24,72,255);
            SDL_RenderFillRect(renderer_,&inner);
            return;
        }
        const int n=look_.corner,in=look_.inset;
        if(width<2*n+1||height<2*n+1)return;
        const SDL_Rect inside{originX+(x+in)*scale,originY+(y+in)*scale,(width-2*in)*scale,(height-2*in)*scale};
        SDL_RenderCopy(renderer_,filling(width-2*in,height-2*in),nullptr,&inside);
        const auto part=[&](int sx,int sy,int sw,int sh,int dx,int dy,int dw,int dh){
            const SDL_Rect from{sx,sy,sw,sh},to{originX+dx*scale,originY+dy*scale,dw*scale,dh*scale};
            SDL_RenderCopy(renderer_,frame_.get(),&from,&to);
        };
        part(n,0,1,n,x+n,y,width-2*n,n);part(n,n+1,1,n,x+n,y+height-n,width-2*n,n);       // along the top and the bottom
        part(0,n,n,1,x,y+n,n,height-2*n);part(n+1,n,n,1,x+width-n,y+n,n,height-2*n);     // down the sides
        part(0,0,n,n,x,y,n,n);part(n+1,0,n,n,x+width-n,y,n,n);
        part(0,n+1,n,n,x,y+height-n,n,n);part(n+1,n+1,n,n,x+width-n,y+height-n,n,n);
    }
    // The chosen line: the hand before its words, or a bar under them.
    void chosen(Words& font,int x,int y,int boxWidth,int line,int scale){
        if(own_){
            const SDL_Rect to{(x+look_.inset+1)*scale,(y+(line-handHeight_)/2)*scale,handWidth_*scale,handHeight_*scale};
            SDL_RenderCopy(renderer_,hand_.get(),nullptr,&to);
            return;
        }
        const SDL_Rect bar{(x+2)*scale,(y-1)*scale,(boxWidth-4)*scale,(line+1)*scale};
        SDL_SetRenderDrawColor(renderer_,56,80,176,255);
        SDL_RenderFillRect(renderer_,&bar);
        font.draw(">",x+6,y,scale,{255,255,255,255});
    }
private:
    static ImagePixels pixels(const Module& module,const std::string& name){
        try{return decodePngPortable(Bytes::load(module.folder/"icons"/(name+".png")));}
        catch(const std::exception&){throw std::runtime_error("The module's icons/"+name+".png is not there or is not a picture FFSeraph can read.");}
    }
    Owned<SDL_Texture,SDL_DestroyTexture> picture(const Module& module,const std::string& name,int* width,int* height){
        const auto image=pixels(module,name);
        Owned<SDL_Texture,SDL_DestroyTexture> made(SDL_CreateTexture(renderer_,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_STATIC,image.width,image.height),SDL_DestroyTexture);
        if(!made||SDL_UpdateTexture(made.get(),nullptr,image.rgba.data(),image.width*4)!=0)throw std::runtime_error(std::string("The picture could not be made: ")+SDL_GetError());
        SDL_SetTextureBlendMode(made.get(),SDL_BLENDMODE_BLEND);
        if(width)*width=image.width;
        if(height)*height=image.height;
        return made;
    }
    // The filling of a window, dot for dot: the look's pattern again and again, or from the four colours of its corners.
    SDL_Texture* filling(int width,int height){
        auto found=fillings_.find({width,height});
        if(found==fillings_.end()){
            if(fillings_.size()>24)fillings_.clear();
            std::vector<std::uint8_t> dots(std::size_t(width)*std::size_t(height)*4,255);
            const long long w=std::max(1,width-1),h=std::max(1,height-1);
            if(!pattern_.rgba.empty())for(int y=0;y<height;++y)for(int x=0;x<width;++x)for(std::size_t c=0;c<3;++c)
                dots[(std::size_t(y)*std::size_t(width)+std::size_t(x))*4+c]=pattern_.rgba[(std::size_t(y%pattern_.height)*std::size_t(pattern_.width)+std::size_t(x%pattern_.width))*4+c];
            else for(int y=0;y<height;++y)for(int x=0;x<width;++x)for(std::size_t c=0;c<3;++c){
                const long long top=look_.corners[0][c]*(w-x)+look_.corners[1][c]*x,bottom=look_.corners[2][c]*(w-x)+look_.corners[3][c]*x;
                dots[(std::size_t(y)*std::size_t(width)+std::size_t(x))*4+c]=std::uint8_t((top*(h-y)+bottom*y+w*h/2)/(w*h));
            }
            Owned<SDL_Texture,SDL_DestroyTexture> made(SDL_CreateTexture(renderer_,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_STATIC,width,height),SDL_DestroyTexture);
            if(!made||SDL_UpdateTexture(made.get(),nullptr,dots.data(),width*4)!=0)throw std::runtime_error(std::string("The picture could not be made: ")+SDL_GetError());
            found=fillings_.emplace(std::make_pair(width,height),std::move(made)).first;
        }
        return found->second.get();
    }
    SDL_Renderer* renderer_;
    Look look_;
    bool own_=false;
    ImagePixels pattern_; // of the filling; empty: the four colours
    Owned<SDL_Texture,SDL_DestroyTexture> frame_,hand_;
    int handWidth_=0,handHeight_=0;
    std::map<std::pair<int,int>,Owned<SDL_Texture,SDL_DestroyTexture>> fillings_;
};

// Every short sound of a module goes to one device with three voices: those of the menu, which the look names; those scenes ask for, rows of the table
// `effects`; and one of these that is heard again and again until it is told to end. In a voice the newest sound takes the place of the one before.
class Sounds {
public:
    explicit Sounds(const Module& module):module_(module){
        if(const auto* table=module.tables.find("effects"))if(const auto* file=table->find("file");file&&file->kind==ColumnKind::text)files_=file->texts;
    }
    ~Sounds(){
        if(device_)SDL_CloseAudioDevice(device_);
        if(started_)SDL_QuitSubSystem(SDL_INIT_AUDIO);
    }
    Sounds(const Sounds&)=delete;
    Sounds& operator=(const Sounds&)=delete;
    void open(const Look* look,bool tells=false){ // the menu's: the module's own, in every look; `tells`: a story brings sounds of its own
        if(!tells&&(!look||look->sounds.empty())&&std::all_of(files_.begin(),files_.end(),[](const std::string& f){return f.empty();}))return;
        if(SDL_InitSubSystem(SDL_INIT_AUDIO)!=0){say(SDL_GetError());return;}
        started_=true;
        want_.freq=44100;want_.format=AUDIO_S16SYS;want_.channels=2;want_.samples=512;want_.userdata=this;
        want_.callback=[](void* me,Uint8* out,int size){static_cast<Sounds*>(me)->mix(reinterpret_cast<std::int16_t*>(out),std::size_t(size)/2);};
        device_=SDL_OpenAudioDevice(nullptr,0,&want_,nullptr,0);
        if(!device_){say(SDL_GetError());return;}
        if(look)for(const auto& [event,name]:look->sounds)if(auto made=read(name);!made.empty())heard_[event]=std::move(made);
        SDL_PauseAudioDevice(device_,0);
    }
    void play(std::string_view event){
        if(const auto found=heard_.find(std::string(event));found!=heard_.end())begin(menu,&found->second);
    }
    void scene(int row,bool again){ // a row of `effects`, -1 none; `again` for the voice that does not end by itself
        const std::vector<std::int16_t>* sound=nullptr;
        if(device_&&row>=0&&std::size_t(row)<files_.size()&&!files_[std::size_t(row)].empty()){
            auto found=read_.find(row);
            if(found==read_.end())found=read_.emplace(row,read(files_[std::size_t(row)])).first;
            sound=&found->second;
        }
        if(again||row<0)begin(repeated,sound);
        else begin(once,sound);
    }
    void quiet(){begin(once,nullptr);begin(repeated,nullptr);begin(second,nullptr);}
    // A sound of a story that has its own (story_play.h), an Ogg file by its path, in one of two voices; empty: what plays there ends.
    void told(std::size_t voice,const std::filesystem::path& file){
        const auto which=voice?second:once;
        if(!device_||file.empty()){begin(which,nullptr);return;}
        auto found=heardFiles_.find(file.string());
        if(found==heardFiles_.end())found=heardFiles_.emplace(file.string(),readOgg(file)).first;
        begin(which,&found->second);
    }
    void map(bool heard){ // a battle or the menu stands before the map: what is repeated there waits
        if(heard==heard_map_||!device_)return;
        SDL_LockAudioDevice(device_);heard_map_=heard;SDL_UnlockAudioDevice(device_);
    }
    void loudness(float to){
        if(device_)SDL_LockAudioDevice(device_);
        loudness_=to;
        if(device_)SDL_UnlockAudioDevice(device_);
    }
    void pause(bool on){
        if(device_)SDL_PauseAudioDevice(device_,on?1:0);
    }
private:
    enum Which {menu,once,repeated,second,voices};
    struct Voice {const std::vector<std::int16_t>* sound=nullptr;std::size_t at=0;};
    void begin(Which which,const std::vector<std::int16_t>* sound){
        if(!device_)return;
        SDL_LockAudioDevice(device_);
        voices_[which]={sound&&!sound->empty()?sound:nullptr,0};
        SDL_UnlockAudioDevice(device_);
    }
    void mix(std::int16_t* out,std::size_t many){ // on the device's own thread
        for(std::size_t i=0;i<many;++i){
            int sum=0;
            for(int k=0;k<voices;++k){
                auto& v=voices_[k];
                if(!v.sound||(k==repeated&&!heard_map_))continue;
                sum+=(*v.sound)[v.at];
                if(++v.at==v.sound->size()){v.at=0;if(k!=repeated)v.sound=nullptr;}
            }
            out[i]=std::int16_t(std::clamp(int(float(sum)*loudness_),-32768,32767));
        }
    }
    // sounds/NAME.wav as the device wants it; empty, and why is said, when it cannot be played.
    std::vector<std::int16_t> read(const std::string& name) const {
        if(!validModuleName(name)){say("\""+name+"\" is not a name a module can give");return {};}
        SDL_AudioSpec is{};
        Uint8* samples=nullptr;
        Uint32 size=0;
        if(!SDL_LoadWAV((module_.folder/"sounds"/(name+".wav")).u8string().c_str(),&is,&samples,&size)){say("sounds/"+name+".wav: "+SDL_GetError());return {};}
        SDL_AudioCVT change;
        std::vector<std::int16_t> made;
        if(size>0&&size<16u<<20&&SDL_BuildAudioCVT(&change,is.format,is.channels,is.freq,want_.format,want_.channels,want_.freq)>=0){
            std::vector<Uint8> room(std::size_t(size)*std::size_t(std::max(1,change.len_mult)));
            std::copy(samples,samples+size,room.begin());
            change.buf=room.data();change.len=int(size);change.len_cvt=int(size);
            if(!change.needed||SDL_ConvertAudio(&change)==0){
                made.resize(std::size_t(change.len_cvt)/4*2); // whole pairs of samples
                std::memcpy(made.data(),room.data(),made.size()*2);
            }
        }
        SDL_FreeWAV(samples);
        if(made.empty())say("sounds/"+name+".wav cannot be played");
        return made;
    }
    std::vector<std::int16_t> readOgg(const std::filesystem::path& file) const {
        std::vector<std::int16_t> made;
        try{
            const auto clip=decodeVorbis(Bytes::load(file));
            SDL_AudioCVT change;
            const auto size=clip.samples.size()*sizeof(std::int16_t);
            if(size&&size<16u<<20&&SDL_BuildAudioCVT(&change,AUDIO_S16SYS,Uint8(clip.channels),int(clip.rate),want_.format,want_.channels,want_.freq)>=0){
                std::vector<Uint8> room(size*std::size_t(std::max(1,change.len_mult)));
                std::memcpy(room.data(),clip.samples.data(),size);
                change.buf=room.data();change.len=int(size);change.len_cvt=int(size);
                if(!change.needed||SDL_ConvertAudio(&change)==0){made.resize(std::size_t(change.len_cvt)/4*2);std::memcpy(made.data(),room.data(),made.size()*2);}
            }
        }catch(const std::exception& error){say(file.filename().string()+": "+error.what());}
        return made;
    }
    static void say(const std::string& why){std::cerr<<"FFSeraph: a sound is missing: "<<why<<'\n';}
    const Module& module_;
    std::vector<std::string> files_;                      // of `effects`
    std::map<std::string,std::vector<std::int16_t>> heard_; // the menu's, by what happened
    std::map<int,std::vector<std::int16_t>> read_;        // the scenes', as they are asked for
    std::map<std::string,std::vector<std::int16_t>> heardFiles_; // a story's, by their files
    SDL_AudioSpec want_{};
    SDL_AudioDeviceID device_=0;
    bool started_=false,heard_map_=true;
    float loudness_=1;
    std::array<Voice,voices> voices_{};
};

// Where the menu's windows and lines stand in a picture of width x height dots.
struct MenuShape {
    MenuShape(const Words& words,int width,int height):line(words.lineHeight()),below(2*line+2*pad),leftWidth(std::min(width-2*margin,340)),
        boxHeight(height-below-3*margin),room(std::size_t(std::max(1,(boxHeight-2*pad)/line))){}
    // A window too small for all lines shows those around the chosen one.
    std::size_t first(const std::vector<Menu::Line>& lines) const {
        std::size_t first=0;
        for(std::size_t i=0;i<lines.size();++i)if(lines[i].chosen&&i+2>room)first=std::min(i+2-room,lines.size()>room?lines.size()-room:0);
        return first;
    }
    static constexpr int margin=4,pad=7,top=margin;
    int line,below,leftWidth,boxHeight;
    std::size_t room;
};

// The menu over the map, in a picture of width x height dots shown `scale` times as large:
// two windows side by side, and one below for what the chosen thing is and for the keys.
void drawMenu(SDL_Renderer* renderer,Words& words,Painter& painter,const Menu::Screen& screen,int width,int height,int scale){
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer,0,0,0,150);
    SDL_RenderFillRect(renderer,nullptr);
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
    const MenuShape shape(words,width,height);
    const int line=shape.line,margin=shape.margin,pad=shape.pad,below=shape.below,leftWidth=shape.leftWidth,top=shape.top,boxHeight=shape.boxHeight;
    const auto column=[&](const std::vector<Menu::Line>& lines,int x,int boxWidth){
        if(boxWidth<40)return;
        painter.box(x,top,boxWidth,boxHeight,scale);
        const std::size_t room=shape.room,first=shape.first(lines);
        if(first>0)painter.words(words,"^",x+boxWidth-pad-6,top+pad,scale,false,true);
        if(first+room<lines.size())painter.words(words,"v",x+boxWidth-pad-6,top+pad+int(room-1)*line,scale,false,true);
        int y=top+pad;
        for(std::size_t i=first;i<lines.size()&&i<first+room;++i){
            const auto& each=lines[i];
            if(each.chosen)painter.chosen(words,x,y,boxWidth,line,scale);
            const SDL_Rect inside{(x+painter.edge())*scale,top*scale,(boxWidth-2*painter.edge())*scale,boxHeight*scale};
            SDL_RenderSetClipRect(renderer,&inside); // words never run over the frame
            painter.words(words,each.text,x+painter.indent(),y,scale,each.heading,each.dim);
            SDL_RenderSetClipRect(renderer,nullptr);
            y+=line;
        }
    };
    column(screen.left,margin,leftWidth);
    column(screen.right,2*margin+leftWidth,width-3*margin-leftWidth);
    painter.box(margin,height-below-margin,width-2*margin,below,scale);
    painter.words(words,screen.note,margin+pad+2,height-below-margin+pad,scale);
    painter.words(words,screen.keys,margin+pad+2,height-below-margin+pad+line,scale,false,!painter.own()); // a look's dim ink is for what cannot be chosen
}

// Regular FFSeraph keyboard/controller translation helpers (matching linux_desktop.cpp).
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
    case SDLK_AC_BACK:return keyEscape;
    case SDLK_INSERT:return keyInsert;case SDLK_DELETE:return keyDelete;
    default:return 0;
    }
}
constexpr unsigned exchangeXY(unsigned buttons){
    using namespace desktop;
    return (buttons&~(padX|padY))|((buttons&padX)?padY:0)|((buttons&padY)?padX:0);
}
unsigned portableButton(Uint8 button,bool nintendo){
    using namespace desktop;
    unsigned bit=0;
    switch(button){
    case SDL_CONTROLLER_BUTTON_DPAD_UP:bit=padDpadUp;break;
    case SDL_CONTROLLER_BUTTON_DPAD_DOWN:bit=padDpadDown;break;
    case SDL_CONTROLLER_BUTTON_DPAD_LEFT:bit=padDpadLeft;break;
    case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:bit=padDpadRight;break;
    case SDL_CONTROLLER_BUTTON_A:bit=padA;break;
    case SDL_CONTROLLER_BUTTON_B:bit=padB;break;
    case SDL_CONTROLLER_BUTTON_X:bit=padX;break;
    case SDL_CONTROLLER_BUTTON_Y:bit=padY;break;
    case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:bit=padLeftShoulder;break;
    case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER:bit=padRightShoulder;break;
    case SDL_CONTROLLER_BUTTON_LEFTSTICK:bit=padLeftThumb;break;
    case SDL_CONTROLLER_BUTTON_RIGHTSTICK:bit=padRightThumb;break;
    case SDL_CONTROLLER_BUTTON_START:bit=padStart;break;
    case SDL_CONTROLLER_BUTTON_BACK:bit=padBack;break;
    default:return 0;
    }
    return nintendo?exchangeXY(bit):bit;
}
int detectControllerFamily(SDL_GameController* pad){
    if(!pad)return 0;
    switch(SDL_GameControllerGetType(pad)){
    case SDL_CONTROLLER_TYPE_PS3:case SDL_CONTROLLER_TYPE_PS4:case SDL_CONTROLLER_TYPE_PS5:return 1;
    case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_PRO:case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_LEFT:
    case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT:case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_PAIR:return 2;
    default:break;
    }
    if(const char* raw=SDL_GameControllerName(pad)){
        std::string lower(raw);
        for(char& c:lower)if(c>='A'&&c<='Z')c=char(c+32);
        if(lower.find("playstation")!=std::string::npos||lower.find("dualshock")!=std::string::npos||
           lower.find("dualsense")!=std::string::npos||lower.find("ps3")!=std::string::npos||
           lower.find("ps4")!=std::string::npos||lower.find("ps5")!=std::string::npos)return 1;
        if(lower.find("nintendo")!=std::string::npos||lower.find("switch")!=std::string::npos||
           lower.find("joy-con")!=std::string::npos||lower.find("pro controller")!=std::string::npos)return 2;
    }
    return 0;
}
bool keyHeldDesktop(unsigned code){
    const auto* keys=SDL_GetKeyboardState(nullptr);
    using namespace desktop;
    if(code>='A'&&code<='Z')return keys[SDL_SCANCODE_A+int(code-'A')]!=0;
    if(code>='0'&&code<='9')return keys[code=='0'?SDL_SCANCODE_0:SDL_SCANCODE_1+int(code-'1')]!=0;
    if(code>=keyF1&&code<=keyF12)return keys[SDL_SCANCODE_F1+int(code-keyF1)]!=0;
    switch(code){
    case keyUp:return keys[SDL_SCANCODE_UP]!=0;
    case keyDown:return keys[SDL_SCANCODE_DOWN]!=0;
    case keyLeft:return keys[SDL_SCANCODE_LEFT]!=0;
    case keyRight:return keys[SDL_SCANCODE_RIGHT]!=0;
    case keyReturn:return keys[SDL_SCANCODE_RETURN]||keys[SDL_SCANCODE_KP_ENTER];
    case keySpace:return keys[SDL_SCANCODE_SPACE]!=0;
    case keyShift:return keys[SDL_SCANCODE_LSHIFT]||keys[SDL_SCANCODE_RSHIFT];
    case keyBack:return keys[SDL_SCANCODE_BACKSPACE]!=0;
    case keyEscape:return keys[SDL_SCANCODE_ESCAPE]!=0;
    case keyTab:return keys[SDL_SCANCODE_TAB]!=0;
    case keyInsert:return keys[SDL_SCANCODE_INSERT]!=0;
    case keyDelete:return keys[SDL_SCANCODE_DELETE]!=0;
    default:return false;
    }
}
bool padMaskHeld(SDL_GameController* pad,unsigned mask,bool nintendo){
    if(!pad||!mask)return false;
    if(nintendo)mask=exchangeXY(mask);
    using namespace desktop;
    const auto btn=[&](SDL_GameControllerButton b){return SDL_GameControllerGetButton(pad,b)!=0;};
    unsigned held=0;
    if(btn(SDL_CONTROLLER_BUTTON_DPAD_UP))held|=padDpadUp;
    if(btn(SDL_CONTROLLER_BUTTON_DPAD_DOWN))held|=padDpadDown;
    if(btn(SDL_CONTROLLER_BUTTON_DPAD_LEFT))held|=padDpadLeft;
    if(btn(SDL_CONTROLLER_BUTTON_DPAD_RIGHT))held|=padDpadRight;
    if(btn(SDL_CONTROLLER_BUTTON_A))held|=padA;
    if(btn(SDL_CONTROLLER_BUTTON_B))held|=padB;
    if(btn(SDL_CONTROLLER_BUTTON_X))held|=padX;
    if(btn(SDL_CONTROLLER_BUTTON_Y))held|=padY;
    if(btn(SDL_CONTROLLER_BUTTON_LEFTSHOULDER))held|=padLeftShoulder;
    if(btn(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER))held|=padRightShoulder;
    if(btn(SDL_CONTROLLER_BUTTON_LEFTSTICK))held|=padLeftThumb;
    if(btn(SDL_CONTROLLER_BUTTON_RIGHTSTICK))held|=padRightThumb;
    if(btn(SDL_CONTROLLER_BUTTON_START))held|=padStart;
    if(btn(SDL_CONTROLLER_BUTTON_BACK))held|=padBack;
    if(SDL_GameControllerGetAxis(pad,SDL_CONTROLLER_AXIS_TRIGGERLEFT)>8000)held|=leftTrigger;
    if(SDL_GameControllerGetAxis(pad,SDL_CONTROLLER_AXIS_TRIGGERRIGHT)>8000)held|=rightTrigger;
    return (held&mask)==mask;
}
bool actionMatchesKey(const DesktopControls& controls,int action,unsigned key){
    if(!key)return false;
    if(controls.keys[action]==key)return true;
    const auto alt=controlActions[action].alternate;
    if(alt&&alt==key&&(controls.keys[action]==controlActions[action].key||(action==cancelControl&&controls.keys[action]==desktop::keyShift)))return true;
    // Also support WASD alongside arrow defaults when unassigned elsewhere.
    if(action==upControl&&key=='W')return true;
    if(action==downControl&&key=='S'&&controls.keys[sortControl]!='S')return true;
    if(action==leftControl&&key=='A')return true;
    if(action==rightControl&&key=='D')return true;
    return false;
}
bool actionMatchesPad(const DesktopControls& controls,int action,unsigned bit){
    return controls.controller&&bit&&controls.pad[action]==bit;
}
bool actionHeld(const DesktopControls& controls,SDL_GameController* pad,bool nintendo,int action){
    if(keyHeldDesktop(controls.keys[action]))return true;
    const auto alt=controlActions[action].alternate;
    if(alt&&(controls.keys[action]==controlActions[action].key||(action==cancelControl&&controls.keys[action]==desktop::keyShift))&&keyHeldDesktop(alt))return true;
    return controls.controller&&padMaskHeld(pad,controls.pad[action],nintendo);
}

// Left analog stick menu navigation with clean edge + repeat timing.
struct StickRepeater {
    using Clock=std::chrono::steady_clock;
    int held=-1; // 0 up, 1 down, 2 left, 3 right
    Clock::time_point next{};
    std::optional<int> poll(SDL_GameController* pad){
        if(!pad){held=-1;return std::nullopt;}
        const int x=SDL_GameControllerGetAxis(pad,SDL_CONTROLLER_AXIS_LEFTX);
        const int y=SDL_GameControllerGetAxis(pad,SDL_CONTROLLER_AXIS_LEFTY);
        constexpr int thresh=16000;
        int dir=-1;
        if(std::abs(y)>=std::abs(x)){
            if(y<-thresh)dir=0;else if(y>thresh)dir=1;
        }else{
            if(x<-thresh)dir=2;else if(x>thresh)dir=3;
        }
        if(dir<0){held=-1;return std::nullopt;}
        const auto now=Clock::now();
        if(dir!=held){
            held=dir;
            next=now+std::chrono::milliseconds(280);
            return dir;
        }
        if(now>=next){
            next=now+std::chrono::milliseconds(95);
            return dir;
        }
        return std::nullopt;
    }
    void reset(){held=-1;}
};

// Shared preferences for Display, Graphics, Gameplay, and Boosts (persisted in module-settings.txt).
struct ShellPrefs {
    bool fullscreen=false;
    int screenFit=0;       // 0 Automatic, 1 Expanded, 2 Pixel-perfect, 3 Pixel-perfect crop, 4 Custom
    int zoom=0;            // 0 Auto, 1..8
    int windowPreset=0;    // index into presentationWindowPresets
    int aspect=0;          // 0 Auto, 1 16:9, 2 4:3, 3 5:3
    int safeMargin=0;      // 0, 8, 16, 24, 32, 48, 64
    int fpsOverlay=0;      // 0 Hidden, 1 FPS, 2 FPS and timings
    bool menuAnimations=true;
    int windowColors=0;    // 0 FFSeraph default, 1 Android default, 2 Mobile default, 3 Charcoal, 4 Forest
    int gameSpeed=1;       // 1, 2, 4
    bool resumeOnLaunch=false;
    bool minimap=false;
    int touchPadMode=0;    // 0 Auto, 1 On, 2 Off
    Boosts boosts;

    static constexpr std::array<int,8> rateChoices{0,1,2,4,10,25,50,100};
    static constexpr std::array<int,7> marginChoices{0,8,16,24,32,48,64};
    static int stepRate(int current,int delta){
        int idx=1;
        for(int i=0;i<int(rateChoices.size());++i)if(rateChoices[std::size_t(i)]==current)idx=i;
        const int n=int(rateChoices.size());
        return rateChoices[std::size_t((idx+delta+n)%n)];
    }
    static int stepMargin(int current,int delta){
        int idx=0;
        for(int i=0;i<int(marginChoices.size());++i)if(marginChoices[std::size_t(i)]==current)idx=i;
        const int n=int(marginChoices.size());
        return marginChoices[std::size_t((idx+delta+n)%n)];
    }
    PresentationSettings presentation() const {
        PresentationSettings p;
        p.fit=ScreenFit(std::clamp(screenFit,0,4));
        p.fitZoom=std::clamp(zoom,0,8);
        p.aspect=AspectPreset(std::clamp(aspect,0,3));
        p.safeMargin=std::clamp(safeMargin,0,presentationMaxSafeMargin);
        if(windowPreset>=0&&windowPreset<int(presentationWindowPresets.size())){
            p.windowWidth=presentationWindowPresets[std::size_t(windowPreset)][0];
            p.windowHeight=presentationWindowPresets[std::size_t(windowPreset)][1];
        }
        p.sanitize();
        return p;
    }
    void load(const Settings& s){
        const auto pick=[&](const std::string& key,const std::vector<std::string>& vals,std::size_t def){return int(s.chosen(key,vals,def));};
        const std::vector<std::string> yn{"off","on"};
        fullscreen=pick("pref:fullscreen",yn,0)!=0;
        screenFit=pick("pref:fit",{"auto","expanded","pixel","crop","custom"},0);
        zoom=pick("pref:zoom",{"auto","1","2","3","4","5","6","7","8"},0);
        aspect=pick("pref:aspect",{"auto","16:9","4:3","5:3"},0);
        safeMargin=marginChoices[std::size_t(pick("pref:margin",{"0","8","16","24","32","48","64"},0))];
        fpsOverlay=pick("pref:fps",{"hidden","fps","timings"},0);
        menuAnimations=pick("pref:anim",yn,1)!=0;
        windowColors=pick("pref:colors",{"seraph","android","mobile","charcoal","forest"},0);
        {const int sp=pick("pref:speed",{"1","2","4"},0);gameSpeed=sp==1?2:sp==2?4:1;}
        resumeOnLaunch=pick("pref:resume",yn,0)!=0;
        minimap=pick("pref:minimap",yn,0)!=0;
        touchPadMode=pick("pref:touchpad",{"auto","on","off"},0);
        const std::vector<std::string> rates{"0","1","2","4","10","25","50","100"};
        boosts.expRate=rateChoices[std::size_t(pick("boost:exp",rates,1))];
        boosts.apRate=rateChoices[std::size_t(pick("boost:ap",rates,1))];
        boosts.gilRate=rateChoices[std::size_t(pick("boost:gil",rates,1))];
        boosts.encounters=pick("boost:encounters",{"normal","half","off"},0);
        boosts.noDamage=pick("boost:nodamage",yn,0)!=0;
        boosts.freeMagic=pick("boost:freemagic",yn,0)!=0;
        boosts.fullGauge=pick("boost:fullgauge",yn,0)!=0;
        boosts.oneHit=pick("boost:onehit",yn,0)!=0;
        boosts.healAfter=pick("boost:healafter",yn,0)!=0;
        boosts.saveAnywhere=pick("boost:saveanywhere",yn,0)!=0;
        boosts.reserveShare=pick("boost:reserveshare",yn,0)!=0;
    }
    void save(Settings& s) const {
        const auto yn=[](bool v){return v?"on":"off";};
        s.choose("pref:fullscreen",yn(fullscreen));
        static const std::array<const char*,5> fits{"auto","expanded","pixel","crop","custom"};
        s.choose("pref:fit",fits[std::size_t(std::clamp(screenFit,0,4))]);
        s.choose("pref:zoom",zoom==0?"auto":std::to_string(zoom));
        static const std::array<const char*,4> aspects{"auto","16:9","4:3","5:3"};
        s.choose("pref:aspect",aspects[std::size_t(std::clamp(aspect,0,3))]);
        s.choose("pref:margin",std::to_string(safeMargin));
        static const std::array<const char*,3> fps{"hidden","fps","timings"};
        s.choose("pref:fps",fps[std::size_t(std::clamp(fpsOverlay,0,2))]);
        s.choose("pref:anim",yn(menuAnimations));
        static const std::array<const char*,5> colors{"seraph","android","mobile","charcoal","forest"};
        s.choose("pref:colors",colors[std::size_t(std::clamp(windowColors,0,4))]);
        s.choose("pref:speed",std::to_string(gameSpeed));
        s.choose("pref:resume",yn(resumeOnLaunch));
        s.choose("pref:minimap",yn(minimap));
        static const std::array<const char*,3> pads{"auto","on","off"};
        s.choose("pref:touchpad",pads[std::size_t(std::clamp(touchPadMode,0,2))]);
        s.choose("boost:exp",std::to_string(boosts.expRate));
        s.choose("boost:ap",std::to_string(boosts.apRate));
        s.choose("boost:gil",std::to_string(boosts.gilRate));
        static const std::array<const char*,3> encs{"normal","half","off"};
        s.choose("boost:encounters",encs[std::size_t(std::clamp(boosts.encounters,0,2))]);
        s.choose("boost:nodamage",yn(boosts.noDamage));
        s.choose("boost:freemagic",yn(boosts.freeMagic));
        s.choose("boost:fullgauge",yn(boosts.fullGauge));
        s.choose("boost:onehit",yn(boosts.oneHit));
        s.choose("boost:healafter",yn(boosts.healAfter));
        s.choose("boost:saveanywhere",yn(boosts.saveAnywhere));
        s.choose("boost:reserveshare",yn(boosts.reserveShare));
        s.write();
    }
};

std::optional<unsigned> heldDirection(const DesktopControls& controls,SDL_GameController* pad,bool nintendo,TouchControl touch){
    if(touch==TouchControl::up)return 0u;
    if(touch==TouchControl::down)return 1u;
    if(touch==TouchControl::left)return 2u;
    if(touch==TouchControl::right)return 3u;
    const auto* keys=SDL_GetKeyboardState(nullptr);
    const auto axis=[&](SDL_GameControllerAxis a){return pad&&controls.controller?int(SDL_GameControllerGetAxis(pad,a)):0;};
    constexpr int far=16000;
    if(actionHeld(controls,pad,nintendo,upControl)||keys[SDL_SCANCODE_W]||axis(SDL_CONTROLLER_AXIS_LEFTY)<-far)return 0u;
    if(actionHeld(controls,pad,nintendo,downControl)||(keys[SDL_SCANCODE_S]&&controls.keys[sortControl]!='S')||axis(SDL_CONTROLLER_AXIS_LEFTY)>far)return 1u;
    if(actionHeld(controls,pad,nintendo,leftControl)||keys[SDL_SCANCODE_A]||axis(SDL_CONTROLLER_AXIS_LEFTX)<-far)return 2u;
    if(actionHeld(controls,pad,nintendo,rightControl)||keys[SDL_SCANCODE_D]||axis(SDL_CONTROLLER_AXIS_LEFTX)>far)return 3u;
    return std::nullopt;
}

// What a key means in the menu, and which key a button stands for (used by playStory).
std::optional<Menu::Key> menuKey(int key){
    switch(key){
    case SDLK_UP:case SDLK_w:return Menu::Key::up;
    case SDLK_DOWN:case SDLK_s:return Menu::Key::down;
    case SDLK_LEFT:case SDLK_a:return Menu::Key::left;
    case SDLK_RIGHT:case SDLK_d:return Menu::Key::right;
    case SDLK_RETURN:case SDLK_KP_ENTER:case SDLK_SPACE:return Menu::Key::ok;
    case SDLK_BACKSPACE:case SDLK_ESCAPE:return Menu::Key::back;
    case SDLK_q:return Menu::Key::previous;
    case SDLK_e:return Menu::Key::next;
    case SDLK_z:return Menu::Key::less;
    case SDLK_x:return Menu::Key::more;
    case SDLK_o:return Menu::Key::order;
    default:return std::nullopt;
    }
}
int padKey(int button){
    switch(button){
    case SDL_CONTROLLER_BUTTON_DPAD_UP:return SDLK_UP;
    case SDL_CONTROLLER_BUTTON_DPAD_DOWN:return SDLK_DOWN;
    case SDL_CONTROLLER_BUTTON_DPAD_LEFT:return SDLK_LEFT;
    case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:return SDLK_RIGHT;
    case SDL_CONTROLLER_BUTTON_A:return SDLK_RETURN;
    case SDL_CONTROLLER_BUTTON_B:return SDLK_BACKSPACE;
    case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:return SDLK_q;
    case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER:return SDLK_e;
    case SDL_CONTROLLER_BUTTON_X:return SDLK_z;
    case SDL_CONTROLLER_BUTTON_Y:return SDLK_x;
    case SDL_CONTROLLER_BUTTON_RIGHTSTICK:return SDLK_o;
    default:return 0;
    }
}

// Draw the translucent on-screen touch pad matching touch_pad.h.
void drawTouchPad(SDL_Renderer* renderer,Words& words,const TouchPadLayout& pad,TouchControl active){
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
    const auto box=[&](const PixelRect& r,const char* label,bool lit){
        const SDL_Rect bg{r.x,r.y,r.width,r.height};
        SDL_SetRenderDrawColor(renderer,lit?72:16,lit?110:28,lit?188:60,lit?190:130);
        SDL_RenderFillRect(renderer,&bg);
        SDL_SetRenderDrawColor(renderer,210,224,244,lit?230:160);
        SDL_RenderDrawRect(renderer,&bg);
        if(label&&*label&&words.ready()){
            const int sc=std::max(1,r.height/26);
            const int tw=words.width(label)*sc,th=words.lineHeight()*sc;
            words.draw(label,(r.x+(r.width-tw)/2)/sc,(r.y+(r.height-th)/2)/sc,sc,{240,245,255,255});
        }
    };
    const int c=pad.cell;
    box({pad.dpad.x+c,pad.dpad.y,c,c},"^",active==TouchControl::up);
    box({pad.dpad.x+c,pad.dpad.y+2*c,c,c},"v",active==TouchControl::down);
    box({pad.dpad.x,pad.dpad.y+c,c,c},"<",active==TouchControl::left);
    box({pad.dpad.x+2*c,pad.dpad.y+c,c,c},">",active==TouchControl::right);
    box(pad.confirm,"A",active==TouchControl::confirm);
    box(pad.cancel,"B",active==TouchControl::cancel);
    box(pad.menu,"M",active==TouchControl::menu);
    box(pad.pause,"||",active==TouchControl::pause);
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
}

// The window, kept while one goes from the list of modules to a module and back.
struct GameWindow {
    explicit GameWindow(const std::string& title):window(nullptr,SDL_DestroyWindow),renderer(nullptr,SDL_DestroyRenderer),pad(nullptr,SDL_GameControllerClose){
        SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY,"0"); // dots stay dots: whole-number scale, nearest neighbour
        window.reset(SDL_CreateWindow(title.c_str(),SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,1280,768,SDL_WINDOW_RESIZABLE|SDL_WINDOW_ALLOW_HIGHDPI));
        if(!window)throw std::runtime_error(std::string("The window could not be opened: ")+SDL_GetError());
        renderer.reset(SDL_CreateRenderer(window.get(),-1,SDL_RENDERER_ACCELERATED|SDL_RENDERER_PRESENTVSYNC));
        if(!renderer)renderer.reset(SDL_CreateRenderer(window.get(),-1,SDL_RENDERER_SOFTWARE));
        if(!renderer)throw std::runtime_error(std::string("The window could not be drawn into: ")+SDL_GetError());
        for(int i=0;i<SDL_NumJoysticks();++i)if(SDL_IsGameController(i)){
            pad.reset(SDL_GameControllerOpen(i));
            if(pad){padFamily=detectControllerFamily(pad.get());break;}
        }
    }
    // A controller that comes or goes, whoever reads the events.
    bool padEvent(const SDL_Event& e){
        if(e.type==SDL_CONTROLLERDEVICEADDED&&!pad){
            pad.reset(SDL_GameControllerOpen(e.cdevice.which));
            padFamily=detectControllerFamily(pad.get());
            return true;
        }
        if(e.type==SDL_CONTROLLERDEVICEREMOVED&&pad&&e.cdevice.which==SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pad.get()))){
            pad.reset();padFamily=0;
            return true;
        }
        return false;
    }
    void setFullscreen(bool on){
        fullscreen=on;
        SDL_SetWindowFullscreen(window.get(),on?SDL_WINDOW_FULLSCREEN_DESKTOP:0);
    }
    void applyWindowSize(int w,int h){
        if(fullscreen||w<=0||h<=0)return;
        SDL_SetWindowSize(window.get(),w,h);
    }
    std::string saveScreenshot(const std::filesystem::path& folder) const {
        int outW=0,outH=0;
        SDL_GetRendererOutputSize(renderer.get(),&outW,&outH);
        if(outW<=0||outH<=0)return {};
        Owned<SDL_Surface,SDL_FreeSurface> surface(SDL_CreateRGBSurfaceWithFormat(0,outW,outH,32,SDL_PIXELFORMAT_RGBA32),SDL_FreeSurface);
        if(!surface||SDL_RenderReadPixels(renderer.get(),nullptr,SDL_PIXELFORMAT_RGBA32,surface->pixels,surface->pitch)!=0)return {};
        std::error_code ec;
        std::filesystem::create_directories(folder,ec);
        const auto now=std::chrono::system_clock::now();
        const auto t=std::chrono::system_clock::to_time_t(now);
        std::tm tm{};
#ifdef _WIN32
        localtime_s(&tm,&t);
#else
        localtime_r(&t,&tm);
#endif
        const auto ms=std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count()%1000;
        std::ostringstream name;
        name<<"ffseraph-"<<std::put_time(&tm,"%Y%m%d-%H%M%S")<<'-'<<std::setw(3)<<std::setfill('0')<<ms<<".bmp";
        const auto path=folder/name.str();
        if(SDL_SaveBMP(surface.get(),path.u8string().c_str())!=0)return {};
        return name.str();
    }
    // The picture that fills the window: honors Display settings (Screen fit, Zoom, Aspect).
    struct Size {int width=0,height=0,scale=1;PixelRect dest{};PixelRect viewport{};};
    Size size(const ShellPrefs* prefs=nullptr) const {
        Size out;
        int outputWidth=0,outputHeight=0;
        SDL_GetRendererOutputSize(renderer.get(),&outputWidth,&outputHeight);
        if(outputWidth<=0||outputHeight<=0)return out;
        if(!prefs){
            out.scale=std::max(1,std::min(outputWidth/640,outputHeight/384));
            out.width=std::min(16384,(outputWidth+out.scale-1)/out.scale);
            out.height=std::min(16384,(outputHeight+out.scale-1)/out.scale);
            out.viewport={0,0,outputWidth,outputHeight};
            out.dest={0,0,out.width*out.scale,out.height*out.scale};
            return out;
        }
        const PixelRect region{0,0,outputWidth,outputHeight};
        PresentationSettings p=prefs->presentation();
        ScreenFit resolved=p.fit==ScreenFit::automatic?ScreenFit::expanded:p.fit;
        bool expanded=(resolved==ScreenFit::expanded||resolved==ScreenFit::pixelCrop||resolved==ScreenFit::custom);
        if(resolved==ScreenFit::pixelPerfect)expanded=false;
        const PixelRect vp=presentationViewport(region,p);
        p=screenFitSettings(p,resolved,vp,expanded);
        const auto layout=computePresentationLayout(region,p,expanded);
        out.viewport=layout.viewport;
        out.scale=std::max(1,layout.field.integerScale);
        if(expanded){
            out.width=std::clamp((vp.width+out.scale-1)/out.scale,1,16384);
            out.height=std::clamp((vp.height+out.scale-1)/out.scale,1,16384);
            out.dest={vp.x,vp.y,out.width*out.scale,out.height*out.scale};
        }else{
            out.width=presentationNativeWidth;
            out.height=presentationNativeHeight;
            const int dw=out.width*out.scale,dh=out.height*out.scale;
            out.dest={vp.x+(vp.width-dw)/2,vp.y+(vp.height-dh)/2,dw,dh};
        }
        return out;
    }
    Sdl sdl;
    Owned<SDL_Window,SDL_DestroyWindow> window;
    Owned<SDL_Renderer,SDL_DestroyRenderer> renderer;
    Owned<SDL_GameController,SDL_GameControllerClose> pad;
    int padFamily=0; // 0 xbox, 1 playstation, 2 nintendo
    bool fullscreen=false;
};

// The folder of the program, where the fonts, the modules and an imported Dimensions lie.
std::filesystem::path programFolder(){
    const std::unique_ptr<char,void(*)(void*)> base(SDL_GetBasePath(),SDL_free);
    return base?std::filesystem::u8path(base.get()):std::filesystem::path(".");
}

// What modules keep between two runs lies where the custom games of the shell
// keep theirs: library/, with a folder for each game by its id.
std::filesystem::path keepFolder(){return programFolder()/"library";}

// The menu of a module as the window shows it: its pages, the look, the font
// and the size the player chose, and what the hand and a pointer do.
class MenuWindow {
public:
    MenuWindow(SDL_Renderer* renderer,const Module& module,const std::filesystem::path& program,Settings& settings,std::uint32_t chance=1,std::string_view initialLook={}):renderer_(renderer),settings_(settings),menu_(module,chance),
        painter_(renderer,program,keepFolder()/"font.ttf"),portraits_(module),battlePictures_(module),battleArt_(battlePictures_.art()),opened_(std::chrono::steady_clock::now()),used_(opened_){
        if(!painter_.ready())throw std::runtime_error("PixelMplus12-Regular.ttf is not beside the program.");
        // The hand is the game's own in every look: the module's, else that of an imported Dimensions, else a bar marks the line.
        if(const auto* first=menu_.rules().look()){
            std::vector<const Look*> all{first};
            for(const auto& other:first->others)all.push_back(&other);
            for(const auto* look:all)try{
                auto made=std::make_unique<Dress>(Dress{Painter(renderer,module,look),{}});
                made->own.look=*look;
                made->own.window=[frame=&made->frame](int x,int y,int width,int height,int scale,int originX,int originY){frame->box(x,y,width,height,scale,originX,originY);};
                if(hand_.rgba.empty())hand_=decodePngPortable(Bytes::load(module.folder/"icons"/(look->hand+".png")));
                own_.push_back(std::move(made));
            }catch(const std::exception& error){std::cerr<<"FFSeraph: the module's look is not used: "<<error.what()<<'\n';}
        }
        if(hand_.rgba.empty())try{hand_=decodePngPortable(Bytes::load(module.folder/"icons"/"hand.png"));}catch(const std::exception&){}
        if(hand_.rgba.empty())if(const auto data=findDeviceLayout(deviceLayoutBases(program)))hand_=dimensionsHand(data->data);
        // One list of looks (docs/MODULES.md, rule 3); a module with a look of its own begins with it.
        Menu::Option look{"Menu look",{},0,"The style of every window, and how the pages are laid out."};
        for(const auto& mine:own_)look.values.push_back(mine->own.look.name.empty()?module.title:mine->own.look.name);
        for(const auto name:uiLookNames)look.values.emplace_back(name);
        Menu::Option font{"Font",painter_.fonts(),0,"The letters of the menu. A name the font cannot write is drawn in another."};
        Menu::Option size{"Menu size",{"Smaller","Normal","Larger"},1,"How large the menu is drawn. Always whole dots."};
        menu_.options={std::move(look),std::move(font),std::move(size)};
        const std::vector<std::string> loud{"Off","1","2","3","4","5","6","7","8","9","10"};
        const Songs songs(module.tables);
        if(songs.any())menu_.options.push_back({"Music",loud,8,"How loud the songs are."});
        if((menu_.rules().look()&&!menu_.rules().look()->sounds.empty())||module.tables.find("effects")||StoryPlay::tells(module))menu_.options.push_back({"Sounds",loud,8,"How loud the sounds of the menu and of scenes are."});
        if(menu_.rules().actions()){
            menu_.options.push_back({"Battle speed",{"Fast","Normal","Slow"},1,"How quickly the gauges of a battle fill."});
            menu_.options.push_back({"Battle clock",{"Wait","Active"},0,"Wait: the gauges stand still while a list is open or somebody is aimed at. Active: they go on."});
        }
        if(songs.twoRecordings())menu_.options.push_back({"Recording",{"Newer","Older"},0,"The game has two recordings of its songs."});
        // What the player chose before. A module with a look of its own begins with that one, whatever was
        // chosen in another (docs/MODULES.md, rule 3); only what was chosen in itself is kept for it.
        for(std::size_t i=0;i<menu_.options.size();++i)menu_.options[i].at=settings_.chosen(kept(i),menu_.options[i].values,menu_.options[i].at);
        if(!initialLook.empty()){
            auto& style=menu_.options.front();
            const auto at=std::find(style.values.begin(),style.values.end(),initialLook);
            if(at!=style.values.end())style.at=std::size_t(at-style.values.begin());
        }
        art_.picture=[this](int character,int job,int width,int height,Condition condition){return portraits_.of(character,job,width,height,condition);};
        settle();
    }
    ~MenuWindow(){settings_.write();}
    Menu& menu(){return menu_;}
    // How long the game has been played, and that one of so many seconds goes on now.
    std::uint32_t seconds()const{return before_+std::uint32_t(since(opened_)/1000);}
    void goOn(std::uint32_t seconds){before_=seconds;opened_=Clock::now();}
    // What was chosen for the ear: 0 to 1, and which of two recordings.
    float loudness(const std::string& name)const{const auto* o=option(name);return o?float(o->at)/float(o->values.size()-1):1.0F;}
    bool older()const{const auto* o=option("Recording");return o&&o->at==1;}
    // Shows the page in an output of so many dots.
    void draw(int width,int height){
        width_=width;height_=height;
        painter_.paint(page());
    }
    // A battle takes the place of the menu until it is over; it is chosen on the menu's page of battles.
    bool fights()const{return battle_!=nullptr;}
    const BattleScreen* battle()const{return battle_.get();}
    BattleScreen* battleMutable(){return battle_.get();}
    int fought()const{return fought_;}                    // the row of the battle that is or was last fought
    void setPadFamily(int family){padFamily_=family;}
    void setShellPrefs(const ShellPrefs* prefs){prefs_=prefs;}
    void syncOption(std::size_t idx,int delta){
        if(idx>=menu_.options.size()||menu_.options[idx].values.empty())return;
        auto& o=menu_.options[idx];
        const int n=int(o.values.size());
        o.at=std::size_t((int(o.at)+delta+n)%n);
        settings_.choose(kept(idx),o.values[o.at]);
        settings_.write();
        settle();
    }
    void drawSettingsOverlay(int width,int height,const SettingsPage& sp){
        width_=width;height_=height;
        const auto style=styled();
        painter_.paint(settingsPage(sp,style),true);
    }
    std::optional<std::size_t> settingsHit(int width,int height,const SettingsPage& sp,double x,double y){
        width_=width;height_=height;
        const auto shown=settingsPage(sp,styled());
        const auto at=painter_.toPage(x,y);
        return lineAt(shown,at[0],at[1]);
    }
    std::uint32_t settingsCommandHit(int width,int height,const SettingsPage& sp,double x,double y){
        width_=width;height_=height;
        const auto shown=settingsPage(sp,styled());
        const auto at=painter_.toPage(x,y);
        return entryAt(shown,at[0],at[1]);
    }
    void drawStatusBox(int width,int height,int x,int y,const std::string& text,bool rightAlign=false){
        painter_.overlayBox(width,height,x,y,text,rightAlign);
    }
    void notifyPageKey(std::uint64_t key){painter_.pageChanged(key);}
    void setPointer(bool pointer,bool pad){pointer_=pointer;pad_=pad;}
    // A battle that came on the map: when it is over the menu is closed, not left on a page; `over` is told how it ended.
    bool meet(const Met& what){used_=Clock::now();fallen_=0;return met_=fight(what,true);}
    std::function<void(Battle::End)> over;
    // The battle is broken off (a countdown ran out): nobody is told how it ended.
    void breakOff(){
        if(battle_&&met_)if(const auto* door=menu_.rules().encounters())door->wake(menu_.game());
        battle_.reset();met_=false;
    }
    // A sixtieth of a second. False: the party has fallen in a battle that came on the map, and it is left.
    bool step(bool runs){
        if(!battle_)return true;
        battle_->step(runs);
        if(!met_||battle_->end()!=Battle::End::lost||battle_->open()!=BattleScreen::Open::results||++fallen_<fallenSteps)return true;
        leave();
        return false;
    }
    // A question over the picture, with its answers; `answered` is told which. Nothing else goes on until then.
    void ask(std::string question,std::vector<std::string> answers,std::function<void(std::size_t)> answered){question_=std::move(question);answers_=std::move(answers);answered_=std::move(answered);answer_=0;}
    bool asking()const{return !answers_.empty();}
    void drawQuestion(int width,int height){width_=width;height_=height;painter_.paint(questionWindow(styled(),question_,answers_,answer_),true);}
    void answer(Menu::Key key){
        event_=Menu::Event::none;
        if(key==Menu::Key::up||key==Menu::Key::down){answer_=(answer_+(key==Menu::Key::up?answers_.size()-1:1))%answers_.size();event_=Menu::Event::move;}
        else if(key==Menu::Key::ok){
            event_=Menu::Event::ok;
            answers_.clear();
            const auto told=std::exchange(answered_,nullptr); // it may ask again
            if(told)told(answer_);
        }
    }
    void answerAt(double x,double y,bool click){
        if(!width_||!asking())return;
        const auto shown=questionWindow(styled(),question_,answers_,answer_);
        const auto at=painter_.toPage(x,y);
        const auto line=lineAt(shown,at[0],at[1]);
        if(!line)return;
        answer_=*line;
        if(click)answer(Menu::Key::ok);
    }
    // Words in the middle of the picture.
    void drawWords(int width,int height,const std::string& words){width_=width;height_=height;painter_.paint(middleWords(styled(),words),true);}
    Menu::Event event()const{return event_;}              // what the last key did, in the menu or in the battle
    // Somebody says something: shown over the map, a page at a time, until it is all said.
    void say(std::vector<Line> lines){said_=std::move(lines);saidPage_=0;}
    bool speaking()const{return !said_.empty();}
    // A story (story_play.h) over the map, in the menu's look.
    void letters(StoryPlay& story,int width,int height){width_=width;height_=height;story.letters(styled());}
    void drawStory(const StoryPlay& story,StoryPlay::Lies lies,int width,int height){
        width_=width;height_=height;
        for(const auto& page:story.pages(styled(),lies))painter_.paint(page,true);
    }
    void drawSpeech(int width,int height){
        width_=width;height_=height;
        const auto style=styled();
        const auto pages=speechPages(style,said_);
        saidPages_=pages.size();
        const auto at=std::min(saidPage_,pages.size()-1);
        painter_.paint(speechWindow(style,pages[at],at+1<pages.size()),true);
    }
    void goOnSpeaking(){if(++saidPage_>=saidPages_)said_.clear();}
    // False: the menu was left.
    bool press(Menu::Key key,bool pad){
        pointer_=false;pad_=pad;
        return act(key);
    }
    void move(double x,double y){ // the mouse, in dots of the output
        if(!width_)return;
        pointer_=true;
        const auto shown=page();
        const auto at=painter_.toPage(x,y);
        if(battle_){if(const auto line=lineAt(shown,at[0],at[1]))battle_->stand(*line);return;}
        if(const auto line=lineAt(shown,at[0],at[1]);line&&(*line!=menu_.cursor()||menu_.inBar()||(menu_.page()=="shop"&&menu_.shopping().bar>=0))&&menu_.stand(*line))used_=std::chrono::steady_clock::now();
    }
    bool click(double x,double y){
        if(!width_)return true;
        move(x,y);
        const auto shown=page();
        const auto at=painter_.toPage(x,y);
        const auto entry=entryAt(shown,at[0],at[1]);
        if(battle_){
            const bool line=lineAt(shown,at[0],at[1]).has_value()||battle_->open()==BattleScreen::Open::wheels||battle_->open()==BattleScreen::Open::sum||battle_->show();
            return entry==pageBackKey?act(Menu::Key::back):entry==pageOrderKey?act(Menu::Key::order):!(entry||line)||act(Menu::Key::ok);
        }
        if(menu_.page()=="shop"||(menu_.page()=="refine"&&menu_.refining().asking))for(const auto& k:shopKeys)if(k.entry==entry)return act(k.key);
        switch(entry){
        case pageBackKey:return act(Menu::Key::back);
        case pageMemberKey:return act(Menu::Key::next);
        case pageLeafKey:return act(Menu::Key::right);
        case pageAcceptKey:return act(Menu::Key::ok);
        case pageChangeKey:return act(Menu::JobAct::change);
        case pageRaiseKey:return act(Menu::JobAct::raise);
        case pageOrderKey:return act(Menu::Key::order);
        case pageStrongestKey:return act(Menu::WearAct::strongest);
        case pageNothingKey:return act(Menu::WearAct::nothing);
        case settingsLessKey:return act(Menu::Key::left);
        default:return !lineAt(shown,at[0],at[1])||act(Menu::Key::ok);
        }
    }
    bool turn(int by){pointer_=true;return act(by>0?Menu::Key::up:Menu::Key::down);} // the wheel
    void capture(const std::filesystem::path& file){painter_.capture(file);}
private:
    using Clock=std::chrono::steady_clock;
    static double since(Clock::time_point then){return std::chrono::duration<double,std::milli>(Clock::now()-then).count();}
    // The name a setting is kept under; a look of a module's own is chosen for that module alone.
    std::string kept(std::size_t option)const{
        const auto& name=menu_.options[option].name;
        return option==1?"font":option==2?"size":option==0?(!own_.empty()?"look:"+menu_.module().module:"look"):name=="Recording"?"recording:"+menu_.module().module:name=="Music"?"music":name=="Battle speed"?"battle-speed":name=="Battle clock"?"battle-clock":"sounds";
    }
    const Menu::Option* option(const std::string& name)const{
        const auto at=std::find_if(menu_.options.begin(),menu_.options.end(),[&](const Menu::Option& o){return o.name==name;});
        return at==menu_.options.end()?nullptr:&*at;
    }
    bool ownLook()const{return menu_.options[0].at<own_.size();}
    int look()const{return ownLook()?1:int(menu_.options[0].at-own_.size());} // a module's own look follows the family of the Advance games: party, and the entries in one column at the right
    void settle(){menu_.entryColumns=menuEntryColumns(look());}
    bool fight(const Met& what,bool onMap){
        try{
            BattleScreen::Setting how;
            if(const auto* o=option("Battle speed"))how.speed=o->at==0?0:o->at==2?255:128;
            if(const auto* o=option("Battle clock"))how.waits=o->at==0;
            how.ends=onMap;
            how.keepDefeat=what.defeatReturns;
            menu_.game().seconds=seconds();
            battle_=std::make_unique<BattleScreen>(menu_.rules(),menu_.game(),what,how);
            fought_=what.battle;
        }catch(const std::exception& error){std::cerr<<"FFSeraph: the battle cannot be fought: "<<error.what()<<'\n';return false;}
        return true;
    }
    bool leave(){ // the battle: back on the page it was chosen on (true), or on the map
        const auto how=battle_->end();
        battle_.reset();
        if(!met_)return true;
        met_=false;
        if(const auto* door=menu_.rules().encounters())door->wake(menu_.game());
        if(over)over(how);
        return false;
    }
    template<class What> bool act(What key){ // a key, or an entry of the bar
        used_=Clock::now();
        if constexpr(std::is_same_v<What,Menu::Key>)if(battle_){
            const bool on=battle_->press(key);
            event_=battle_->event();
            if(on)return true;
            return leave();
        }
        const bool chooses=menu_.page()=="config";
        const std::string beforePage=menu_.page();
        const bool open=menu_.press(key);
        event_=menu_.event();
        if(menu_.page()!=beforePage)painter_.pageChanged(std::hash<std::string>{}(menu_.page())+1);
        if(const auto battle=menu_.takeBattle();battle&&!fight({int(*battle),false},false))event_=Menu::Event::refused;
        if(chooses){
            for(std::size_t i=0;i<menu_.options.size();++i)settings_.choose(kept(i),menu_.options[i].values[menu_.options[i].at]);
            if(menu_.page()!="config")settings_.write();
        }
        settle();
        return open;
    }
    FieldMenuPresentation page(){
        const auto style=styled();
        return battle_?battlePage(*battle_,style,battleArt_):menuPage(menu_,style,art_);
    }
    PartyPageStyle styled(){
        PagePainter::Setting setting;
        setting.look=look();setting.font=int(menu_.options[1].at);
        setting.percent=menu_.options[2].at==0?60:menu_.options[2].at==2?150:100;
        setting.family=padFamily_;
        setting.colorPreset=prefs_?prefs_->windowColors:0;
        setting.animations=prefs_?prefs_->menuAnimations:true;
        setting.safeMargin=prefs_?prefs_->safeMargin:0;
        setting.own=ownLook()?&own_[menu_.options[0].at]->own:nullptr;
        setting.hand=&hand_;setting.pointer=pointer_;setting.pad=pad_;setting.clock=since(used_);
        auto style=painter_.begin(width_,height_,setting);
        style.location=menu_.module().title;
        style.time=Menu::clock(seconds());
        return style;
    }
    SDL_Renderer* renderer_;
    Settings& settings_;
    Menu menu_;
    PagePainter painter_;
    struct Dress {Painter frame;PagePainter::Own own;}; // one of the module's own looks
    std::vector<std::unique_ptr<Dress>> own_;
    Portraits portraits_;
    PageArt art_;
    BattlePictures battlePictures_;
    BattleArt battleArt_;
    std::unique_ptr<BattleScreen> battle_;
    bool met_=false;         // it came on the map
    int fought_=-1;
    static constexpr int fallenSteps=90; // of the battle's clock, until the picture goes dark
    int fallen_=0;
    std::string question_;
    std::vector<std::string> answers_;
    std::function<void(std::size_t)> answered_;
    std::size_t answer_=0;
    Menu::Event event_=Menu::Event::none;
    ImagePixels hand_;
    bool pointer_=false,pad_=false;
    int padFamily_=0;
    const ShellPrefs* prefs_=nullptr;
    int width_=0,height_=0;
    std::uint32_t before_=0; // seconds played before opened_
    std::vector<Line> said_;
    std::size_t saidPage_=0,saidPages_=1;
    Clock::time_point opened_,used_;
};

enum class Left {closed,back,anew}; // the window was closed, or the player only left the module, or begins a new game in it

// The songs of the module for the page that lists them: those one can hear, in the order of the game.
class Listening final:public Menu::Jukebox {
public:
    explicit Listening(Music& music,const Tables& tables):music_(music){
        const auto* maps=tables.find("maps");
        for(const auto& song:music.songs().all())if(song.heard()){
            Entry e;
            e.name=!song.name.empty()?song.name:song.number<0?song.now.file.substr(0,song.now.file.rfind('.')):"Song "+std::to_string(song.number);
            for(std::size_t i=0;maps&&i<maps->rows;++i)e.maps+=music.songs().of(int(i))==song.number;
            entries_.push_back(std::move(e));numbers_.push_back(song.number);
        }
    }
    std::vector<Entry> songs() const override {
        auto out=entries_;
        for(std::size_t i=0;i<out.size();++i)out[i].plays=numbers_[i]==music_.playing()&&!(music_.isOver()&&music_.finished());
        return out;
    }
    void play(std::size_t at) override {music_.over(numbers_.at(at));on_=true;}
    void stop() override {if(on_)music_.back();on_=false;} // what somebody else laid over the map's song is not this page's
    std::string said() const override {return music_.said();}
private:
    Music& music_;
    std::vector<Entry> entries_;
    std::vector<int> numbers_;
    bool on_=false;
};

// The module's vehicles for the page that calls them.
class Stable final:public Menu::Harbour {
public:
    explicit Stable(Traveller& traveller,const Tables& tables):traveller_(traveller),ways_(tables),rows_(traveller.vehicles().called()){}
    std::vector<Entry> vehicles() const override {
        std::vector<Entry> out;
        const auto& all=traveller_.vehicles().all();
        const auto& fleet=traveller_.fleet();
        for(const auto row:rows_){
            const int other=all[row].becomes;
            const auto now=other>=0&&fleet.all[std::size_t(other)].here?std::size_t(other):row; // as what it goes at the moment
            const auto& one=fleet.all[now];
            const auto& place=ways_.place(ways_.row(one.map));
            out.push_back({all[row].name,fleet.in==int(now)?"the party is in it":!one.here?"not there":one.map.empty()?"with the party":"waits: "+(place.empty()?one.map:place),one.here});
        }
        return out;
    }
    std::string call(std::size_t at) override {return traveller_.call(rows_.at(at));}
private:
    Traveller& traveller_;
    Ways ways_;
    std::vector<std::size_t> rows_;
};

constexpr int closingSteps=18; // steps of the game the map takes to close before a battle
constexpr int placeShown=75; // steps of the game the name of a place stands over the map

// A module whose story runs on the shared event machine (story_play.h). The map, everybody on it and what they say are
// the story's; the menu, its shops and its saved games are the module's, as in every other.
//
// Enter, Space or A: ask, go on. Arrows, W A S D: walk, choose; Shift or X with them: run. Tab or Start: the menu.
// Backspace or B: back. Esc on the map asks whether the module is to be left. With the cheats of a module F2 begins another chapter.
Left playStory(GameWindow& stage,const Module& module,bool fromList,std::string_view initialLook){
    auto& renderer=stage.renderer;
    SDL_SetWindowTitle(stage.window.get(),(module.title+" - FFSeraph modules test").c_str());
    const auto chance=std::uint32_t(std::chrono::system_clock::now().time_since_epoch().count());
    Settings settings(keepFolder()/"module-settings.txt");
    MenuWindow menu(renderer.get(),module,programFolder(),settings,chance,initialLook);
    auto story=std::make_unique<StoryPlay>(module,menu.menu(),chance);
    const StoryFiles files(module.folder,module.tables);
    Sounds sounds(module);
    Music music(module.folder,module.tables,MusicDevice::rate);
    Listening listening(music,module.tables);
    int hears=Songs::silence;
    float loud=1;
    const auto listen=[&]{
        const auto heard=story->field().heard();
        if(heard.song){
            const int song=*heard.song>0?*heard.song:int(Songs::silence);
            if(heard.anew||song!=hears)music.over(song);
            hears=song;
        }
        loud=heard.loud;
        for(std::size_t voice=0;voice<heard.sounds.size();++voice)if(heard.sounds[voice])
            sounds.told(voice,*heard.sounds[voice]<0?std::filesystem::path():files.path("sound",*heard.sounds[voice],2));
    };
    bool menuOpen=false;
    SaveFolder saves(module,keepFolder()/module.id/"saves",
        [&]{return SaveFolder::Now{story->spot(),menu.seconds(),story->place()};},
        [&](const SaveFolder::Now& now){sounds.quiet();hears=Songs::silence;music.over(Songs::silence);story->goOn();menu.goOn(now.seconds);});
    menu.menu().saves=&saves;
    menu.menu().jukebox=&listening;
    sounds.open(menu.menu().rules().look(),true);
    std::unique_ptr<MusicDevice> device;
    if(music.songs().any())device=std::make_unique<MusicDevice>(music);
    Words words(renderer.get());
    Painter painter(renderer.get(),module,nullptr);
    Owned<SDL_Texture,SDL_DestroyTexture> texture(nullptr,SDL_DestroyTexture);
    int textureWidth=0,textureHeight=0;
    std::string notice;                              // over the map for a while: a battle that could not be fought
    int noticeSteps=0;
    bool confirm=false;
    std::uint32_t tapped=0;                          // keys that were pressed and let go between two steps
    std::optional<Left> leftFor;
    menu.over=[&](Battle::End how){
        story->field().finishFight(how);
        if(story->field().asks()==StoryField::Asks::theEnd)leftFor=fromList?Left::back:Left::anew;
        else listen();
    };
    std::optional<int> another;                      // the chapter to begin with
    const auto& cheats=module.ruleset.cheats;
    const bool everything=std::find(cheats.begin(),cheats.end(),"everything")!=cheats.end();
    constexpr std::uint32_t up=0x20000U,down=0x80000U,left=0x10000U,right=0x40000U,accept=0x100000U,back=0x400000U;
    const auto dots=[&](int x,int y){
        int windowWidth=0,windowHeight=0,outputWidth=0,outputHeight=0;
        SDL_GetWindowSize(stage.window.get(),&windowWidth,&windowHeight);
        SDL_GetRendererOutputSize(renderer.get(),&outputWidth,&outputHeight);
        return std::array<double,2>{windowWidth?double(x)*outputWidth/windowWidth:0,windowHeight?double(y)*outputHeight/windowHeight:0};
    };
    const auto act=[&](int key,bool pad){
        const auto pressed=menuKey(key);
        if(!pressed)return;
        if(!menu.press(*pressed,pad))menuOpen=false;
        sounds.play(Menu::eventName(menu.event()));
        if(!menuOpen&&story->field().asks()!=StoryField::Asks::nothing)story->menuClosed();
    };
    const auto wantsMenu=[&]{if(story->openMenu())sounds.play(Menu::eventName(Menu::Event::ok));};
    const auto wantsAway=[&]{
        menu.ask("Leave the game? What is not saved is lost.",{"Go on",fromList?"List of modules":"Leave"},[&](std::size_t which){if(which)leftFor=Left::back;});
    };
    const auto wantsChapter=[&]{
        const auto all=story->chapters();
        std::vector<std::string> names{"Go on here"};
        for(const auto& one:all)names.push_back(one.second);
        menu.ask("Begin which chapter? This game is lost.",std::move(names),[&,all](std::size_t which){if(which)another=all[which-1].first;});
    };
    using Clock=std::chrono::steady_clock;
    auto next=Clock::now();
    for(;;){
        for(SDL_Event e;SDL_PollEvent(&e);){
            if(e.type==SDL_QUIT)return Left::closed;
            if(stage.padEvent(e))continue;
            const bool key=e.type==SDL_KEYDOWN,pad=e.type==SDL_CONTROLLERBUTTONDOWN,once=key&&!e.key.repeat;
            const int means=key?int(e.key.keysym.sym):pad?padKey(e.cbutton.button):0;
            if(menu.asking()){
                if(e.type==SDL_MOUSEMOTION){const auto at=dots(e.motion.x,e.motion.y);menu.answerAt(at[0],at[1],false);}
                else if(e.type==SDL_MOUSEBUTTONDOWN&&e.button.button==SDL_BUTTON_LEFT){const auto at=dots(e.button.x,e.button.y);menu.answerAt(at[0],at[1],true);}
                else if(const auto pressed=menuKey(means);pressed&&(*pressed==Menu::Key::up||*pressed==Menu::Key::down||*pressed==Menu::Key::ok))menu.answer(*pressed);
                continue;
            }
            if(menuOpen){
                if(once&&means==SDLK_TAB&&menu.menu().page().empty())act(SDLK_BACKSPACE,false);
                else if(key||pad)act(means,pad);
                else if(e.type==SDL_MOUSEMOTION){const auto at=dots(e.motion.x,e.motion.y);menu.move(at[0],at[1]);}
                else if(e.type==SDL_MOUSEBUTTONDOWN&&e.button.button==SDL_BUTTON_LEFT){
                    const auto at=dots(e.button.x,e.button.y);
                    menuOpen=menu.click(at[0],at[1]);sounds.play(Menu::eventName(menu.event()));
                    if(!menuOpen&&story->field().asks()!=StoryField::Asks::nothing)story->menuClosed();
                }else if(e.type==SDL_MOUSEBUTTONDOWN&&e.button.button==SDL_BUTTON_RIGHT)act(SDLK_BACKSPACE,false);
                else if(e.type==SDL_MOUSEWHEEL&&e.wheel.y)menu.turn(e.wheel.y);
                continue;
            }
            if(story->typing()){
                if(e.type==SDL_TEXTINPUT)story->type(e.text.text);
                else if(key&&means==SDLK_BACKSPACE)story->rubOut();
                else if((once&&(means==SDLK_RETURN||means==SDLK_KP_ENTER))||(pad&&means==SDLK_RETURN))story->typed(true);
                else if((once&&means==SDLK_ESCAPE)||(pad&&means==SDLK_BACKSPACE))story->typed(false);
                continue;
            }
            if((once&&(means==SDLK_RETURN||means==SDLK_KP_ENTER||means==SDLK_SPACE))||(pad&&means==SDLK_RETURN)||(e.type==SDL_MOUSEBUTTONDOWN&&e.button.button==SDL_BUTTON_LEFT)){confirm=true;tapped|=accept;}
            else if((once&&means==SDLK_TAB)||(pad&&e.cbutton.button==SDL_CONTROLLER_BUTTON_START))wantsMenu();
            else if(once&&means==SDLK_F2&&everything&&story->mayBeLeft())wantsChapter();
            else if((once&&means==SDLK_ESCAPE)||(pad&&e.cbutton.button==SDL_CONTROLLER_BUTTON_BACK)){if(story->mayBeLeft())wantsAway();else tapped|=back;}
            else if((once||pad)&&menuKey(means))switch(*menuKey(means)){
                case Menu::Key::up:tapped|=up;break;
                case Menu::Key::down:tapped|=down;break;
                case Menu::Key::left:tapped|=left;break;
                case Menu::Key::right:tapped|=right;break;
                case Menu::Key::back:tapped|=back;break;
                default:break;
            }
        }
        if(leftFor)return *leftFor;
        if(another){ // a new game from there
            sounds.quiet();hears=Songs::silence;music.over(Songs::silence);
            menu.menu().game()=menu.menu().rules().newGame(chance+story->field().frame);
            story=std::make_unique<StoryPlay>(module,menu.menu(),chance+story->field().frame,*std::exchange(another,std::nullopt));
            noticeSteps=0;
        }
        const auto now=Clock::now();
        int due=0;
        while(next<=now&&due<4){next+=gameTick;++due;}
        if(next<=now)next=now+gameTick;
        int outputWidth=0,outputHeight=0;
        SDL_GetRendererOutputSize(renderer.get(),&outputWidth,&outputHeight);
        if(outputWidth>0&&outputHeight>0)menu.letters(*story,outputWidth,outputHeight);
        if(!menuOpen)listening.stop();
        if(menu.fights()){
            const auto* held=SDL_GetKeyboardState(nullptr);
            const bool runs=(held[SDL_SCANCODE_Q]&&held[SDL_SCANCODE_E])||
                (stage.pad&&SDL_GameControllerGetButton(stage.pad.get(),SDL_CONTROLLER_BUTTON_LEFTSHOULDER)&&
                 SDL_GameControllerGetButton(stage.pad.get(),SDL_CONTROLLER_BUTTON_RIGHTSHOULDER));
            for(int step=0;step<2*due&&menu.fights()&&!menu.asking();++step)menuOpen=menu.step(runs);
        }
        if(leftFor)return *leftFor;
        for(int step=0;step<due&&!menuOpen&&!menu.asking();++step){
            std::uint32_t keys=std::exchange(tapped,0U);
            if(const auto to=heldDirection(DesktopControls{},stage.pad.get(),stage.padFamily==2,TouchControl::none))keys|=std::array<std::uint32_t,4>{up,down,left,right}[*to];
            const auto* held=SDL_GetKeyboardState(nullptr);
            if(held[SDL_SCANCODE_LSHIFT]||held[SDL_SCANCODE_RSHIFT]||(stage.pad&&SDL_GameControllerGetButton(stage.pad.get(),SDL_CONTROLLER_BUTTON_X)))keys|=fieldDashInput;
            const auto wants=story->step(keys,std::exchange(confirm,false));
            listen();
            if(wants==StoryPlay::Wants::menu)menuOpen=true;
            else if(wants==StoryPlay::Wants::battle){
                if(menu.meet(story->field().encounter()))menuOpen=true;
                else{
                    notice="Battle "+std::to_string(story->countWon())+" counts as won: it cannot be played yet.";
                    noticeSteps=2*placeShown;
                    listen();
                }
            }
            else if(wants==StoryPlay::Wants::leave)return fromList?Left::back:Left::anew;
            if(noticeSteps>0)--noticeSteps;
        }
        music.loudness(menu.loudness("Music")*loud);music.older(menu.older());sounds.loudness(menu.loudness("Sounds"));
        music.tick(double(due)*std::chrono::duration<double,std::milli>(gameTick).count());
        if(story->typing()!=(SDL_IsTextInputActive()==SDL_TRUE)){if(story->typing())SDL_StartTextInput();else SDL_StopTextInput();}

        const auto sz=stage.size(); // a larger window shows more of the map
        const int width=sz.width,height=sz.height,scale=sz.scale;
        if(width>0&&height>0){
            SDL_SetRenderDrawColor(renderer.get(),0,0,0,255);
            SDL_RenderClear(renderer.get());
            if(menuOpen)menu.draw(outputWidth,outputHeight);
            else{
                if(!texture||width!=textureWidth||height!=textureHeight){
                    texture.reset(SDL_CreateTexture(renderer.get(),SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_STREAMING,width,height));
                    if(!texture)throw std::runtime_error(std::string("The picture could not be made: ")+SDL_GetError());
                    textureWidth=width;textureHeight=height;
                }
                const auto frame=story->picture({(640-width)/2,(384-height)/2,width,height});
                SDL_UpdateTexture(texture.get(),nullptr,frame.rgba.data(),width*4);
                const SDL_Rect whole{0,0,width*scale,height*scale};
                SDL_RenderCopy(renderer.get(),texture.get(),nullptr,&whole);
                menu.drawStory(*story,StoryPlay::Lies::inPicture,outputWidth,outputHeight);
                SDL_SetRenderDrawBlendMode(renderer.get(),SDL_BLENDMODE_BLEND);
                for(const auto color:story->field().fades()){
                    SDL_SetRenderDrawColor(renderer.get(),Uint8(color>>24),Uint8(color>>16),Uint8(color>>8),Uint8(color));
                    SDL_RenderFillRect(renderer.get(),nullptr);
                }
                menu.drawStory(*story,StoryPlay::Lies::overIt,outputWidth,outputHeight);
                if(noticeSteps>0&&words.ready()){
                    const int high=words.lineHeight()+10,wide=words.width(notice)+18;
                    painter.box((width-wide)/2,6,wide,high,scale);
                    painter.words(words,notice,(width-wide)/2+9,11,scale);
                }
                if(menu.asking())menu.drawQuestion(outputWidth,outputHeight);
            }
            SDL_RenderPresent(renderer.get());
        }
        SDL_Delay(1);
    }
}

Left play(GameWindow& stage,const std::filesystem::path& folder,bool fromList,std::string_view initialLook={}){
    const auto module=loadModule(folder);
    if(StoryPlay::tells(module))return playStory(stage,module,fromList,initialLook);
    Traveller traveller(module);
    auto& renderer=stage.renderer;
    SDL_SetWindowTitle(stage.window.get(),(module.title+" - FFSeraph").c_str());
    Owned<SDL_Texture,SDL_DestroyTexture> texture(nullptr,SDL_DestroyTexture);
    Owned<SDL_Texture,SDL_DestroyTexture> minimapTex(nullptr,SDL_DestroyTexture);
    int textureWidth=0,textureHeight=0,minimapW=0,minimapH=0;
    // Load shared DesktopControls (matching regular FFSeraph defaults & controls.cfg).
    DesktopControls controls;
    controls.file=programFolder()/"controls.cfg";
    controls.load();
    // Load shared shell preferences (Display, Graphics, Gameplay, Boosts).
    Settings settings(keepFolder()/"module-settings.txt");
    ShellPrefs prefs;
    prefs.load(settings);
    if(prefs.fullscreen!=stage.fullscreen)stage.setFullscreen(prefs.fullscreen);
    if(prefs.windowPreset>0&&prefs.windowPreset<int(presentationWindowPresets.size())){
        const auto& wp=presentationWindowPresets[std::size_t(prefs.windowPreset)];
        stage.applyWindowSize(wp[0],wp[1]);
    }
    std::unique_ptr<MenuWindow> menu;
    std::string shownPlace,toastText;
    int placeSteps=0,toastSteps=0;
    constexpr int fallenWords=45;
    int fallen=-1;      // the game is over: steps of the game since then, up to fallenWords; -1 it is not
    const auto arrive=[&]{shownPlace=traveller.place();placeSteps=shownPlace.empty()?0:placeShown;};
    const auto toast=[&](std::string msg,int ticks=75){toastText=std::move(msg);toastSteps=ticks;};
    // The story: its scenes, and what they do to the picture.
    Story untold;       // where the module has no menu, and so no game
    std::unique_ptr<StoryStage> story;
    Effects effects;
    Sounds sounds(module);
    int sceneSong=Songs::nothing;                    // laid over the map's by a scene
    std::optional<int> battleSong;                   // what a scene says of the song of its battle
    // The songs: the map says which, whoever comes to it.
    Music music(module.folder,module.tables,MusicDevice::rate);
    Listening listening(music,module.tables);
    Stable stable(traveller,module.tables);
    int heardOn=-1;
    Songs::Said heardSaid;
    const auto songsHere=[&](bool begins){ // the map's songs, or what the story says instead
        Songs::Said said;
        if(const auto* c=story?story->change():nullptr)said={c->song,c->battleSong,c->wonSong,c->lostSong};
        const bool other=said.song!=heardSaid.song||said.battle!=heardSaid.battle||said.won!=heardSaid.won||said.lost!=heardSaid.lost;
        if(!begins&&!other&&traveller.map()==heardOn)return;
        heardOn=traveller.map();heardSaid=said;
        music.says(heardOn,said);
        if(begins)music.begin(heardOn);else music.arrive(heardOn);
    };
    SaveFolder saves(module,keepFolder()/module.id/"saves",
        [&]{return SaveFolder::Now{traveller.whereabouts(),menu->seconds(),traveller.place()};},
        [&](const SaveFolder::Now& now){fallen=-1;traveller.goOn(now.spot);story->goOn();effects.clear();sounds.quiet();sceneSong=Songs::nothing;menu->goOn(now.seconds);arrive();songsHere(true);});
    try{menu=std::make_unique<MenuWindow>(renderer.get(),module,programFolder(),settings,std::uint32_t(std::chrono::system_clock::now().time_since_epoch().count()),initialLook);}
    catch(const std::exception& error){std::cerr<<"FFSeraph: no menu: "<<error.what()<<'\n';}
    const auto& cheats=module.ruleset.cheats;
    const bool mayPassWalls=std::find(cheats.begin(),cheats.end(),"everything")!=cheats.end();
    if(menu){
        menu->setShellPrefs(&prefs);
        menu->setPadFamily(stage.padFamily);
        menu->menu().saves=&saves;
        menu->menu().jukebox=&listening;
        menu->menu().harbour=&stable;
        if(mayPassWalls){
            menu->menu().throughWalls=[&]{return traveller.throughWalls();};
            menu->menu().setThroughWalls=[&](bool on){traveller.setThroughWalls(on);};
        }
        menu->menu().game().boosts=prefs.boosts;
        if(!prefs.boosts.original())menu->menu().game().assisted=true;
        traveller.setOpened([&](int mark){return chestOpened(menu->menu().game(),mark);});
        traveller.setGame(&menu->menu().game());
    }
    story=std::make_unique<StoryStage>(module,traveller,menu?menu->menu().game().story:untold);
    sounds.open(menu?menu->menu().rules().look():nullptr);
    const auto listen=[&]{ // what Config says for the ear
        if(!menu)return;
        music.loudness(menu->loudness("Music"));music.older(menu->older());sounds.loudness(menu->loudness("Sounds"));
    };
    listen();songsHere(true);
    std::unique_ptr<MusicDevice> device;
    if(music.songs().any())device=std::make_unique<MusicDevice>(music);
    Words words(renderer.get()); // contextual prompts & toasts over the map
    Painter painter(renderer.get(),module,nullptr);
    arrive();
    // Resume on launch: load newest save (manual, quick, or recovery) when preference is enabled.
    if(menu&&prefs.resumeOnLaunch){
        if(const auto newest=saves.newestFile()){
            const auto err=saves.loadFrom(*newest,menu->menu().rules(),menu->menu().game());
            if(err.empty()){
                menu->menu().game().boosts=prefs.boosts;
                toast("Resumed saved game.");
            }
        }
    }
    bool menuOpen=false;
    // Pause / Options / Boosts / Battle Quick Menu overlay (mirrors regular FFSeraph).
    enum class Overlay {none,pause,boosts,display,graphics,gameplay,battleQuick};
    Overlay overlay=Overlay::none,overlayBack=Overlay::none;
    int overlayCursor=0;
    std::string overlayNotice;
    // Dash guard (matching regular FFSeraph linux_desktop.cpp): closing a menu with Cancel never triggers a dash until released & re-pressed.
    bool dashBlocked=false;
    const auto blockDash=[&]{dashBlocked=true;};
    // A battle that comes on the map: the picture closes, then it begins. What waited at a place speaks before and after it.
    std::optional<Met> comes;
    const Waits* waited=nullptr;
    int closing=0;
    const auto speak=[&](const std::vector<int>& says){
        std::vector<Line> lines;
        for(const int line:says)lines.push_back(traveller.residents().line(line));
        if(!lines.empty())menu->say(std::move(lines));
    };
    const auto meets=[&](const Waits& w){waited=&w;comes=Met{w.battle,false};closing=0;speak(w.says);};
    if(menu)menu->over=[&](Battle::End how){
        const auto* w=std::exchange(waited,nullptr);
        if(how==Battle::End::lost){fallen=0;return;}
        if(!w||how!=Battle::End::won)return;
        Fights::win(menu->menu().game(),w->mark);
        speak(w->after);
    };
    // The songs of a battle (songs.h): one is laid over the map's as it begins, another when it is won; the map's goes on where it stood when it is left.
    enum class Hears {map,battle,victory,defeat} hears=Hears::map;
    const auto lay=[&](int song,Hears now){if(song!=Songs::nothing)music.over(song);hears=now;};
    constexpr int unknown=-2;
    int ground=Songs::nothing;
    const auto grounds=[&]{
        const auto* rides=music.songs().find(traveller.song());
        const int now=sceneSong>=0?sceneSong:traveller.song()!=Songs::nothing&&rides&&rides->heard()?traveller.song():int(Songs::nothing);
        if(hears==Hears::map&&ground==now&&(now==Songs::nothing||music.isOver()))return;
        if(now!=Songs::nothing)music.over(now);else music.back();
        if(hears!=Hears::map)battleSong.reset();
        ground=now;hears=Hears::map;
    };
    const auto battleSongs=[&]{
        const auto* battle=menu?menu->battle():nullptr;
        if(fallen>=0){if(hears!=Hears::defeat){music.over(music.songs().ofDefeat(traveller.map()));hears=Hears::defeat;}}
        else if(!battle&&!(comes&&closing>0))grounds();
        else if(hears==Hears::map)lay(battleSong&&*battleSong!=Songs::nothing?std::max(*battleSong,int(Songs::nothing)):music.songs().ofBattle(traveller.map(),battle?menu->fought():comes->battle),Hears::battle);
        else if(hears==Hears::battle&&battle&&battle->end()==Battle::End::won)lay(music.songs().ofVictory(traveller.map()),Hears::victory);
    };
    // The game is over. What now?
    std::optional<Left> leftFor;
    const auto whatNow=[&]{
        std::vector<std::string> answers;
        const auto kept=saves.slots();
        const bool hasQuick=saves.quickSlot().card.has_value();
        const bool hasAuto=saves.recoverySlot().card.has_value();
        const bool loads=hasQuick||hasAuto||std::any_of(kept.begin(),kept.end(),[](const Saves::Slot& s){return s.card.has_value();});
        if(hasAuto)answers.emplace_back("Load Auto-Save");
        if(hasQuick)answers.emplace_back("Load Quick Save");
        if(loads)answers.emplace_back("Load a saved game");
        answers.emplace_back("New game");
        answers.emplace_back(fromList?"List of modules":"Leave");
        menu->ask("What now?",std::move(answers),[&,hasAuto,hasQuick,loads](std::size_t which){
            if(hasAuto&&!which--){
                if(const auto err=saves.loadRecovery(menu->menu().rules(),menu->menu().game());err.empty())toast("Loaded Auto-Save.");
                else toast(err);
                return;
            }
            if(hasQuick&&!which--){
                if(const auto err=saves.loadQuick(menu->menu().rules(),menu->menu().game());err.empty())toast("Loaded Quick Save.");
                else toast(err);
                return;
            }
            if(loads&&!which--){menu->menu().toLoad();menuOpen=true;return;}
            leftFor=which?Left::back:Left::anew;
        });
    };
    const auto act=[&](Menu::Key pressed,bool pad=false){
        if(!menu)return;
        if(!menu->press(pressed,pad)){menuOpen=false;menu->notifyPageKey(0);blockDash();}
        sounds.play(Menu::eventName(menu->event()));
    };
    // Build SettingsPage for Pause / Boosts / Display / Graphics / Gameplay / Battle Quick Menu overlays.
    struct OverlaySpec {SettingsPage page;std::vector<int> ids;};
    const auto buildOverlay=[&]()->OverlaySpec{
        OverlaySpec out;
        auto& p=out.page;
        p.notice=overlayNotice;
        const auto add=[&](int id,std::string label,std::string value={},bool cycles=false){
            out.ids.push_back(id);
            p.rows.push_back({std::move(label),std::move(value),cycles});
        };
        const auto yn=[](bool v){return v?"On":"Off";};
        if(overlay==Overlay::pause){
            p.id=101;p.title="Paused";
            add(0,"Resume");
            if(menu){
                add(1,"Quick Save");
                if(saves.quickSlot().card)add(2,"Load Quick Save");
                if(saves.recoverySlot().card)add(3,"Load Auto-Save");
                add(4,"Load Saved Game");
                add(5,"Boosts",prefs.boosts.original()?"Original":"Active");
            }
            add(6,"Display");
            if(menu)add(7,"Graphics");
            add(8,"Gameplay");
            if(fromList)add(9,"Return to Module List");
            add(10,"Quit");
            p.hint="Gameplay and audio are paused. Press Resume or Cancel to continue.";
        }else if(overlay==Overlay::battleQuick&&menu&&menu->battleMutable()){
            p.id=106;p.title="Battle Options";
            const auto* b=menu->battle();
            add(0,"Auto-battle",yn(b->autoBattle()),true);
            add(1,"Run away",yn(b->runToggle()),true);
            add(2,"Boosts",prefs.boosts.original()?"Original":"Active");
            add(3,"Resume battle");
            p.hint="Auto-battle repeats each character's last order. Run away keeps fleeing active.";
        }else if(overlay==Overlay::boosts&&menu){
            p.id=102;p.title="Boosts";p.note="Left/Right: change";
            const auto& b=prefs.boosts;
            static const std::array<const char*,3> encNames{"Normal","Half","Off"};
            add(0,"EXP rate",std::to_string(b.expRate)+"x",true);
            add(1,"AP rate",std::to_string(b.apRate)+"x",true);
            add(2,"Gil rate",std::to_string(b.gilRate)+"x",true);
            add(3,"Random battles",encNames[std::size_t(std::clamp(b.encounters,0,2))],true);
            add(4,"Party takes no damage",yn(b.noDamage),true);
            add(5,"Magic costs no MP",yn(b.freeMagic),true);
            add(6,"ATB always full",yn(b.fullGauge),true);
            add(7,"One-hit kills",yn(b.oneHit),true);
            add(8,"Full heal after battle",yn(b.healAfter),true);
            add(9,"Save anywhere",yn(b.saveAnywhere),true);
            add(10,"Reserves gain EXP and AP",yn(b.reserveShare),true);
            add(11,"Gift: Restore HP and MP");
            add(12,"Gift: +100,000 gil");
            if(menu->menu().rules().levels()&&menu->menu().rules().levels()->gains())add(13,"Gift: Level up party");
            if(menu->menu().rules().limit())add(14,"Gift: Fill limit gauges");
            add(15,"Reset boosts to original");
            p.hint="Gameplay boosts apply immediately and mark the save Assisted.";
        }else if(overlay==Overlay::display){
            p.id=103;p.title="Display";p.note="Left/Right: change";
            static const std::array<const char*,5> fitNames{"Automatic","Expanded","Pixel-perfect","Pixel-perfect crop","Custom"};
            static const std::array<const char*,4> aspNames{"Auto","16:9","4:3","5:3"};
            const auto& wp=presentationWindowPresets[std::size_t(std::clamp(prefs.windowPreset,0,int(presentationWindowPresets.size())-1))];
            const std::string winLabel=wp[0]?std::to_string(wp[0])+"x"+std::to_string(wp[1]):"Keep";
            add(0,"Fullscreen",yn(prefs.fullscreen),true);
            add(1,"Screen fit",fitNames[std::size_t(std::clamp(prefs.screenFit,0,4))],true);
            add(2,"Zoom",prefs.zoom==0?"Auto":std::to_string(prefs.zoom)+"x",true);
            add(3,"Window size",winLabel,true);
            add(4,"Aspect ratio",aspNames[std::size_t(std::clamp(prefs.aspect,0,3))],true);
            add(5,"Safe margin",std::to_string(prefs.safeMargin)+" px",true);
            p.hint="Display settings match regular FFSeraph presentation scaling.";
        }else if(overlay==Overlay::graphics&&menu){
            p.id=104;p.title="Graphics";p.note="Left/Right: change";
            static const std::array<const char*,3> fpsNames{"Hidden","FPS","FPS and timings"};
            static const std::array<const char*,5> colNames{"FFSeraph default","Android default","Mobile default","Charcoal","Forest"};
            const auto& opts=menu->menu().options;
            if(opts.size()>0)add(0,"Menu look",opts[0].values[opts[0].at],true);
            if(opts.size()>1)add(1,"Font",opts[1].values[opts[1].at],true);
            if(opts.size()>2)add(2,"Menu size",opts[2].values[opts[2].at],true);
            add(3,"Frame rate",fpsNames[std::size_t(std::clamp(prefs.fpsOverlay,0,2))],true);
            add(4,"Menu animations",yn(prefs.menuAnimations),true);
            add(5,"Window colors",colNames[std::size_t(std::clamp(prefs.windowColors,0,4))],true);
            p.hint="Custom font.ttf beside saves is auto-loaded into Font. Window colors apply to FFSeraph looks.";
        }else if(overlay==Overlay::gameplay){
            p.id=105;p.title="Gameplay";p.note="Left/Right: change";
            static const std::array<const char*,3> tpNames{"Auto","On","Off"};
            add(0,"Game speed",std::to_string(prefs.gameSpeed)+"x",true);
            add(1,"Resume on launch",yn(prefs.resumeOnLaunch),true);
            add(2,"Field minimap",yn(prefs.minimap),true);
            add(3,"Touch pad",tpNames[std::size_t(std::clamp(prefs.touchPadMode,0,2))],true);
            p.hint="Game speed speeds up walking and battles while keeping music tempo normal.";
        }
        if(!out.ids.empty())overlayCursor=std::clamp(overlayCursor,0,int(out.ids.size())-1);
        else overlayCursor=0;
        p.cursor=overlayCursor;
        return out;
    };
    const auto openOverlay=[&](Overlay which,Overlay backTo=Overlay::none){
        overlay=which;overlayBack=backTo;overlayCursor=0;overlayNotice.clear();
        if(menu)menu->notifyPageKey(std::uint64_t(which)+1000);
        sounds.play(Menu::eventName(Menu::Event::ok));
    };
    const auto closeOverlay=[&]{
        if(overlayBack!=Overlay::none){
            overlay=overlayBack;overlayBack=Overlay::none;overlayCursor=0;overlayNotice.clear();
            if(menu)menu->notifyPageKey(std::uint64_t(overlay)+1000);
        }else{
            overlay=Overlay::none;overlayNotice.clear();blockDash();
        }
        sounds.play(Menu::eventName(Menu::Event::back));
    };
    const auto applyBoostsToGame=[&]{
        if(!menu)return;
        menu->menu().game().boosts=prefs.boosts;
        if(!prefs.boosts.original())menu->menu().game().assisted=true;
    };
    const auto handleOverlayKey=[&](Menu::Key key,bool pad=false){
        if(menu)menu->setPointer(false,pad);
        const auto spec=buildOverlay();
        if(spec.ids.empty()){closeOverlay();return;}
        const int n=int(spec.ids.size());
        if(key==Menu::Key::up){overlayCursor=(overlayCursor+n-1)%n;sounds.play(Menu::eventName(Menu::Event::move));return;}
        if(key==Menu::Key::down){overlayCursor=(overlayCursor+1)%n;sounds.play(Menu::eventName(Menu::Event::move));return;}
        if(key==Menu::Key::back){closeOverlay();return;}
        const int delta=key==Menu::Key::left?-1:1;
        const bool isCycle=(key==Menu::Key::left||key==Menu::Key::right);
        if(!isCycle&&key!=Menu::Key::ok)return;
        const int id=spec.ids[std::size_t(overlayCursor)];
        overlayNotice.clear();
        if(overlay==Overlay::pause){
            if(isCycle)return;
            if(id==0){overlay=Overlay::none;blockDash();sounds.play(Menu::eventName(Menu::Event::back));}
            else if(id==1&&menu){
                const auto err=saves.saveQuick(menu->menu().rules(),menu->menu().game());
                if(err.empty()){overlayNotice="Quick saved.";toast("Quick saved.");sounds.play(Menu::eventName(Menu::Event::used));}
                else{overlayNotice=err;sounds.play(Menu::eventName(Menu::Event::refused));}
            }else if(id==2&&menu){
                const auto err=saves.loadQuick(menu->menu().rules(),menu->menu().game());
                if(err.empty()){applyBoostsToGame();overlay=Overlay::none;menuOpen=false;blockDash();toast("Loaded Quick Save.");sounds.play(Menu::eventName(Menu::Event::used));}
                else{overlayNotice=err;sounds.play(Menu::eventName(Menu::Event::refused));}
            }else if(id==3&&menu){
                const auto err=saves.loadRecovery(menu->menu().rules(),menu->menu().game());
                if(err.empty()){applyBoostsToGame();overlay=Overlay::none;menuOpen=false;blockDash();toast("Loaded Auto-Save.");sounds.play(Menu::eventName(Menu::Event::used));}
                else{overlayNotice=err;sounds.play(Menu::eventName(Menu::Event::refused));}
            }else if(id==4&&menu){
                overlay=Overlay::none;menu->menu().toLoad();menuOpen=true;sounds.play(Menu::eventName(Menu::Event::ok));
            }else if(id==5)openOverlay(Overlay::boosts,Overlay::pause);
            else if(id==6)openOverlay(Overlay::display,Overlay::pause);
            else if(id==7)openOverlay(Overlay::graphics,Overlay::pause);
            else if(id==8)openOverlay(Overlay::gameplay,Overlay::pause);
            else if(id==9)leftFor=Left::back;
            else if(id==10)leftFor=Left::closed;
        }else if(overlay==Overlay::battleQuick&&menu&&menu->battleMutable()){
            auto* b=menu->battleMutable();
            if(id==0){b->setAutoBattle(!b->autoBattle());toast(b->autoBattle()?"Auto-battle: On":"Auto-battle: Off");sounds.play(Menu::eventName(Menu::Event::move));}
            else if(id==1){b->setRunToggle(!b->runToggle());toast(b->runToggle()?"Run away: On":"Run away: Off");sounds.play(Menu::eventName(Menu::Event::move));}
            else if(id==2&&!isCycle)openOverlay(Overlay::boosts,Overlay::battleQuick);
            else if(id==3&&!isCycle){overlay=Overlay::none;blockDash();sounds.play(Menu::eventName(Menu::Event::back));}
        }else if(overlay==Overlay::boosts&&menu){
            auto& b=prefs.boosts;
            bool changed=true;
            switch(id){
            case 0:b.expRate=ShellPrefs::stepRate(b.expRate,delta);break;
            case 1:b.apRate=ShellPrefs::stepRate(b.apRate,delta);break;
            case 2:b.gilRate=ShellPrefs::stepRate(b.gilRate,delta);break;
            case 3:b.encounters=(b.encounters+delta+3)%3;break;
            case 4:b.noDamage=!b.noDamage;break;
            case 5:b.freeMagic=!b.freeMagic;break;
            case 6:b.fullGauge=!b.fullGauge;break;
            case 7:b.oneHit=!b.oneHit;break;
            case 8:b.healAfter=!b.healAfter;break;
            case 9:b.saveAnywhere=!b.saveAnywhere;break;
            case 10:b.reserveShare=!b.reserveShare;break;
            case 11:
                if(isCycle){changed=false;break;}
                menu->menu().rules().heal(menu->menu().game(),7);
                menu->menu().game().assisted=true;
                overlayNotice="Party HP, MP, and ailments restored.";
                sounds.play(Menu::eventName(Menu::Event::used));
                changed=false;
                break;
            case 12:
                if(isCycle){changed=false;break;}
                menu->menu().game().gil=std::uint32_t(std::min<std::uint64_t>(9999999ULL,std::uint64_t(menu->menu().game().gil)+100000ULL));
                menu->menu().game().assisted=true;
                overlayNotice="Added 100,000 gil.";
                sounds.play(Menu::eventName(Menu::Event::used));
                changed=false;
                break;
            case 13:
                if(isCycle){changed=false;break;}
                if(const auto* levels=menu->menu().rules().levels();levels&&levels->gains()){
                    auto& g=menu->menu().game();
                    int risen=0;
                    for(const int who:g.party)if(who>=0){
                        auto& c=g.characters[std::size_t(who)];
                        if(c.level>=levels->topLevel())continue;
                        const auto nextExp=levels->experience(c.row,c.level);
                        if(levels->gain(c,nextExp>c.experience?nextExp-c.experience:0,[&]{return g.throwDice(8);}))++risen;
                    }
                    g.assisted=true;
                    overlayNotice=risen?"Party levelled up.":"Party is already at max level.";
                    sounds.play(Menu::eventName(risen?Menu::Event::used:Menu::Event::refused));
                }
                changed=false;
                break;
            case 14:
                if(isCycle){changed=false;break;}
                if(const auto* lim=menu->menu().rules().limit()){
                    for(auto& c:menu->menu().game().characters)c.limits.gauge=lim->full();
                    menu->menu().game().assisted=true;
                    overlayNotice="All limit gauges filled.";
                    sounds.play(Menu::eventName(Menu::Event::used));
                }
                changed=false;
                break;
            case 15:
                if(isCycle){changed=false;break;}
                b=Boosts{};
                overlayNotice="All boosts reset to original.";
                break;
            default:changed=false;break;
            }
            if(changed){
                applyBoostsToGame();
                prefs.save(settings);
                sounds.play(Menu::eventName(Menu::Event::move));
            }
        }else if(overlay==Overlay::display){
            switch(id){
            case 0:prefs.fullscreen=!prefs.fullscreen;stage.setFullscreen(prefs.fullscreen);break;
            case 1:prefs.screenFit=(prefs.screenFit+delta+5)%5;break;
            case 2:prefs.zoom=(prefs.zoom+delta+9)%9;break;
            case 3:{
                const int count=int(presentationWindowPresets.size());
                prefs.windowPreset=(prefs.windowPreset+delta+count)%count;
                const auto& wp=presentationWindowPresets[std::size_t(prefs.windowPreset)];
                stage.applyWindowSize(wp[0],wp[1]);
                break;
            }
            case 4:prefs.aspect=(prefs.aspect+delta+4)%4;break;
            case 5:prefs.safeMargin=ShellPrefs::stepMargin(prefs.safeMargin,delta);break;
            default:return;
            }
            prefs.save(settings);
            sounds.play(Menu::eventName(Menu::Event::move));
        }else if(overlay==Overlay::graphics&&menu){
            switch(id){
            case 0:menu->syncOption(0,delta);break;
            case 1:menu->syncOption(1,delta);break;
            case 2:menu->syncOption(2,delta);break;
            case 3:prefs.fpsOverlay=(prefs.fpsOverlay+delta+3)%3;break;
            case 4:prefs.menuAnimations=!prefs.menuAnimations;break;
            case 5:prefs.windowColors=(prefs.windowColors+delta+5)%5;break;
            default:return;
            }
            prefs.save(settings);
            sounds.play(Menu::eventName(Menu::Event::move));
        }else if(overlay==Overlay::gameplay){
            switch(id){
            case 0:prefs.gameSpeed=delta>0?(prefs.gameSpeed==1?2:prefs.gameSpeed==2?4:1):(prefs.gameSpeed==4?2:prefs.gameSpeed==2?1:4);break;
            case 1:prefs.resumeOnLaunch=!prefs.resumeOnLaunch;break;
            case 2:prefs.minimap=!prefs.minimap;break;
            case 3:prefs.touchPadMode=(prefs.touchPadMode+delta+3)%3;break;
            default:return;
            }
            prefs.save(settings);
            sounds.play(Menu::eventName(Menu::Event::move));
        }
    };
    // The player asks on the map: somebody speaks, a chest is opened, a way is taken.
    const auto ask=[&]{
        const auto found=menu?story->address():Traveller::Answer{nullptr,nullptr,traveller.ask()};
        if(found.scene)return;
        if(found.person){
            if(found.person->shop>=0&&menu->menu().openShop(std::size_t(found.person->shop))){
                menuOpen=true;
                sounds.play(Menu::eventName(Menu::Event::ok));
                return;
            }
            speak(found.person->says);
            if(found.person->heals){menu->menu().rules().heal(menu->menu().game(),found.person->heals);sounds.play(Menu::eventName(Menu::Event::used));}
        }else if(found.fight)meets(*found.fight);
        else if(found.chest){
            const auto before=menu->menu().game().opened.size();
            menu->say({{"",openChest(menu->menu().game(),menu->menu().rules(),*found.chest)}});
            sounds.play(Menu::eventName(menu->menu().game().opened.size()>before?Menu::Event::used:Menu::Event::refused));
        }
    };
    // What a scene has asked for in this step of the game, in its order.
    const auto show=[&]{
        for(const auto& s:story->asked())switch(s.does){
        case SceneStep::Does::say:if(menu)speak(s.says);break;
        case SceneStep::Does::battle:if(menu){comes=Met{s.a,false};closing=0;battleSong=s.b;}break;
        case SceneStep::Does::song:sceneSong=s.a;ground=unknown;break;
        case SceneStep::Does::sound:sounds.scene(s.a,s.b!=0);break;
        case SceneStep::Does::over:if(menu){fallen=0;effects.clear();sounds.quiet();}break;
        default:if(!menu||!fulfil(menu->menu().game(),menu->menu().rules(),s))effects.ask(s);
        }
    };
    // A place of the window in dots of what is drawn.
    const auto dots=[&](int x,int y){
        int windowWidth=0,windowHeight=0,outputWidth=0,outputHeight=0;
        SDL_GetWindowSize(stage.window.get(),&windowWidth,&windowHeight);
        SDL_GetRendererOutputSize(renderer.get(),&outputWidth,&outputHeight);
        return std::array<double,2>{windowWidth?double(x)*outputWidth/windowWidth:0,windowHeight?double(y)*outputHeight/windowHeight:0};
    };

    const auto countdown=[&](int width,int scale,int top,int offsetX=0,int offsetY=0){ // what is left of it, at the top right
        const int left=menu?menu->menu().game().story.clock:untold.clock;
        if(left<0||!words.ready())return;
        const auto text=clockWords(left);
        const int high=words.lineHeight()+10,wide=words.width(text)+18;
        painter.box(width-wide-6,top,wide,high,scale,offsetX,offsetY);
        painter.words(words,text,width-wide+3+offsetX/std::max(1,scale),top+5+offsetY/std::max(1,scale),scale);
    };

    using Clock=std::chrono::steady_clock;
    auto next=Clock::now();
    auto lastWall=next;
    // Focus-loss pause & FPS timing state.
    bool windowFocused=true;
    bool audioPaused=false;
    StickRepeater stick;
    // Touch pad tracking.
    bool touchSeen=false;
    std::map<SDL_FingerID,TouchControl> fingers;
    const auto activeTouchDir=[&]()->TouchControl{
        for(const auto& [id,ctrl]:fingers)if(touchDirection(ctrl))return ctrl;
        return TouchControl::none;
    };
    const auto activeTouchAny=[&]()->TouchControl{
        for(const auto& [id,ctrl]:fingers)if(ctrl!=TouchControl::none)return ctrl;
        return TouchControl::none;
    };
    const auto touchCancelHeld=[&]()->bool{
        for(const auto& [id,ctrl]:fingers)if(ctrl==TouchControl::cancel)return true;
        return false;
    };
    // FPS rolling measurement.
    auto fpsWindowStart=Clock::now();
    int fpsFrames=0,shownFps=0;
    double lastFrameMs=0.0;

    // Helper: dispatch a high-level menu/navigation key into whichever UI is currently active.
    const auto dispatchUiKey=[&](Menu::Key k,bool pad){
        if(overlay!=Overlay::none){handleOverlayKey(k,pad);return;}
        if(menu&&menu->speaking()){
            if(k==Menu::Key::ok||k==Menu::Key::back){menu->goOnSpeaking();if(!menu->speaking())blockDash();}
            return;
        }
        if(fallen>=0&&!menuOpen){
            if(!menu->asking()){if(fallen>=fallenWords&&(k==Menu::Key::ok||k==Menu::Key::back))whatNow();}
            else{menu->answer(k);sounds.play(Menu::eventName(menu->event()));}
            return;
        }
        if(menuOpen)act(k,pad);
    };

    // Helper: toggle Party Menu / Pause / Minimap / Game Speed / Fullscreen / Screenshot.
    const auto togglePartyMenu=[&]{
        if(!menu||fallen>=0||comes||story->playing()||traveller.changing()||menu->fights())return;
        menuOpen=!menuOpen;
        if(!menuOpen){menu->notifyPageKey(0);blockDash();}
        else menu->notifyPageKey(std::hash<std::string>{}(menu->menu().page())+1);
        sounds.play(Menu::eventName(menuOpen?Menu::Event::ok:Menu::Event::back));
    };
    const auto togglePause=[&]{
        if(overlay!=Overlay::none){
            if(overlay==Overlay::pause){overlay=Overlay::none;blockDash();sounds.play(Menu::eventName(Menu::Event::back));}
            else closeOverlay();
            return;
        }
        if(fallen>=0||comes)return;
        openOverlay(Overlay::pause);
    };
    const auto toggleMapOrBattleQuick=[&]{
        if(overlay==Overlay::battleQuick){overlay=Overlay::none;blockDash();sounds.play(Menu::eventName(Menu::Event::back));return;}
        if(overlay!=Overlay::none)return;
        if(menuOpen&&menu&&menu->fights()){openOverlay(Overlay::battleQuick);return;}
        if(!menuOpen&&fallen<0){
            prefs.minimap=!prefs.minimap;
            prefs.save(settings);
            toast(prefs.minimap?"Minimap: On":"Minimap: Off",45);
        }
    };
    const auto cycleSpeed=[&]{
        prefs.gameSpeed=prefs.gameSpeed==1?2:prefs.gameSpeed==2?4:1;
        prefs.save(settings);
        toast("Game speed: "+std::to_string(prefs.gameSpeed)+"x",45);
    };

    for(bool running=true;running;){
        const auto frameStart=Clock::now();
        const bool nintendo=(stage.padFamily==2);
        const bool touchEnabled=(prefs.touchPadMode==1)||(prefs.touchPadMode==0&&touchSeen);
        int outW=0,outH=0;
        SDL_GetRendererOutputSize(renderer.get(),&outW,&outH);
        const auto szNow=stage.size(&prefs);
        const TouchPadLayout padLayout=touchPadLayout(outW,outH,szNow.dest);

        for(SDL_Event e;SDL_PollEvent(&e);){
            if(e.type==SDL_QUIT)return Left::closed;
            if(e.type==SDL_WINDOWEVENT){
                if(e.window.event==SDL_WINDOWEVENT_FOCUS_LOST||e.window.event==SDL_WINDOWEVENT_MINIMIZED)windowFocused=false;
                else if(e.window.event==SDL_WINDOWEVENT_FOCUS_GAINED||e.window.event==SDL_WINDOWEVENT_RESTORED){windowFocused=true;next=Clock::now()+gameTick;}
                continue;
            }
            if(stage.padEvent(e)){
                if(menu)menu->setPadFamily(stage.padFamily);
                continue;
            }
            // Touch input handling (touch_pad.h).
            if(e.type==SDL_FINGERDOWN||e.type==SDL_FINGERMOTION||e.type==SDL_FINGERUP){
                touchSeen=true;
                const int tx=int(std::lround(e.tfinger.x*outW)),ty=int(std::lround(e.tfinger.y*outH));
                const TouchControl hit=(e.type==SDL_FINGERUP)?TouchControl::none:touchHit(padLayout,tx,ty);
                const TouchControl prev=fingers.count(e.tfinger.fingerId)?fingers[e.tfinger.fingerId]:TouchControl::none;
                if(e.type==SDL_FINGERUP)fingers.erase(e.tfinger.fingerId);
                else fingers[e.tfinger.fingerId]=hit;
                if(e.type==SDL_FINGERDOWN&&hit!=TouchControl::none){
                    if(hit==TouchControl::pause)togglePause();
                    else if(hit==TouchControl::menu){
                        if(overlay!=Overlay::none)closeOverlay();
                        else if(menuOpen&&menu&&menu->fights())toggleMapOrBattleQuick();
                        else togglePartyMenu();
                    }else if(hit==TouchControl::confirm){
                        if(overlay!=Overlay::none||menuOpen||(menu&&menu->speaking())||fallen>=0)dispatchUiKey(Menu::Key::ok,false);
                        else ask();
                    }else if(hit==TouchControl::cancel){
                        if(overlay!=Overlay::none||menuOpen||(menu&&menu->speaking())||fallen>=0)dispatchUiKey(Menu::Key::back,false);
                    }else if(overlay!=Overlay::none||menuOpen||fallen>=0){
                        const Menu::Key k=hit==TouchControl::up?Menu::Key::up:hit==TouchControl::down?Menu::Key::down:hit==TouchControl::left?Menu::Key::left:Menu::Key::right;
                        dispatchUiKey(k,false);
                    }
                }else if(e.type==SDL_FINGERDOWN&&hit==TouchControl::none){
                    // Direct tap on menu/overlay/speech outside pad buttons.
                    if(overlay!=Overlay::none&&menu){
                        const auto spec=buildOverlay();
                        if(menu->settingsCommandHit(outW,outH,spec.page,tx,ty)==pageBackKey)closeOverlay();
                        else if(const auto line=menu->settingsHit(outW,outH,spec.page,tx,ty)){overlayCursor=int(*line);handleOverlayKey(Menu::Key::ok,false);}
                    }else if(menu&&menu->speaking())menu->goOnSpeaking();
                    else if(menuOpen&&menu){menuOpen=menu->click(tx,ty);if(!menuOpen)blockDash();sounds.play(Menu::eventName(menu->event()));}
                }
                (void)prev;
                continue;
            }
            // Global hotkeys (Fullscreen F11 / Alt+Enter, Screenshot F12, Game Speed G, Pause P/F10).
            if(e.type==SDL_KEYDOWN&&!e.key.repeat){
                const unsigned k=portableKey(e.key.keysym.sym);
                const bool alt=(e.key.keysym.mod&KMOD_ALT)!=0;
                if(actionMatchesKey(controls,26,k)||(alt&&(e.key.keysym.sym==SDLK_RETURN||e.key.keysym.sym==SDLK_KP_ENTER))){
                    prefs.fullscreen=!prefs.fullscreen;stage.setFullscreen(prefs.fullscreen);prefs.save(settings);
                    continue;
                }
                if(actionMatchesKey(controls,27,k)){
                    const auto saved=stage.saveScreenshot(programFolder()/"screenshots");
                    toast(saved.empty()?"Screenshot failed.":"Saved screenshot: "+saved);
                    continue;
                }
                if(actionMatchesKey(controls,gameSpeedControl,k)){
                    cycleSpeed();
                    continue;
                }
                if(actionMatchesKey(controls,pauseControl,k)||actionMatchesKey(controls,25,k)){
                    togglePause();
                    continue;
                }
                if(actionMatchesKey(controls,minimapControl,k)){
                    toggleMapOrBattleQuick();
                    continue;
                }
            }
            if(e.type==SDL_CONTROLLERBUTTONDOWN&&controls.controller){
                const unsigned b=portableButton(e.cbutton.button,nintendo);
                if(actionMatchesPad(controls,pauseControl,b)){togglePause();continue;}
                if(actionMatchesPad(controls,minimapControl,b)){toggleMapOrBattleQuick();continue;}
            }

            // Overlay active (Pause / Boosts / Display / Graphics / Gameplay / Battle Quick Menu).
            if(overlay!=Overlay::none){
                if(e.type==SDL_KEYDOWN){
                    const unsigned k=portableKey(e.key.keysym.sym);
                    if(actionMatchesKey(controls,upControl,k))handleOverlayKey(Menu::Key::up,false);
                    else if(actionMatchesKey(controls,downControl,k))handleOverlayKey(Menu::Key::down,false);
                    else if(actionMatchesKey(controls,leftControl,k))handleOverlayKey(Menu::Key::left,false);
                    else if(actionMatchesKey(controls,rightControl,k))handleOverlayKey(Menu::Key::right,false);
                    else if(actionMatchesKey(controls,confirmControl,k))handleOverlayKey(Menu::Key::ok,false);
                    else if(actionMatchesKey(controls,cancelControl,k)||actionMatchesKey(controls,partyMenuControl,k))handleOverlayKey(Menu::Key::back,false);
                }else if(e.type==SDL_CONTROLLERBUTTONDOWN&&controls.controller){
                    const unsigned b=portableButton(e.cbutton.button,nintendo);
                    if(actionMatchesPad(controls,upControl,b))handleOverlayKey(Menu::Key::up,true);
                    else if(actionMatchesPad(controls,downControl,b))handleOverlayKey(Menu::Key::down,true);
                    else if(actionMatchesPad(controls,leftControl,b))handleOverlayKey(Menu::Key::left,true);
                    else if(actionMatchesPad(controls,rightControl,b))handleOverlayKey(Menu::Key::right,true);
                    else if(actionMatchesPad(controls,confirmControl,b))handleOverlayKey(Menu::Key::ok,true);
                    else if(actionMatchesPad(controls,cancelControl,b)||actionMatchesPad(controls,partyMenuControl,b))handleOverlayKey(Menu::Key::back,true);
                }else if(menu&&e.type==SDL_MOUSEMOTION){
                    const auto at=dots(e.motion.x,e.motion.y);
                    const auto spec=buildOverlay();
                    menu->setPointer(true,false);
                    if(const auto line=menu->settingsHit(outW,outH,spec.page,at[0],at[1]))overlayCursor=int(*line);
                }else if(menu&&e.type==SDL_MOUSEBUTTONDOWN&&e.button.button==SDL_BUTTON_LEFT){
                    const auto at=dots(e.button.x,e.button.y);
                    const auto spec=buildOverlay();
                    menu->setPointer(true,false);
                    const auto cmd=menu->settingsCommandHit(outW,outH,spec.page,at[0],at[1]);
                    if(cmd==pageBackKey)closeOverlay();
                    else if(cmd==settingsLessKey)handleOverlayKey(Menu::Key::left,false);
                    else if(const auto line=menu->settingsHit(outW,outH,spec.page,at[0],at[1])){overlayCursor=int(*line);handleOverlayKey(Menu::Key::ok,false);}
                }else if(e.type==SDL_MOUSEBUTTONDOWN&&e.button.button==SDL_BUTTON_RIGHT){
                    handleOverlayKey(Menu::Key::back,false);
                }else if(e.type==SDL_MOUSEWHEEL&&e.wheel.y){
                    handleOverlayKey(e.wheel.y>0?Menu::Key::up:Menu::Key::down,false);
                }
                continue;
            }

            // Speech box active.
            if(menu&&menu->speaking()){
                if((e.type==SDL_KEYDOWN&&!e.key.repeat&&(actionMatchesKey(controls,confirmControl,portableKey(e.key.keysym.sym))||actionMatchesKey(controls,cancelControl,portableKey(e.key.keysym.sym))||actionMatchesKey(controls,partyMenuControl,portableKey(e.key.keysym.sym))))||
                   (e.type==SDL_CONTROLLERBUTTONDOWN&&controls.controller&&(actionMatchesPad(controls,confirmControl,portableButton(e.cbutton.button,nintendo))||actionMatchesPad(controls,cancelControl,portableButton(e.cbutton.button,nintendo))))||
                   (e.type==SDL_MOUSEBUTTONDOWN&&e.button.button==SDL_BUTTON_LEFT)){
                    menu->goOnSpeaking();
                    if(!menu->speaking())blockDash();
                }
                continue;
            }

            // Game Over screen.
            if(fallen>=0&&!menuOpen){
                const bool pad=e.type==SDL_CONTROLLERBUTTONDOWN;
                if(menu->asking()&&e.type==SDL_MOUSEMOTION){const auto at=dots(e.motion.x,e.motion.y);menu->answerAt(at[0],at[1],false);}
                else if(menu->asking()&&e.type==SDL_MOUSEBUTTONDOWN&&e.button.button==SDL_BUTTON_LEFT){const auto at=dots(e.button.x,e.button.y);menu->answerAt(at[0],at[1],true);}
                else if((pad&&controls.controller)||e.type==SDL_KEYDOWN||e.type==SDL_MOUSEBUTTONDOWN){
                    if(!menu->asking()){if(fallen>=fallenWords&&!(e.type==SDL_KEYDOWN&&e.key.repeat))whatNow();}
                    else{
                        const unsigned k=e.type==SDL_KEYDOWN?portableKey(e.key.keysym.sym):0;
                        const unsigned b=pad?portableButton(e.cbutton.button,nintendo):0;
                        if(pad?actionMatchesPad(controls,upControl,b):actionMatchesKey(controls,upControl,k))menu->answer(Menu::Key::up);
                        else if(pad?actionMatchesPad(controls,downControl,b):actionMatchesKey(controls,downControl,k))menu->answer(Menu::Key::down);
                        else if(pad?actionMatchesPad(controls,confirmControl,b):actionMatchesKey(controls,confirmControl,k))menu->answer(Menu::Key::ok);
                        else continue;
                        sounds.play(Menu::eventName(menu->event()));
                    }
                }
                continue;
            }

            // Party Menu / Battle active.
            if(menuOpen){
                if(e.type==SDL_KEYDOWN){
                    const unsigned k=portableKey(e.key.keysym.sym);
                    if(actionMatchesKey(controls,upControl,k))act(Menu::Key::up,false);
                    else if(actionMatchesKey(controls,downControl,k))act(Menu::Key::down,false);
                    else if(actionMatchesKey(controls,leftControl,k))act(Menu::Key::left,false);
                    else if(actionMatchesKey(controls,rightControl,k))act(Menu::Key::right,false);
                    else if(actionMatchesKey(controls,confirmControl,k))act(Menu::Key::ok,false);
                    else if(actionMatchesKey(controls,cancelControl,k)||actionMatchesKey(controls,partyMenuControl,k)||k==desktop::keyBack)act(Menu::Key::back,false);
                    else if(actionMatchesKey(controls,previousMemberControl,k))act(Menu::Key::previous,false);
                    else if(actionMatchesKey(controls,nextMemberControl,k))act(Menu::Key::next,false);
                    else if(k=='Z')act(Menu::Key::less,false);
                    else if(k=='X')act(Menu::Key::more,false);
                    else if(actionMatchesKey(controls,optimizeControl,k)||actionMatchesKey(controls,sortControl,k)||actionMatchesKey(controls,shopModeControl,k))act(Menu::Key::order,false);
                }else if(e.type==SDL_CONTROLLERBUTTONDOWN&&controls.controller){
                    const unsigned b=portableButton(e.cbutton.button,nintendo);
                    if(actionMatchesPad(controls,upControl,b))act(Menu::Key::up,true);
                    else if(actionMatchesPad(controls,downControl,b))act(Menu::Key::down,true);
                    else if(actionMatchesPad(controls,leftControl,b))act(Menu::Key::left,true);
                    else if(actionMatchesPad(controls,rightControl,b))act(Menu::Key::right,true);
                    else if(actionMatchesPad(controls,confirmControl,b))act(Menu::Key::ok,true);
                    else if(actionMatchesPad(controls,cancelControl,b)||(actionMatchesPad(controls,partyMenuControl,b)&&!(menu&&menu->fights())))act(Menu::Key::back,true);
                    else if(actionMatchesPad(controls,previousMemberControl,b))act(Menu::Key::previous,true);
                    else if(actionMatchesPad(controls,nextMemberControl,b))act(Menu::Key::next,true);
                    else if(b==desktop::padX)act(Menu::Key::less,true);
                    else if(b==desktop::padY)act(Menu::Key::more,true);
                    else if(b==desktop::padRightThumb||b==desktop::padLeftThumb)act(Menu::Key::order,true);
                }else if(e.type==SDL_MOUSEMOTION){const auto at=dots(e.motion.x,e.motion.y);menu->move(at[0],at[1]);}
                else if(e.type==SDL_MOUSEBUTTONDOWN&&e.button.button==SDL_BUTTON_LEFT){const auto at=dots(e.button.x,e.button.y);menuOpen=menu->click(at[0],at[1]);if(!menuOpen)blockDash();sounds.play(Menu::eventName(menu->event()));}
                else if(e.type==SDL_MOUSEBUTTONDOWN&&e.button.button==SDL_BUTTON_RIGHT)act(Menu::Key::back,false);
                else if(e.type==SDL_MOUSEWHEEL&&e.wheel.y)menu->turn(e.wheel.y);
                continue;
            }

            // Field exploration input (regular FFSeraph bindings: Esc / Y(Xbox/PS) or X(Nintendo) opens Party Menu).
            if(e.type==SDL_KEYDOWN&&!e.key.repeat){
                const unsigned k=portableKey(e.key.keysym.sym);
                if(actionMatchesKey(controls,partyMenuControl,k)){
                    if(menu)togglePartyMenu();
                    else togglePause();
                }else if(actionMatchesKey(controls,confirmControl,k)){
                    ask();
                }
            }else if(e.type==SDL_CONTROLLERBUTTONDOWN&&controls.controller){
                const unsigned b=portableButton(e.cbutton.button,nintendo);
                if(actionMatchesPad(controls,partyMenuControl,b)){
                    if(menu)togglePartyMenu();
                    else togglePause();
                }else if(actionMatchesPad(controls,confirmControl,b)){
                    ask();
                }
            }
        }

        // Left analog stick navigation in overlays, menus, and Game Over prompts.
        if(stage.pad&&controls.controller&&(overlay!=Overlay::none||menuOpen||(fallen>=0&&menu&&menu->asking()))){
            if(const auto dir=stick.poll(stage.pad.get())){
                const Menu::Key k=*dir==0?Menu::Key::up:*dir==1?Menu::Key::down:*dir==2?Menu::Key::left:Menu::Key::right;
                dispatchUiKey(k,true);
            }
        }else{
            stick.reset();
        }

        // Focus-loss and Pause audio/simulation freeze.
        const bool paused=(!windowFocused)||(overlay!=Overlay::none);
        if(paused!=audioPaused){
            audioPaused=paused;
            if(device)device->pause(paused);
            sounds.pause(paused);
        }

        // Frame pacing via shared scheduleFrame (30 Hz base, 1x/2x/4x speed, music at normal 1x wall-clock tempo).
        const auto now=Clock::now();
        const double wallMs=std::clamp(std::chrono::duration<double,std::milli>(now-lastWall).count(),0.0,100.0);
        lastWall=now;
        int baseDue=0;
        if(paused){
            next=now+gameTick;
        }else{
            const bool activePlay=(!menuOpen||(menu&&menu->fights()))&&!(menu&&menu->speaking())&&fallen<0;
            baseDue=scheduleFrame(now,next,activePlay,prefs.gameSpeed);
        }
        const int simDue=baseDue*(paused?0:std::max(1,prefs.gameSpeed));

        listen();
        if(!menuOpen)listening.stop(); // a song one listened to in the menu does not go on outside it
        songsHere(false);
        battleSongs();
        sounds.map(!menuOpen&&fallen<0&&!paused);
        if(!paused)music.tick(wallMs);

        // Update dashHold guard on the field: only clear dashBlocked once Cancel/Dash is released.
        const bool dashKeyHeld=actionHeld(controls,stage.pad.get(),nintendo,dashControl)||
                               actionHeld(controls,stage.pad.get(),nintendo,cancelControl)||
                               touchCancelHeld();
        if(!dashKeyHeld)dashBlocked=false;
        const bool dashActive=dashKeyHeld&&!dashBlocked;

        if(!paused&&menuOpen&&menu&&menu->fights()){ // battle clock runs at 60 Hz * gameSpeed
            const bool runs=
                (actionHeld(controls,stage.pad.get(),nintendo,previousMemberControl)&&actionHeld(controls,stage.pad.get(),nintendo,nextMemberControl))||
                (stage.pad&&controls.controller&&SDL_GameControllerGetButton(stage.pad.get(),SDL_CONTROLLER_BUTTON_LEFTSHOULDER)&&SDL_GameControllerGetButton(stage.pad.get(),SDL_CONTROLLER_BUTTON_RIGHTSHOULDER));
            for(int step=0;step<2*simDue&&menuOpen;++step)menuOpen=menu->step(runs);
            if(!menuOpen)blockDash();
        }
        if(leftFor)return *leftFor;

        for(int step=0;step<simDue;++step){
            if(toastSteps>0)--toastSteps;
            if(fallen>=0){if(fallen<fallenWords)++fallen;continue;}
            // Nobody walks while the menu is open or somebody speaks; a countdown goes on.
            effects.tick();
            if(menu&&menu->speaking()){story->passes();continue;}
            if(comes){ // nobody moves any more
                story->passes();
                if(++closing<=closingSteps)continue;
                if(menu->meet(*comes))menuOpen=true;else waited=nullptr;
                comes.reset();closing=0;
                continue;
            }
            if(menuOpen){
                story->passes();
                if(!story->runOut())continue;
                menu->breakOff();menuOpen=false;blockDash();
            }
            const int before=traveller.arrivals();
            story->tick(heldDirection(controls,stage.pad.get(),nintendo,activeTouchDir()),dashActive);
            if(traveller.arrivals()!=before){
                effects.came();
                // Auto-save recovery checkpoint on map transitions (never overwrites manual slots 1..30).
                if(menu&&!story->playing()&&fallen<0)saves.saveRecovery(menu->menu().rules(),menu->menu().game());
            }
            show();
            if(menu&&traveller.arrived()&&!story->playing()&&fallen<0){
                if(const auto* w=traveller.waits())meets(*w);
                else if(const auto* here=story->change();here&&here->peace);
                else if(const auto met=menu->menu().rules().walked(menu->menu().game(),traveller.map(),traveller.walker().x(),traveller.walker().y());met.battle>=0){comes=met;closing=0;}
            }
            if(traveller.place()!=shownPlace)arrive();
            else if(placeSteps>0&&!menuOpen)--placeSteps;
        }
        if(paused&&toastSteps>0&&wallMs>=33.0)--toastSteps;

        const auto sz=stage.size(&prefs);
        const int width=sz.width,height=sz.height,scale=sz.scale;
        if(width>0&&height>0){
            int outputWidth=0,outputHeight=0;
            SDL_GetRendererOutputSize(renderer.get(),&outputWidth,&outputHeight);
            SDL_SetRenderDrawColor(renderer.get(),0,0,0,255);
            SDL_RenderClear(renderer.get());
            if(menuOpen){
                menu->draw(outputWidth,outputHeight);
                if(menu->fights())countdown(width,scale,30,sz.dest.x,sz.dest.y);
            }else if(fallen>=0){
                menu->drawWords(outputWidth,outputHeight,"G A M E   O V E R");
                SDL_SetRenderDrawBlendMode(renderer.get(),SDL_BLENDMODE_BLEND);
                SDL_SetRenderDrawColor(renderer.get(),0,0,0,std::uint8_t(255-255*fallen/fallenWords));
                SDL_RenderFillRect(renderer.get(),nullptr);
                if(menu->asking())menu->drawQuestion(outputWidth,outputHeight);
            }else{
                if(!texture||width!=textureWidth||height!=textureHeight){
                    texture.reset(SDL_CreateTexture(renderer.get(),SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_STREAMING,width,height));
                    if(!texture)throw std::runtime_error(std::string("The picture could not be made: ")+SDL_GetError());
                    textureWidth=width;textureHeight=height;
                }
                traveller.party().setMiddle(effects.middle(traveller.walker().pixelX(),traveller.walker().pixelY(),traveller.walker().map().dots));
                const auto frame=traveller.render(width,height);
                SDL_UpdateTexture(texture.get(),nullptr,frame.rgba.data(),width*4);
                const auto trembles=effects.trembles();
                const SDL_Rect vpClip{sz.viewport.x,sz.viewport.y,sz.viewport.width,sz.viewport.height};
                SDL_RenderSetClipRect(renderer.get(),&vpClip);
                const SDL_Rect to{sz.dest.x+trembles[0]*scale,sz.dest.y+trembles[1]*scale,sz.dest.width,sz.dest.height};
                SDL_RenderCopy(renderer.get(),texture.get(),nullptr,&to);
                const auto flash=effects.flash();
                for(const auto& c:{flash,Effects::Cover{0,0,0,std::uint8_t(effects.dark())}})if(c.alpha){
                    SDL_SetRenderDrawBlendMode(renderer.get(),SDL_BLENDMODE_BLEND);
                    SDL_SetRenderDrawColor(renderer.get(),c.red,c.green,c.blue,c.alpha);
                    SDL_RenderFillRect(renderer.get(),&vpClip);
                    SDL_SetRenderDrawBlendMode(renderer.get(),SDL_BLENDMODE_NONE);
                }
                countdown(width,scale,6,sz.dest.x,sz.dest.y);
                // Field minimap (top-right corner, matching regular FFSeraph).
                if(prefs.minimap&&!story->playing()&&!(menu&&menu->speaking())){
                    const auto mm=renderMinimap(traveller,menu?&menu->menu().game():nullptr);
                    if(!mm.rgba.empty()){
                        if(!minimapTex||mm.width!=minimapW||mm.height!=minimapH){
                            minimapTex.reset(SDL_CreateTexture(renderer.get(),SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_STREAMING,mm.width,mm.height));
                            if(minimapTex)SDL_SetTextureBlendMode(minimapTex.get(),SDL_BLENDMODE_BLEND);
                            minimapW=mm.width;minimapH=mm.height;
                        }
                        if(minimapTex){
                            SDL_UpdateTexture(minimapTex.get(),nullptr,mm.rgba.data(),mm.width*4);
                            const int mmScale=std::max(1,scale);
                            const int topPad=((menu?menu->menu().game().story.clock:untold.clock)>=0)?32*scale:8*scale;
                            const SDL_Rect dst{sz.viewport.right()-mm.width*mmScale-8*mmScale,sz.viewport.y+topPad,mm.width*mmScale,mm.height*mmScale};
                            SDL_RenderCopy(renderer.get(),minimapTex.get(),nullptr,&dst);
                        }
                    }
                }
                if(comes&&closing>0){ // bars close over the picture from both sides in turn
                    SDL_SetRenderDrawColor(renderer.get(),0,0,0,255);
                    const int bar=8*scale,wide=sz.viewport.width,shut=wide*std::min(closing,closingSteps)/closingSteps;
                    for(int row=0;row*bar<sz.viewport.height;++row){const SDL_Rect over{sz.viewport.x+(row%2?wide-shut:0),sz.viewport.y+row*bar,shut,bar};SDL_RenderFillRect(renderer.get(),&over);}
                }
                SDL_RenderSetClipRect(renderer.get(),nullptr);
                if(menu&&menu->speaking()){
                    menu->drawSpeech(outputWidth,outputHeight);
                }else if(words.ready()&&!story->playing()){
                    // Clean field viewport: show ONLY contextual prompts (vehicle boarding / dive / dismount), matching regular FFSeraph.
                    if(const auto offer=traveller.offer();!offer.empty()){
                        const std::string prompt="Enter: "+offer;
                        const int high=words.lineHeight()+10,wide=words.width(prompt)+18;
                        painter.box(8,height-high-8,wide,high,scale,sz.dest.x,sz.dest.y);
                        painter.words(words,prompt,17+sz.dest.x/std::max(1,scale),height-high-3+sz.dest.y/std::max(1,scale),scale);
                    }
                }
                // Temporary place name banner or toast notice (top-center).
                const std::string banner=(toastSteps>0&&!toastText.empty())?toastText:(!traveller.said().empty()?traveller.said():(placeSteps>0?shownPlace:std::string{}));
                if(!banner.empty()&&words.ready()){
                    const int high=words.lineHeight()+10,wide=words.width(banner)+18;
                    painter.box((width-wide)/2,6,wide,high,scale,sz.dest.x,sz.dest.y);
                    painter.words(words,banner,(width-wide)/2+9+sz.dest.x/std::max(1,scale),11+sz.dest.y/std::max(1,scale),scale);
                }
            }
            // Pause / Options / Boosts / Battle Quick Menu overlay.
            if(overlay!=Overlay::none&&menu){
                SDL_SetRenderDrawBlendMode(renderer.get(),SDL_BLENDMODE_BLEND);
                SDL_SetRenderDrawColor(renderer.get(),0,0,0,150);
                SDL_RenderFillRect(renderer.get(),nullptr);
                SDL_SetRenderDrawBlendMode(renderer.get(),SDL_BLENDMODE_NONE);
                menu->drawSettingsOverlay(outputWidth,outputHeight,buildOverlay().page);
            }
            // Toast notice over menu/battle when menu is open.
            if(menuOpen&&overlay==Overlay::none&&toastSteps>0&&!toastText.empty()&&menu){
                menu->drawStatusBox(outputWidth,outputHeight,8,8,toastText,true);
            }
            // Frame rate overlay (Hidden / FPS / FPS and timings).
            if(prefs.fpsOverlay>0&&menu){
                std::ostringstream os;
                os<<shownFps<<" FPS";
                if(prefs.fpsOverlay>=2)os<<"  "<<std::fixed<<std::setprecision(1)<<lastFrameMs<<" ms";
                if(prefs.gameSpeed>1)os<<"  "<<prefs.gameSpeed<<"x";
                menu->drawStatusBox(outputWidth,outputHeight,6,6,os.str(),false);
            }
            // On-screen touch pad when enabled or touch has been used.
            if(touchEnabled&&overlay==Overlay::none&&fallen<0){
                drawTouchPad(renderer.get(),words,padLayout,activeTouchAny());
            }
            SDL_RenderPresent(renderer.get());
            ++fpsFrames;
            const auto frameEnd=Clock::now();
            lastFrameMs=std::chrono::duration<double,std::milli>(frameEnd-frameStart).count();
            if(std::chrono::duration_cast<std::chrono::milliseconds>(frameEnd-fpsWindowStart).count()>=500){
                const double sec=std::chrono::duration<double>(frameEnd-fpsWindowStart).count();
                shownFps=sec>0.0?int(std::lround(double(fpsFrames)/sec)):0;
                fpsFrames=0;fpsWindowStart=frameEnd;
            }
        }
        SDL_Delay(1);
    }
    return Left::back;
}

// Places for saved games that are not kept: the list shows them, no file is written.
struct ShownSaves final:Saves {
    std::vector<Slot> all=std::vector<Slot>(std::size_t(savedGameSlots));
    std::vector<Slot> slots() override {return all;}
    std::string save(std::size_t at,const Rules& rules,const Game& game) override {
        SaveCard card;card.savedAt=1700000000;card.seconds=std::uint32_t(4000*(at+1));
        for(const int who:game.party)if(who>=0){card.party.push_back(who);card.jobs.push_back(game.characters[std::size_t(who)].job);}
        if(!card.party.empty()){card.leader=rules.name("characters",card.party[0]);card.level=rules.levels()?game.characters[std::size_t(card.party[0])].level:0;}
        all.at(at)={true,std::move(card),""};
        return {};
    }
    std::string load(std::size_t,const Rules&,Game&) override {return "These are only shown.";}
    std::string erase(std::size_t at) override {all.at(at)={};return {};}
};

// For whoever builds a module or a page: every page of its menu, in every
// look, as pictures in a folder, without a window. They show the module's
// own pictures and names, so they stay on the machine they are made on.
int drawPages(const std::filesystem::path& folder,const std::filesystem::path& out,int width,int height){
    const auto module=loadModule(folder);
    if(SDL_Init(0)!=0)throw std::runtime_error(SDL_GetError());
    Owned<SDL_Surface,SDL_FreeSurface> surface(SDL_CreateRGBSurfaceWithFormat(0,width,height,32,SDL_PIXELFORMAT_RGBA32),SDL_FreeSurface);
    Owned<SDL_Renderer,SDL_DestroyRenderer> renderer(surface?SDL_CreateSoftwareRenderer(surface.get()):nullptr,SDL_DestroyRenderer);
    if(!renderer)throw std::runtime_error(SDL_GetError());
    std::filesystem::create_directories(out);
    int drawn=0;
    Settings nowhere;
    MenuWindow window(renderer.get(),module,programFolder(),nowhere);
    auto& menu=window.menu();
    ShownSaves places;
    menu.saves=&places;
    Music music(module.folder,module.tables); // for the page that lists the songs; nobody hears it
    Listening listening(music,module.tables);
    menu.jukebox=&listening;
    using Key=Menu::Key;
    for(std::size_t look=0;look<menu.options[0].values.size();++look){
        const auto home=[&]{while(!menu.page().empty()||menu.choosing())window.press(Key::back,false);};
        const auto to=[&](const std::string& page){
            home();
            for(std::size_t i=0;i<menu.entries().size();++i)if(menu.entries()[i]==page){menu.stand(i);window.press(Key::ok,false);}
            if(menu.choosing())window.press(Key::ok,false);
            return menu.page()==page;
        };
        const auto shot=[&](const std::string& name){
            window.draw(width,height);
            window.capture(out/(std::to_string(look)+"-"+name+".bmp"));
            ++drawn;
        };
        if(to("config")){
            for(std::size_t k=0;k<menu.options[0].values.size()&&menu.options[0].at!=look;++k)window.press(Key::right,false);
            shot("config");
        }
        home();shot("first");
        if(menu.members().size()>1)for(std::size_t i=0;i<menu.entries().size();++i)if(menu.entries()[i]=="status"){menu.stand(i);window.press(Key::ok,false);shot("whose");}
        if(to("items"))shot("items-new-game");
        if(to("cheats")){shot("cheats");if(look==0&&menu.cheat("everything"))window.press(Key::ok,false);}
        const auto cheat=[&](Menu::Cheat which){
            const auto offered=menu.cheats();
            if(const auto at=std::find(offered.begin(),offered.end(),which);at!=offered.end()&&to("cheats")){menu.stand(std::size_t(at-offered.begin()));window.press(Key::ok,false);}
        };
        if(to("items")){
            shot("items");
            for(std::size_t i=0;!menu.listOpen()&&menu.stand(i);++i)window.press(Key::ok,false);
            if(menu.listOpen()){shot("items-whom");window.press(Key::back,false);}
        }
        if(to("magic")){
            shot("magic");
            for(std::size_t i=0;!menu.listOpen()&&menu.stand(i);++i)window.press(Key::ok,false);
            if(menu.listOpen()){shot("magic-whom");window.press(Key::back,false);}
        }
        if(to("magic")&&menu.rules().stocks()){
            window.press(Key::order,false);
            if(menu.listOpen()){shot("exchange-whom");window.press(Key::ok,false);shot("exchange-what");home();}
        }
        if(to("gf")){shot("gf");window.press(Key::ok,false);if(menu.listOpen()){shot("gf-list");window.press(Key::back,false);}}
        if(to("junction")){
            for(std::size_t i=0;look==0&&i<4&&menu.stand(i);++i)window.press(Key::ok,false);
            shot("junction");
            for(int leaf=1;leaf<menu.leaves();++leaf){
                window.press(Key::right,false);
                for(std::size_t i=0;look==0&&i<8&&menu.stand(i);++i){window.press(Key::ok,false);if(menu.listOpen()){window.press(Key::down,false);window.press(Key::ok,false);}}
                menu.stand(1);shot("junction-"+std::to_string(leaf+1));
                window.press(Key::ok,false);
                if(menu.listOpen()){window.press(Key::down,false);window.press(Key::down,false);shot("junction-"+std::to_string(leaf+1)+"-list");window.press(Key::back,false);}
            }
        }
        if(to("equipment")){shot("equipment");window.press(Key::ok,false);if(menu.listOpen()){window.press(Key::down,false);shot("equipment-list");window.press(Key::back,false);}}
        if(to("equipment")&&menu.arranges()){
            window.press(Key::up,false);shot("equipment-bar");
            window.press(Key::ok,false);shot("equipment-strongest");
            window.press(Key::back,false);
        }
        if(to("materia")){shot("materia");window.press(Key::ok,false);if(menu.listOpen()){window.press(Key::down,false);shot("materia-list");window.press(Key::back,false);}}
        if(to("cheats"))for(std::size_t i=0;i<menu.cheats().size();++i)if(menu.cheats()[i]==Menu::Cheat::abilities&&look==0){menu.stand(i);window.press(Key::ok,false);}
        if(to("jobs")){
            shot("jobs");
            window.press(Key::ok,false);
            if(!menu.inBar()){
                for(int k=0;k<look+2;++k)window.press(Key::right,false); // another job in every look
                shot("jobs-cursor");
                window.press(Key::ok,false);shot("jobs-look");
                window.press(Key::right,false);shot("jobs-look-2");
                window.press(Key::ok,false);
                if(menu.page()!="jobs")to("jobs");
                shot("jobs-taken");
                if(!menu.inBar())window.press(Key::back,false);
                window.press(Key::right,false);window.press(Key::ok,false);window.press(Key::ok,false);shot("jobs-raise");
                window.press(Key::back,false);
            }
        }
        if(to("abilities")&&menu.onCells()){
            shot("cells");
            window.press(Key::ok,false);
            for(int k=0;k<9;++k)window.press(Key::down,false);
            shot("cells-list");
            window.press(Key::ok,false);shot("cells-set");
            window.press(Key::order,false);window.press(Key::ok,false);shot("cells-sorted");
            window.press(Key::back,false);
        }else if(to("abilities")){
            shot("abilities");
            for(std::size_t i=0,set=0;set<=look&&menu.stand(i);++i){window.press(Key::ok,false);set+=menu.event()==Menu::Event::worn;} // one more in every look
            shot("abilities-set");
            home();
        }
        if(to("magic")&&menu.byCommand()){ // the first command that is on, its spells, and somebody to cast one on
            shot("magic-commands");
            const auto lists=menu.spellLists();
            for(std::size_t i=0;i<lists.size();++i)if(lists[i].on){menu.stand(i);break;}
            shot("magic-command");
            window.press(Key::ok,false);
            if(!menu.onCommands()){
                for(int k=0;k<4;++k)window.press(k%2?Key::down:Key::right,false);
                shot("magic-spells");
                for(std::size_t i=0;!menu.listOpen()&&menu.stand(i);++i)window.press(Key::ok,false);
                if(menu.listOpen()){shot("magic-target");window.press(Key::order,false);shot("magic-all");window.press(Key::back,false);}
            }
        }
        if(to("status")){shot("status");for(int leaf=1;leaf<menu.leaves();++leaf){window.press(Key::right,false);shot("status-"+std::to_string(leaf+1));}}
        if(to("limit")){
            shot("limit");
            for(std::size_t i=0;!menu.listOpen()&&menu.stand(i);++i)window.press(Key::ok,false);
            if(menu.listOpen()){shot("limit-set");window.press(Key::back,false);}
        }
        if(menu.openShop(0)){
            shot("shop");window.press(Key::ok,false);shot("shop-buy");window.press(Key::ok,false);window.press(Key::right,false);shot("shop-buy-many");
            while(menu.page()=="shop")window.press(Key::back,false);
            menu.openShop(0);window.press(Key::right,false);window.press(Key::ok,false);shot("shop-sell");
            while(menu.page()=="shop")window.press(Key::back,false);
            if(cheat(Menu::Cheat::shops),menu.page()=="shops")shot("shops");
            const auto& shops=*menu.rules().shops();
            for(std::size_t i=0;i<shops.count();++i)if(shops.makes(i)&&shops.there(i)){ // one that makes things of others
                home();cheat(Menu::Cheat::room);home();cheat(Menu::Cheat::gil);home();menu.openShop(i);shot("shop-makes");
                window.press(Key::ok,false);window.press(Key::down,false);shot("shop-makes-list");
                window.press(Key::ok,false);window.press(Key::right,false);shot("shop-makes-many");window.press(Key::ok,false);shot("shop-made");
                break;
            }
        }
        if(cheat(Menu::Cheat::songs),menu.page()=="songs"){shot("songs");menu.stand(1);window.press(Key::ok,false);shot("songs-one-plays");home();}
        if(menu.rules().refining()&&look==0){cheat(Menu::Cheat::teach);cheat(Menu::Cheat::room);}
        if(to("ability")){
            shot("ability");
            for(const auto kind:{Stuff::Kind::spell,Stuff::Kind::thing}){ // one that makes spells, one that makes things
                const auto all=menu.services();
                for(std::size_t i=0;i<all.size();++i)if(all[i].kind==Service::Kind::refines&&menu.rules().refining()->recipes(all[i].ability).front().to.kind==kind){
                    to("ability");menu.stand(i);window.press(Key::ok,false);
                    const std::string named=kind==Stuff::Kind::spell?"refine-spells":"refine-things";
                    shot(named);
                    for(std::size_t k=0;!menu.refining().asking&&menu.stand(k);++k)window.press(Key::ok,false);
                    if(menu.refining().asking){window.press(Key::up,false);shot(named+"-how-often");window.press(Key::ok,false);shot(named+"-made");}
                    break;
                }
            }
        }
        if(home(),menu.openRemodel()){
            shot("remodel");
            for(std::size_t i=0;!menu.listOpen()&&menu.stand(i);++i)window.press(Key::ok,false);
            if(menu.listOpen()){shot("remodel-sure");window.press(Key::ok,false);shot("remodelled");}
            home();
        }
        if(const auto offered=menu.cheats();std::find(offered.begin(),offered.end(),Menu::Cheat::battles)!=offered.end()){
            cheat(Menu::Cheat::battles);shot("battles");
            // The first one with the most who stand there, fought by a player who always takes the last thing offered.
            const auto* actions=menu.rules().actions();
            std::size_t at=0;
            if(const char* wanted=std::getenv("SERAPH_SHOW_BATTLE")){const auto number=std::size_t(std::atoi(wanted));for(std::size_t i=0;i<menu.battles().size();++i)if(menu.battles()[i]==number)at=i;}
            else for(std::size_t i=0;i<menu.battles().size();++i)if(actions->about(menu.battles()[i]).size()>actions->about(menu.battles()[at]).size())at=i;
            menu.stand(at);window.press(Key::ok,false);
            std::map<std::string,int> taken;
            int steps=0;
            const auto once=[&](const std::string& name){if(!taken[name]++)shot("battle-"+name);};
            for(;window.fights()&&steps<60000;++steps){
                window.step(false);
                const auto* b=window.battle();
                using Open=BattleScreen::Open;
                if(const auto* show=b->show()){
                    if(b->shownFor()==std::min(14,show->length-2)&&show->length>2){
                        const auto kind=show->all.empty()?std::string("words"):show->all.front().kind==Happening::Kind::acts?(b->standings()[std::size_t(show->all.front().who)].foe?"foe-acts":"acts"):"hits";
                        if(taken[kind]<4){shot("battle-"+kind+(taken[kind]?"-"+std::to_string(taken[kind]+1):""));++taken[kind];}
                    }
                    continue;
                }
                if(b->open()==Open::nothing){if(steps%240==60)once("waits");continue;}
                if(steps%10)continue;
                if(b->open()==Open::commands){
                    once("commands");
                    const auto many=b->commands().size();
                    for(int k=0;many>1&&k<int(taken["asked"]%many);++k)window.press(Key::down,false);
                    ++taken["asked"];
                }else if(b->open()==Open::list)once("list");
                else if(b->open()==Open::targets)once(b->aims().foes?"targets":"targets-party");
                else if(b->open()==Open::wheels)once("wheels");
                else if(b->open()==Open::sum)once("sum");
                else if(b->open()==Open::results){shot("battle-results"+(taken["results"]?"-"+std::to_string(taken["results"]+1):""));++taken["results"];}
                window.press(Key::ok,false);
            }
            home();
        }
        if(to("order")){shot("order");window.press(Key::ok,false);if(menu.listOpen()){shot("order-list");window.press(Key::back,false);}}
        if(menu.rules().parties()){ // the other party, then both together
            const auto kept=menu.game();
            if(to("order")){window.press(Key::ok,false);window.press(Key::down,false);window.press(Key::down,false);shot("order-picked");window.press(Key::back,false);}
            cheat(Menu::Cheat::lead);shot("parties-other");
            home();shot("parties-other-first");
            if(to("items"))shot("parties-other-items");
            cheat(Menu::Cheat::unite);shot("parties-together");
            home();shot("parties-together-first");
            if(to("order")){shot("parties-order");menu.stand(menu.places()-1);window.press(Key::ok,false);window.press(Key::down,false);shot("parties-order-picked");window.press(Key::back,false);}
            home();
            for(std::size_t i=0;i<menu.entries().size();++i)if(menu.entries()[i]=="status"){menu.stand(i);window.press(Key::ok,false);shot("parties-whose");window.press(Key::up,false);shot("parties-whose-last");}
            if(to("items")){for(std::size_t i=0;!menu.listOpen()&&menu.stand(i);++i)window.press(Key::ok,false);if(menu.listOpen())shot("parties-whom");}
            home();
            menu.game()=kept;
        }
        places=ShownSaves();
        if(to("save")){shot("save");for(const std::size_t place:{0,1,3}){menu.stand(place);window.press(Key::ok,false);}shot("saves");menu.stand(0);window.press(Key::ok,false);shot("save-what");window.press(Key::back,false);}
        for(const auto& page:menu.entries())if(!menu.built(page)){to(page);shot("not-built");break;}
        home();
    }
    std::cout<<drawn<<" pictures of the menu of \""<<module.title<<"\" in "<<out.u8string()<<"; they show the module's own pictures and stay on this machine\n";
    return 0;
}

// A sentence in lines no wider than `width` dots.
std::vector<Menu::Line> wrapped(const Words& words,const std::string& text,int width){
    std::vector<Menu::Line> lines;
    std::string line;
    std::istringstream in(text);
    for(std::string word;in>>word;){
        // A word wider than the window (a folder's path) is cut where it is full.
        while(words.width(word)>width&&word.size()>1){
            if(!line.empty()){lines.push_back({line});line.clear();}
            std::size_t n=word.size();
            while(n>1&&(words.width(word.substr(0,n))>width||(n<word.size()&&(static_cast<unsigned char>(word[n])&0xC0)==0x80)))--n;
            lines.push_back({word.substr(0,n)});word.erase(0,n);
        }
        if(!line.empty()&&words.width(line+" "+word)>width){lines.push_back({line});line.clear();}
        line+=(line.empty()?"":" ")+word;
    }
    if(!line.empty())lines.push_back({line});
    return lines;
}

// The list of the modules in a folder. Chooses one, plays it, and comes back to the list when the player leaves it.
// No answer: Final Fantasy Dimensions was chosen, which is not the neutral core's; the shell goes on.
std::optional<int> list(const std::filesystem::path& folder,bool dimensions){
    const std::string title="FFSeraph - game modules";
    GameWindow stage(title);
    Words words(stage.renderer.get());
    if(!words.ready())throw std::runtime_error("The list of modules needs PixelMplus12-Regular.ttf beside the program.");
    Painter painter(stage.renderer.get(),Module{},nullptr);
    std::vector<ShelfEntry> shelf;
    const auto read=[&]{
        shelf=readShelf(folder);
        // Dimensions is always the first and always chosen at the start, as in the launcher's library (owner, 25 December).
        if(dimensions)shelf.insert(shelf.begin(),{{},{},"Final Fantasy Dimensions",{"FFSeraph's own game, with your own files beside the program"},{}});
    };
    read();
    std::size_t at=0;
    StickRepeater shelfStick;
    for(;;){
        int width=0,height=0,scale=1;
        Menu::Screen screen;
        const auto build=[&]{
            screen={};
            screen.left.push_back({"Game modules",false,true});
            for(std::size_t i=0;i<shelf.size();++i)screen.left.push_back({shelf[i].title+(shelf[i].wrong.empty()?"":"  (cannot be opened)"),i==at});
            screen.keys="Up, Down: choose   Enter: open   R: read the folder again   Esc: close";
            if(shelf.empty()){screen.note="There is no module in "+folder.u8string();return;}
            const auto& chosen=shelf[at];
            screen.right.push_back({chosen.title,false,true});
            const int room=std::max(60,width-3*MenuShape::margin-MenuShape(words,width,height).leftWidth-painter.indent()-2*MenuShape::pad);
            const auto say=[&](const std::string& text){for(auto& line:wrapped(words,text,room))screen.right.push_back(std::move(line));};
            for(const auto& line:chosen.about)say(line);
            if(!chosen.name.empty())say("Folder: "+chosen.name);
            if(!chosen.wrong.empty()){screen.right.push_back({});say(chosen.wrong);}
            screen.note=!chosen.wrong.empty()?"This module cannot be opened; the reason stands on the right.":
                chosen.name.empty()?"Starts the game.":"Opens its first map: arrow keys or W A S D walk.";
        };
        bool open=false;
        for(SDL_Event e;SDL_PollEvent(&e);){
            const auto step=[&](int by){if(!shelf.empty())at=(at+shelf.size()+std::size_t(by+int(shelf.size())))%shelf.size();};
            // The entry under the mouse, if there is one.
            const auto under=[&](int x,int y)->std::optional<std::size_t>{
                const auto size=stage.size();
                int windowWidth=0,windowHeight=0,outputWidth=0,outputHeight=0;
                SDL_GetWindowSize(stage.window.get(),&windowWidth,&windowHeight);
                SDL_GetRendererOutputSize(stage.renderer.get(),&outputWidth,&outputHeight);
                if(!size.width||!windowWidth||!windowHeight)return std::nullopt;
                width=size.width;height=size.height;build();
                const MenuShape shape(words,width,height);
                const int dotX=x*outputWidth/windowWidth/size.scale,dotY=y*outputHeight/windowHeight/size.scale;
                if(dotX<shape.margin||dotX>=shape.margin+shape.leftWidth||dotY<shape.top+shape.pad)return std::nullopt;
                const auto row=std::size_t((dotY-shape.top-shape.pad)/shape.line);
                if(row>=shape.room)return std::nullopt;
                const auto line=shape.first(screen.left)+row; // the first line is the heading
                return line>=1&&line<=shelf.size()?std::optional(line-1):std::nullopt;
            };
            if(e.type==SDL_QUIT)return 0;
            if(stage.padEvent(e))continue;
            else if(e.type==SDL_KEYDOWN)switch(e.key.keysym.sym){
                case SDLK_UP:case SDLK_w:step(-1);break;
                case SDLK_DOWN:case SDLK_s:step(1);break;
                case SDLK_RETURN:case SDLK_KP_ENTER:case SDLK_SPACE:open=open||!e.key.repeat;break;
                case SDLK_r:if(!e.key.repeat){read();at=std::min(at,shelf.empty()?0:shelf.size()-1);}break;
                case SDLK_F11:if(!e.key.repeat)stage.setFullscreen(!stage.fullscreen);break;
                case SDLK_ESCAPE:if(!e.key.repeat)return 0;break;
                default:break;
            }
            else if(e.type==SDL_CONTROLLERBUTTONDOWN)switch(e.cbutton.button){
                case SDL_CONTROLLER_BUTTON_DPAD_UP:step(-1);break;
                case SDL_CONTROLLER_BUTTON_DPAD_DOWN:step(1);break;
                case SDL_CONTROLLER_BUTTON_A:case SDL_CONTROLLER_BUTTON_START:open=true;break;
                case SDL_CONTROLLER_BUTTON_B:case SDL_CONTROLLER_BUTTON_BACK:return 0;
                default:break;
            }
            else if(e.type==SDL_MOUSEBUTTONDOWN&&e.button.button==SDL_BUTTON_LEFT){
                // A click chooses, a second click or a double click opens.
                if(const auto entry=under(e.button.x,e.button.y)){open=open||*entry==at||e.button.clicks>1;at=*entry;}
            }else if(e.type==SDL_MOUSEWHEEL&&e.wheel.y)step(e.wheel.y>0?-1:1);
        }
        // Left analog stick navigation on the module shelf.
        if(stage.pad){
            if(const auto dir=shelfStick.poll(stage.pad.get())){
                if(*dir==0&&!shelf.empty())at=(at+shelf.size()-1)%shelf.size();
                else if(*dir==1&&!shelf.empty())at=(at+1)%shelf.size();
            }
        }else shelfStick.reset();
        if(open&&!shelf.empty()){
            if(shelf[at].name.empty())return std::nullopt;
            if(shelf[at].wrong.empty()){
                const auto chosen=shelf[at].name;
                std::string wrong;
                try{auto left=Left::anew;while(left==Left::anew)left=play(stage,shelf[at].folder,true);if(left==Left::closed)return 0;}
                catch(const std::exception& error){wrong=error.what();std::cerr<<"FFSeraph: "<<wrong<<'\n';}
                SDL_SetWindowTitle(stage.window.get(),title.c_str());
                read(); // it may have been built again meanwhile
                for(std::size_t i=0;i<shelf.size();++i)if(shelf[i].name==chosen){at=i;if(!wrong.empty())shelf[i].wrong=wrong;}
                at=std::min(at,shelf.empty()?0:shelf.size()-1);
            }
        }
        const auto size=stage.size();
        width=size.width;height=size.height;scale=size.scale;
        if(width>0&&height>0){
            build();
            SDL_SetRenderDrawColor(stage.renderer.get(),0,0,0,255);
            SDL_RenderClear(stage.renderer.get());
            drawMenu(stage.renderer.get(),words,painter,screen,width,height,scale);
            SDL_RenderPresent(stage.renderer.get());
        }
        SDL_Delay(8);
    }
}
}

std::optional<int> shellCommandLine(int argc,char** argv){
    if(const auto code=commandLine(argc,argv))return code;
    namespace fs=std::filesystem;
    try{
        if(argc==1){
            // Started without arguments, and modules lie beside the program: the player chooses. Without any, the shell goes on as it always did.
            const auto beside=programFolder();
            if(readShelf(beside/"modules").empty())return std::nullopt;
            return list(beside/"modules",findDeviceLayout(deviceLayoutBases(beside)).has_value());
        }
        if(argc>=4&&argc<=5&&std::string(argv[1])=="--module-pages"){
            // --module-pages MODULE OUT [WIDTHxHEIGHT]
            int width=1280,height=720;
            if(argc==5)if(std::istringstream size(argv[4]);!(size>>width&&size.ignore()&&size>>height)||width<320||height<240||width>4096||height>4096)
                throw std::runtime_error("The size of the pictures is WIDTHxHEIGHT, 320x240 to 4096x4096.");
            return drawPages(fs::u8path(argv[2]),fs::u8path(argv[3]),width,height);
        }
        const bool withLook=argc==5&&std::string_view(argv[1])=="--module"&&std::string_view(argv[3])=="--look";
        if(argc!=3&&!withLook)return std::nullopt;
        const std::string first=argv[1];
        if(first=="--modules")return list(fs::u8path(argv[2]),false);
        if(first!="--module")return std::nullopt;
        GameWindow stage("FFSeraph modules test");
        while(play(stage,fs::u8path(argv[2]),false,withLook?argv[4]:"")==Left::anew){}
        return 0;
    }catch(const std::exception& error){
        // A game program for players has no console on Windows: say it in a window too.
        std::cerr<<"FFSeraph: "<<error.what()<<'\n';
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"FFSeraph",error.what(),nullptr);
        return 1;
    }
}
}
