// Playing a game module in a window (docs/MODULES.md, M3b): the module's first
// map, walked by the first character of its party.
//
// This is a plain window of its own for now: whole-number scale, arrow keys,
// W A S D or a controller, Esc to leave. FFSeraph's display options, bindings
// and touch come when the game shell's window gets a door for the neutral core.
#include "play.h"
#include "command_line.h"
#include "walk.h"
#include "../frame_pacing.h"
#include <SDL.h>
#include <algorithm>
#include <chrono>
#include <exception>
#include <filesystem>
#include <iostream>
#include <memory>
#include <string>

namespace seraph::neutral {
namespace {
struct Sdl {
    Sdl(){if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_GAMECONTROLLER|SDL_INIT_EVENTS)!=0)throw std::runtime_error(std::string("The window could not be opened: ")+SDL_GetError());}
    ~Sdl(){SDL_Quit();}
};
template<class T,void(*Free)(T*)> using Owned=std::unique_ptr<T,void(*)(T*)>;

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

    using Clock=std::chrono::steady_clock;
    auto next=Clock::now();
    for(bool running=true;running;){
        for(SDL_Event e;SDL_PollEvent(&e);){
            if(e.type==SDL_QUIT||(e.type==SDL_KEYDOWN&&e.key.keysym.sym==SDLK_ESCAPE))running=false;
            else if(e.type==SDL_CONTROLLERDEVICEADDED&&!pad)pad.reset(SDL_GameControllerOpen(e.cdevice.which));
            else if(e.type==SDL_CONTROLLERDEVICEREMOVED&&pad&&
                    e.cdevice.which==SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pad.get())))pad.reset();
            else if(e.type==SDL_CONTROLLERBUTTONDOWN&&e.cbutton.button==SDL_CONTROLLER_BUTTON_BACK)running=false;
        }
        // The game steps 30 times a second, however often the window is drawn.
        const auto now=Clock::now();
        int due=0;
        while(next<=now&&due<4){next+=gameTick;++due;}
        if(next<=now)next=now+gameTick; // the window stood still for a while: do not catch up
        for(int step=0;step<due;++step)walker.tick(heldDirection(pad.get()));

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
