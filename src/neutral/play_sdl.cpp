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

void box(SDL_Renderer* renderer,int x,int y,int width,int height,int scale){
    const SDL_Rect whole{x*scale,y*scale,width*scale,height*scale},inner{(x+1)*scale,(y+1)*scale,(width-2)*scale,(height-2)*scale};
    SDL_SetRenderDrawColor(renderer,232,232,240,255);
    SDL_RenderFillRect(renderer,&whole);
    SDL_SetRenderDrawColor(renderer,16,24,72,255);
    SDL_RenderFillRect(renderer,&inner);
}
// The menu over the map, in a picture of width x height dots shown `scale` times as large.
void drawMenu(SDL_Renderer* renderer,Words& words,const Menu::Screen& screen,int width,int height,int scale){
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer,0,0,0,150);
    SDL_RenderFillRect(renderer,nullptr);
    SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE);
    const int line=words.lineHeight(),margin=4,pad=6,keys=2*line+2*margin; // below the boxes: what the chosen thing is, and the keys
    const int leftWidth=std::min(width-2*margin,348),top=margin,boxHeight=height-keys-top;
    const SDL_Color plain{240,240,248,255},heading{255,216,96,255},chosen{255,255,255,255},dim{176,184,216,255};
    const auto column=[&](const std::vector<Menu::Line>& lines,int x,int boxWidth){
        if(boxWidth<40)return;
        box(renderer,x,top,boxWidth,boxHeight,scale);
        // A window too small for all lines shows those around the chosen one.
        const std::size_t room=std::size_t(std::max(1,(boxHeight-2*pad)/line));
        std::size_t first=0;
        for(std::size_t i=0;i<lines.size();++i)if(lines[i].chosen&&i+2>room)first=std::min(i+2-room,lines.size()>room?lines.size()-room:0);
        if(first>0)words.draw("^",x+boxWidth-pad-6,top+pad,scale,dim);
        if(first+room<lines.size())words.draw("v",x+boxWidth-pad-6,top+pad+int(room-1)*line,scale,dim);
        int y=top+pad;
        for(std::size_t i=first;i<lines.size()&&i<first+room;++i){
            const auto& each=lines[i];
            if(each.chosen){
                const SDL_Rect bar{(x+2)*scale,(y-1)*scale,(boxWidth-4)*scale,(line+1)*scale};
                SDL_SetRenderDrawColor(renderer,56,80,176,255);
                SDL_RenderFillRect(renderer,&bar);
                words.draw(">",x+pad,y,scale,chosen);
            }
            words.draw(each.text,x+pad+8,y,scale,each.heading?heading:each.chosen?chosen:plain);
            y+=line;
        }
    };
    column(screen.left,margin,leftWidth);
    column(screen.right,2*margin+leftWidth,width-3*margin-leftWidth);
    words.draw(screen.note,margin+pad,height-keys+margin,scale,plain);
    words.draw(screen.keys,margin+pad,height-keys+margin+line,scale,dim);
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
            if(menuOpen)drawMenu(renderer.get(),words,screen,width,height,scale);
            else if(menu){ // say that it is there
                const std::string hint="Tab: menu";
                const SDL_Rect behind{0,(height-words.lineHeight()-4)*scale,(words.width(hint)+8)*scale,(words.lineHeight()+4)*scale};
                SDL_SetRenderDrawColor(renderer.get(),16,24,72,255);
                SDL_RenderFillRect(renderer.get(),&behind);
                words.draw(hint,4,height-words.lineHeight()-2,scale,{240,240,248,255});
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
