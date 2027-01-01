#include "paint_sdl.h"
#include "../button_pictures.h"
#include "../desktop_controls.h"
#include "../page_canvas.h"
#include "../portrait_layout.h"
#include <algorithm>
#include <chrono>
#include <map>

namespace seraph::neutral {
struct PagePainter::State {
    // The letters' library, started before the canvas and stopped after it (it counts who uses it).
    struct Letters {
        bool started=TTF_Init()==0;
        ~Letters(){if(started)TTF_Quit();}
    } letters;
    SDL_Renderer* renderer;
    Canvas canvas;
    UiLook before=uiLook; // the look is one for the whole program: given back when the module is left
    WindowColors beforeColors=windowColors;
    Setting setting;
    UiSpace space;
    PageFade fade;
    std::chrono::steady_clock::time_point started=std::chrono::steady_clock::now();
    std::uint64_t pageKey=0;
    double monotonicMs()const{return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-started).count();}
    std::map<int,int> scroll;             // the first row shown of each list, kept between frames
    std::map<std::string,int> widths;     // kept while font and scale stay
    std::pair<int,double> measured{-1,0};
    State(SDL_Renderer* r,const std::filesystem::path& fonts,const std::filesystem::path& customFont):renderer(r),canvas(r,fonts/"PixelMplus12-Regular.ttf"){
        // The fonts of Options, Graphics, Font, as the game shell adds them.
        canvas.addFace(fonts/"PressStart2P-Regular.ttf",8,"Press Start 2P");
        canvas.addFace(fonts/"FusionPixel12-Subset.ttf",12,"Fusion Pixel 12");
        if(!customFont.empty()){
            std::error_code ec;
            if(std::filesystem::is_regular_file(customFont,ec))canvas.addFace(customFont,12,"Custom (font.ttf)");
        }
    }
    ~State(){uiLook=before;windowColors=beforeColors;}

    static WindowPreset presetFor(int preset){
        return WindowPreset(std::clamp(preset,0,int(windowPresets.size())-1));
    }

    std::string prompts(std::string text)const{
        using namespace desktop;
        const bool pad=setting.pad;
        const auto fam=setting.family==1?buttons::Family::playstation:setting.family==2?buttons::Family::nintendo:buttons::Family::xbox;
        const unsigned xBtn=fam==buttons::Family::nintendo?padY:padX;
        const unsigned yBtn=fam==buttons::Family::nintendo?padX:padY;
        const auto picture=[&](unsigned key,unsigned button){return pad?buttons::pad(button,fam):buttons::key(key);};
        const std::pair<const char*,std::string> all[]={
            {"{confirm}",picture(keyReturn,padA)},{"{cancel}",picture(keyBack,padB)},
            {"{horizontal}",pad?picture(0,padDpadLeft|padDpadRight):picture(keyLeft,0)+picture(keyRight,0)},
            {"{vertical}",pad?picture(0,padDpadUp|padDpadDown):picture(keyUp,0)+picture(keyDown,0)},
            {"{members}",picture('Q',padLeftShoulder)+picture('E',padRightShoulder)},
            {"{level}",picture('Z',xBtn)+picture('X',yBtn)},{"{order}",picture('O',padRightThumb)}};
        for(const auto& [name,shown]:all)for(auto at=text.find(name);at!=std::string::npos;at=text.find(name,at+shown.size()))
            text.replace(at,std::strlen(name),shown);
        return text;
    }
    // A colour of the pages in the module's own inks.
    std::uint32_t inked(std::uint32_t c)const{
        if(!setting.own)return c;
        const auto of=[](const Ink& i){return std::uint32_t(i[0])<<24|std::uint32_t(i[1])<<16|std::uint32_t(i[2])<<8|255U;};
        switch(c){
        case 0xffffffff:return of(setting.own->look.ink);
        case 0xb6ccebff:case 0xffe8a9ff:return of(setting.own->look.heading);                     // labels, headings
        case 0x8295b2ff:case 0xa3b2e4ff:case 0x7f8bb0ff:return of(setting.own->look.dim);         // what cannot be chosen, in each family
        default:return c;                                                                          // better, worse, danger: signs, the same everywhere
        }
    }
    void panel(const Rect& r){
        if(!setting.own){canvas.panel(r);return;}
        setting.own->window(r[0],r[1],r[2],r[3],int(space.integerScale),int(space.originX),int(space.originY));
        check(SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_BLEND));
    }
    void words(const FieldMenuPresentation& page,std::size_t from,std::size_t to){
        const auto holds=[](const Rect& r,double x,double y){return x>=r[0]&&x<r[0]+r[2]&&y>=r[1]&&y<r[1]+r[3];};
        for(std::size_t i=from;i<to;++i){
            const auto& t=page.text[i];
            const double x=t.x+t.width/2.0,y=t.y+t.height/2.0;
            // What no cursor can come to scrolls by itself where it does not fit.
            canvas.reading(std::none_of(page.lists.begin(),page.lists.end(),[&](const Rect& r){return holds(r,x,y);})&&
                std::none_of(page.members.begin(),page.members.end(),[&](const auto& m){return holds(m.rect,x,y);}));
            const Rect at{t.x,t.y,t.width,t.height};
            const int size=t.fontSize>14?24:12; // twice as large, or as every page has it
            if(setting.own&&setting.own->look.shadow){
                const auto& s=*setting.own->look.shadow;
                canvas.text(t.text,{at[0]+1,at[1]+1,at[2],at[3]},size,std::uint32_t(s[0])<<24|std::uint32_t(s[1])<<16|std::uint32_t(s[2])<<8|255U,t.flags);
            }
            canvas.text(t.text,at,size,inked(t.color),t.flags);
        }
        canvas.reading(false);
    }
};

