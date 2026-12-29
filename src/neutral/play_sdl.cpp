// Playing a game module in a window (docs/MODULES.md, M3b): the module's first
// map, walked by the first character of its party.
//
// This is a plain window of its own for now: whole-number scale, arrow keys,
// W A S D or a controller, Esc to leave. FFSeraph's display options, bindings
// and touch come when the game shell's window gets a door for the neutral core.
//
// Tab (Start on a controller) opens the module's menu (menu.h) over the map.
// It is drawn here as plain text in two plain boxes for now: the pages in
// the module's own look take the place of this drawing (M4c).
#include "play.h"
#include "command_line.h"
#include "menu.h"
#include "walk.h"
#include "../frame_pacing.h"
#include "../image_assets.h"
#include <SDL.h>
#include <SDL_ttf.h>
#include <algorithm>
#include <chrono>
#include <exception>
#include <filesystem>
#include <iostream>
#include <map>
#include <memory>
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
    // A window of width x height dots at x, y of a picture shown `scale` times as large.
    void box(int x,int y,int width,int height,int scale){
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
        const SDL_Rect inside{(x+in)*scale,(y+in)*scale,(width-2*in)*scale,(height-2*in)*scale};
        SDL_RenderCopy(renderer_,filling(width-2*in,height-2*in),nullptr,&inside);
        const auto part=[&](int sx,int sy,int sw,int sh,int dx,int dy,int dw,int dh){
            const SDL_Rect from{sx,sy,sw,sh},to{dx*scale,dy*scale,dw*scale,dh*scale};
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
    Owned<SDL_Texture,SDL_DestroyTexture> picture(const Module& module,const std::string& name,int* width,int* height){
        const auto path=module.folder/"icons"/(name+".png");
        ImagePixels image;
        try{image=decodePngPortable(Bytes::load(path));}
        catch(const std::exception&){throw std::runtime_error("The module's icons/"+name+".png is not there or is not a picture FFSeraph can read.");}
        Owned<SDL_Texture,SDL_DestroyTexture> made(SDL_CreateTexture(renderer_,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_STATIC,image.width,image.height),SDL_DestroyTexture);
        if(!made||SDL_UpdateTexture(made.get(),nullptr,image.rgba.data(),image.width*4)!=0)throw std::runtime_error(std::string("The picture could not be made: ")+SDL_GetError());
        SDL_SetTextureBlendMode(made.get(),SDL_BLENDMODE_BLEND);
        if(width)*width=image.width;
        if(height)*height=image.height;
        return made;
    }
    // The filling of a window: from the four colours of its corners, dot for dot.
    SDL_Texture* filling(int width,int height){
        auto found=fillings_.find({width,height});
        if(found==fillings_.end()){
            if(fillings_.size()>24)fillings_.clear();
            std::vector<std::uint8_t> dots(std::size_t(width)*std::size_t(height)*4,255);
            const long long w=std::max(1,width-1),h=std::max(1,height-1);
            for(int y=0;y<height;++y)for(int x=0;x<width;++x)for(std::size_t c=0;c<3;++c){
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
    Owned<SDL_Texture,SDL_DestroyTexture> frame_,hand_;
    int handWidth_=0,handHeight_=0;
    std::map<std::pair<int,int>,Owned<SDL_Texture,SDL_DestroyTexture>> fillings_;
};

// The menu over the map, in a picture of width x height dots shown `scale` times as large:
// two windows side by side, and one below for what the chosen thing is and for the keys.
void drawMenu(SDL_Renderer* renderer,Words& words,Painter& painter,const Menu::Screen& screen,int width,int height,int scale){
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer,0,0,0,150);
    SDL_RenderFillRect(renderer,nullptr);
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
    const int line=words.lineHeight(),margin=4,pad=7,below=2*line+2*pad;
    const int leftWidth=std::min(width-2*margin,340),top=margin,boxHeight=height-below-2*margin-top;
    const auto column=[&](const std::vector<Menu::Line>& lines,int x,int boxWidth){
        if(boxWidth<40)return;
        painter.box(x,top,boxWidth,boxHeight,scale);
        // A window too small for all lines shows those around the chosen one.
        const std::size_t room=std::size_t(std::max(1,(boxHeight-2*pad)/line));
        std::size_t first=0;
        for(std::size_t i=0;i<lines.size();++i)if(lines[i].chosen&&i+2>room)first=std::min(i+2-room,lines.size()>room?lines.size()-room:0);
        if(first>0)painter.words(words,"^",x+boxWidth-pad-6,top+pad,scale,false,true);
        if(first+room<lines.size())painter.words(words,"v",x+boxWidth-pad-6,top+pad+int(room-1)*line,scale,false,true);
        int y=top+pad;
        for(std::size_t i=first;i<lines.size()&&i<first+room;++i){
            const auto& each=lines[i];
            if(each.chosen)painter.chosen(words,x,y,boxWidth,line,scale);
            const SDL_Rect inside{(x+painter.edge())*scale,top*scale,(boxWidth-2*painter.edge())*scale,boxHeight*scale};
            SDL_RenderSetClipRect(renderer,&inside); // words never run over the frame
            painter.words(words,each.text,x+painter.indent(),y,scale,each.heading);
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

std::optional<unsigned> heldDirection(SDL_GameController* pad){
    const auto* keys=SDL_GetKeyboardState(nullptr);
    const auto key=[&](SDL_Scancode a,SDL_Scancode b){return keys[a]||keys[b];};
    const auto button=[&](SDL_GameControllerButton b){return pad&&SDL_GameControllerGetButton(pad,b);};
    const auto axis=[&](SDL_GameControllerAxis a){return pad?int(SDL_GameControllerGetAxis(pad,a)):0;};
    constexpr int far=16000;
    if(key(SDL_SCANCODE_UP,SDL_SCANCODE_W)||button(SDL_CONTROLLER_BUTTON_DPAD_UP)||axis(SDL_CONTROLLER_AXIS_LEFTY)<-far)return 0u;
    if(key(SDL_SCANCODE_DOWN,SDL_SCANCODE_S)||button(SDL_CONTROLLER_BUTTON_DPAD_DOWN)||axis(SDL_CONTROLLER_AXIS_LEFTY)>far)return 1u;
    if(key(SDL_SCANCODE_LEFT,SDL_SCANCODE_A)||button(SDL_CONTROLLER_BUTTON_DPAD_LEFT)||axis(SDL_CONTROLLER_AXIS_LEFTX)<-far)return 2u;
    if(key(SDL_SCANCODE_RIGHT,SDL_SCANCODE_D)||button(SDL_CONTROLLER_BUTTON_DPAD_RIGHT)||axis(SDL_CONTROLLER_AXIS_LEFTX)>far)return 3u;
    return std::nullopt;
}

int play(const std::filesystem::path& folder){
    const auto module=loadModule(folder);
    Walker walker(module);
    Sdl sdl;
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY,"0"); // dots stay dots: whole-number scale, nearest neighbour
    const std::string title=module.title+" - FFSeraph modules test";
    Owned<SDL_Window,SDL_DestroyWindow> window(SDL_CreateWindow(title.c_str(),SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,1280,768,
        SDL_WINDOW_RESIZABLE|SDL_WINDOW_ALLOW_HIGHDPI),SDL_DestroyWindow);
    if(!window)throw std::runtime_error(std::string("The window could not be opened: ")+SDL_GetError());
    Owned<SDL_Renderer,SDL_DestroyRenderer> renderer(SDL_CreateRenderer(window.get(),-1,SDL_RENDERER_ACCELERATED|SDL_RENDERER_PRESENTVSYNC),SDL_DestroyRenderer);
    if(!renderer)renderer.reset(SDL_CreateRenderer(window.get(),-1,SDL_RENDERER_SOFTWARE));
    if(!renderer)throw std::runtime_error(std::string("The window could not be drawn into: ")+SDL_GetError());
    Owned<SDL_GameController,SDL_GameControllerClose> pad(nullptr,SDL_GameControllerClose);
    Owned<SDL_Texture,SDL_DestroyTexture> texture(nullptr,SDL_DestroyTexture);
    int textureWidth=0,textureHeight=0;
    // The menu: there when the module's rules can be run and the font lies beside the program.
    Words words(renderer.get());
    std::unique_ptr<Menu> menu;
    std::string noMenu;
    if(!words.ready())noMenu="PixelMplus12-Regular.ttf is not beside the program.";
    else try{menu=std::make_unique<Menu>(module);}
    catch(const std::exception& error){noMenu=error.what();}
    if(!menu)std::cerr<<"FFSeraph: no menu: "<<noMenu<<'\n';
    // The module's own look, where it brings one that this FFSeraph can draw; else plain windows.
    std::unique_ptr<Painter> painter;
    if(menu)try{painter=std::make_unique<Painter>(renderer.get(),module,menu->rules().look());}
    catch(const std::exception& error){std::cerr<<"FFSeraph: the module's look is not used: "<<error.what()<<'\n';}
    if(!painter)painter=std::make_unique<Painter>(renderer.get(),module,nullptr);
    bool menuOpen=false;
    Menu::Screen screen;
    const auto act=[&](int key){ // what a key or a button does in the open menu
        Menu::Key pressed;
        switch(key){
        case SDLK_UP:case SDLK_w:pressed=Menu::Key::up;break;
        case SDLK_DOWN:case SDLK_s:pressed=Menu::Key::down;break;
        case SDLK_RETURN:case SDLK_KP_ENTER:case SDLK_SPACE:pressed=Menu::Key::ok;break;
        case SDLK_BACKSPACE:case SDLK_ESCAPE:pressed=Menu::Key::back;break;
        case SDLK_q:pressed=Menu::Key::previous;break;
        case SDLK_e:pressed=Menu::Key::next;break;
        case SDLK_z:pressed=Menu::Key::less;break;
        case SDLK_x:pressed=Menu::Key::more;break;
        case SDLK_o:pressed=Menu::Key::order;break;
        default:return;
        }
        if(!menu->press(pressed))menuOpen=false; // back on the first page closes it
        screen=menu->screen();
    };

    using Clock=std::chrono::steady_clock;
    auto next=Clock::now();
    for(bool running=true;running;){
        for(SDL_Event e;SDL_PollEvent(&e);){
            const bool toggles=(e.type==SDL_KEYDOWN&&!e.key.repeat&&e.key.keysym.sym==SDLK_TAB)||
                               (e.type==SDL_CONTROLLERBUTTONDOWN&&e.cbutton.button==SDL_CONTROLLER_BUTTON_START);
            const bool leaves=(e.type==SDL_KEYDOWN&&!e.key.repeat&&e.key.keysym.sym==SDLK_ESCAPE)||
                              (e.type==SDL_CONTROLLERBUTTONDOWN&&e.cbutton.button==SDL_CONTROLLER_BUTTON_BACK);
            if(e.type==SDL_QUIT)running=false;
            else if(toggles&&menu){
                menuOpen=!menuOpen;
                if(menuOpen)screen=menu->screen();
            }
            else if(leaves&&!menuOpen)running=false; // in the menu Esc goes a page back; on the map it closes the window
            else if(e.type==SDL_CONTROLLERDEVICEADDED&&!pad)pad.reset(SDL_GameControllerOpen(e.cdevice.which));
            else if(e.type==SDL_CONTROLLERDEVICEREMOVED&&pad&&
                    e.cdevice.which==SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pad.get())))pad.reset();
            else if(menuOpen&&e.type==SDL_KEYDOWN)act(e.key.keysym.sym); // a held key repeats: lists are long
            else if(menuOpen&&e.type==SDL_CONTROLLERBUTTONDOWN)switch(e.cbutton.button){
                case SDL_CONTROLLER_BUTTON_DPAD_UP:act(SDLK_UP);break;
                case SDL_CONTROLLER_BUTTON_DPAD_DOWN:act(SDLK_DOWN);break;
                case SDL_CONTROLLER_BUTTON_A:act(SDLK_RETURN);break;
                case SDL_CONTROLLER_BUTTON_B:act(SDLK_BACKSPACE);break;
                case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:act(SDLK_q);break;
                case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER:act(SDLK_e);break;
                case SDL_CONTROLLER_BUTTON_X:act(SDLK_z);break;
                case SDL_CONTROLLER_BUTTON_Y:act(SDLK_x);break;
                default:break;
            }
        }
        // The game steps 30 times a second, however often the window is drawn.
        const auto now=Clock::now();
        int due=0;
        while(next<=now&&due<4){next+=gameTick;++due;}
        if(next<=now)next=now+gameTick; // the window stood still for a while: do not catch up
        for(int step=0;step<due;++step)walker.tick(menuOpen?std::nullopt:heldDirection(pad.get())); // nobody walks while the menu is open

        int outputWidth=0,outputHeight=0;
        SDL_GetRendererOutputSize(renderer.get(),&outputWidth,&outputHeight);
        if(outputWidth>0&&outputHeight>0){
            // As many dots as the window holds at a whole-number scale; a larger window shows more of the map.
            const int scale=std::max(1,std::min(outputWidth/640,outputHeight/384));
            const int width=std::min(16384,(outputWidth+scale-1)/scale),height=std::min(16384,(outputHeight+scale-1)/scale);
            if(!texture||width!=textureWidth||height!=textureHeight){
                texture.reset(SDL_CreateTexture(renderer.get(),SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_STREAMING,width,height));
                if(!texture)throw std::runtime_error(std::string("The picture could not be made: ")+SDL_GetError());
                textureWidth=width;textureHeight=height;
            }
            const auto frame=walker.render(width,height);
            SDL_UpdateTexture(texture.get(),nullptr,frame.rgba.data(),width*4);
            const SDL_Rect to{0,0,width*scale,height*scale};
            SDL_SetRenderDrawColor(renderer.get(),0,0,0,255);
            SDL_RenderClear(renderer.get());
            SDL_RenderCopy(renderer.get(),texture.get(),nullptr,&to);
            if(menuOpen)drawMenu(renderer.get(),words,*painter,screen,width,height,scale);
            else if(menu){ // say that it is there
                const std::string hint="Tab: menu";
                const int high=words.lineHeight()+10,wide=words.width(hint)+18;
                painter->box(2,height-high-2,wide,high,scale);
                painter->words(words,hint,11,height-high+3,scale);
            }
            SDL_RenderPresent(renderer.get());
        }
        SDL_Delay(1);
    }
    return 0;
}
}

std::optional<int> shellCommandLine(int argc,char** argv){
    if(const auto code=commandLine(argc,argv))return code;
    if(argc!=3||std::string(argv[1])!="--module")return std::nullopt;
    try{return play(std::filesystem::u8path(argv[2]));}
    catch(const std::exception& error){
        // A game program for players has no console on Windows: say it in a window too.
        std::cerr<<"FFSeraph: "<<error.what()<<'\n';
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"FFSeraph",error.what(),nullptr);
        return 1;
    }
}
}