PagePainter::PagePainter(SDL_Renderer* renderer,const std::filesystem::path& fonts,const std::filesystem::path& customFont):state_(std::make_unique<State>(renderer,fonts,customFont)){}
PagePainter::~PagePainter()=default;
void PagePainter::pageChanged(std::uint64_t key){
    auto& s=*state_;
    s.pageKey=key;
    const auto pace=motionPaces[std::size_t(std::clamp(s.setting.look,0,int(motionPaces.size())-1))];
    s.fade.page(key,s.monotonicMs(),pace,s.setting.animations,false);
}
void PagePainter::overlayBox(int outputWidth,int outputHeight,int x,int y,const std::string& text,bool rightAlign){
    if(text.empty()||outputWidth<=0||outputHeight<=0)return;
    auto& s=*state_;
    const int scale=std::max(1,std::min(outputWidth/640,outputHeight/384));
    const UiSpace u=fixedUiSpace({0,0,outputWidth,outputHeight},scale);
    s.canvas.ui(u,UiAnchor::topLeft);
    const int w=s.canvas.measure(text,12)+14;
    const int h=s.canvas.lineHeight(12)+8;
    const int px=rightAlign?std::max(4,u.width-w-x):x;
    check(SDL_SetRenderDrawBlendMode(s.renderer,SDL_BLENDMODE_BLEND));
    s.canvas.fill({px,y,w,h},0x081024ccU);
    s.canvas.fill({px,y,w,1},0x8aa2c8eeU);
    s.canvas.fill({px,y+h-1,w,1},0x8aa2c8eeU);
    s.canvas.fill({px,y,1,h},0x8aa2c8eeU);
    s.canvas.fill({px+w-1,y,1,h},0x8aa2c8eeU);
    s.canvas.text(text,{px+7,y+4,w-14,h-8},12,0xf0f5ffffU,0);
    check(SDL_RenderSetClipRect(s.renderer,nullptr));
}
bool PagePainter::ready() const {
    try{return state_->canvas.hasBasicText();}catch(const std::exception&){return false;}
}
std::vector<std::string> PagePainter::fonts() const {return state_->canvas.faceNames();}
PartyPageStyle PagePainter::begin(int width,int height,const Setting& setting){
    auto& s=*state_;
    s.setting=setting;
    uiLook=UiLook(std::clamp(setting.look,0,int(uiLookNames.size())-1));
    windowColors.preset=State::presetFor(setting.colorPreset);
    s.canvas.useFace(setting.font);
    s.canvas.cursor(setting.hand&&!setting.hand->rgba.empty()?setting.hand:nullptr,!setting.pointer);
    s.canvas.clock(setting.clock);
    const int margin=std::clamp(setting.safeMargin,0,presentationMaxSafeMargin);
    const PixelRect box{margin,margin,std::max(1,width-2*margin),std::max(1,height-2*margin)};
    s.space=fixedUiSpace(box,partyPageScale(box.width,box.height,setting.percent));
    s.canvas.ui(s.space,UiAnchor::topLeft);
    PartyPageStyle style;
    style.look=int(uiLook);style.width=s.space.width;style.height=s.space.height;
    style.line=s.canvas.lineHeight(12);style.step=s.canvas.linePitch(12);
    const auto hand=s.canvas.handRoom();style.handTip=hand[0];style.handBody=hand[1];
    style.pointer=setting.pointer;
    style.clock=setting.clock;
    style.scroll=&s.scroll;
    if(s.measured!=std::make_pair(setting.font,s.canvas.unit())||s.widths.size()>4096){s.measured={setting.font,s.canvas.unit()};s.widths.clear();}
    style.measure=[&s](const std::string& t){
        const auto [at,fresh]=s.widths.try_emplace(t,0);
        if(fresh)at->second=s.canvas.measure(t,12);
        return at->second;
    };
    style.prompts=[&s](std::string t){return s.prompts(std::move(t));};
    return style;
}
void PagePainter::paint(const FieldMenuPresentation& page,bool over){
    auto& s=*state_;auto& canvas=s.canvas;
    check(SDL_SetRenderDrawBlendMode(s.renderer,SDL_BLENDMODE_BLEND));
    canvas.nextFrame();
    canvas.ui(s.space,UiAnchor::topLeft);
    if(!over)canvas.fill({-1,0,s.space.width+2,s.space.height+1},s.setting.own?0x000000ff:0x0c183aff);
    const auto above=[&](int i){return std::find(page.overlays.begin(),page.overlays.end(),i)!=page.overlays.end();};
    for(int i=0;i<int(page.windows.size());++i)if(!above(i))s.panel(page.windows[std::size_t(i)]);
    const auto covered=[&](double x,double y){
        return std::any_of(page.overlays.begin(),page.overlays.end(),[&](int i){const auto& w=page.windows[std::size_t(i)];return x>=w[0]&&x<w[0]+w[2]&&y>=w[1]&&y<w[1]+w[3];});
    };
    for(const auto& r:page.marked)if(!covered(r[0],r[1]+r[3]/2.0))canvas.waiting(r,true);
    const auto select=[&](bool top){for(const auto& r:page.selections)if(covered(r[0]+r[2]/2.0,r[1]+r[3]/2.0)==top)canvas.select(r);};
    select(false);
    if(!page.sprites.rgba.empty())canvas.image(page.sprites,{0,0,page.sprites.width,page.sprites.height});
    for(const auto& arrow:page.scrollArrows){
        const int x=arrow.rect[0]+arrow.rect[2]/2+4,y=arrow.rect[1]+arrow.rect[3]/2-2;
        for(int i=0;i<4;++i)canvas.fill({x-i,arrow.down?y+3-i:y+i,2*i+1,1},accent);
    }
    const auto split=page.overlayText<0?page.text.size():std::size_t(page.overlayText);
    s.words(page,0,split);
    if(page.overlays.empty())for(const auto& f:page.fills)canvas.fill(f.rect,s.inked(f.color));
    else{
        for(int i:page.overlays)s.panel(page.windows[std::size_t(i)]);
        select(true);
        for(const auto& f:page.fills)canvas.fill(f.rect,s.inked(f.color));
        s.words(page,split,page.text.size());
    }
    canvas.hands();
    if(!over&&s.setting.animations){
        const double d=s.fade.dark(s.monotonicMs());
        if(d>0.0){
            const auto alpha=std::uint32_t(std::clamp(int(std::lround(d*255.0)),0,255));
            canvas.fill({-1,0,s.space.width+2,s.space.height+1},alpha);
        }
    }
    check(SDL_RenderSetClipRect(s.renderer,nullptr));
}
std::array<double,2> PagePainter::toPage(double x,double y) const {
    const auto& u=state_->space;
    return {(x-u.originX)/u.scale,(y-u.originY)/u.scale};
}
void PagePainter::capture(const std::filesystem::path& bmp){state_->canvas.capture(bmp);}
}
