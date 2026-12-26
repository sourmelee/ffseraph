#pragma once
// Platform-independent PC presentation geometry: display settings, the
// aspect-corrected presentation viewport, independent battle/field scene
// transforms and the independent UI spaces. Nothing here reads or writes
// gameplay owners; every function is a pure projection of window geometry and
// user preferences, so it is shared by the Windows presenter and the portable
// unit tests (tests/presentation_tests.cpp).
//
// Coordinate systems (docs/PRESENTATION.md):
//   simulation  - the original game's own owners; never touched here.
//   scene       - logical scene pixels. Battle: the native 640x384 canvas.
//                 Field: original screen pixels, where 0..640 x 0..384 is the
//                 original frame and anything outside is genuinely expanded map.
//   physical    - device pixels of the client area (Per-Monitor V2 aware).
//   UI          - a logical UI canvas with its own scale; 640x384 design blocks
//                 are anchored inside it. Never shares the scene zoom.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

namespace seraph {
inline constexpr int presentationNativeWidth=640,presentationNativeHeight=384;

struct PixelRect {
    int x=0,y=0,width=0,height=0;
    constexpr int right()const{return x+width;}
    constexpr int bottom()const{return y+height;}
    constexpr bool empty()const{return width<=0||height<=0;}
    constexpr bool contains(int px,int py)const{return px>=x&&py>=y&&px<right()&&py<bottom();}
    friend constexpr bool operator==(const PixelRect& a,const PixelRect& b){return a.x==b.x&&a.y==b.y&&a.width==b.width&&a.height==b.height;}
    friend constexpr bool operator!=(const PixelRect& a,const PixelRect& b){return !(a==b);}
};
inline PixelRect intersectRect(const PixelRect& a,const PixelRect& b) {
    const int l=std::max(a.x,b.x),t=std::max(a.y,b.y),r=std::min(a.right(),b.right()),d=std::min(a.bottom(),b.bottom());
    return r>l&&d>t?PixelRect{l,t,r-l,d-t}:PixelRect{l,t,0,0};
}
// Floor division for possibly negative numerators (centering of oversize scenes).
constexpr int presentationFloorDiv(int a,int b){return a/b-((a%b!=0)&&((a<0)!=(b<0)));}
constexpr int presentationCeilDiv(int a,int b){return -presentationFloorDiv(-a,b);}

enum class PresentationMode {adaptive,original};
enum class AspectPreset {automatic,wide16x9,standard4x3,original5x3,custom};
enum class BattleZoomMode {autoCover,autoFit,manual,fractional};
enum class FieldZoomMode {automatic,manual,fractional};
enum class UiLayoutMode {adaptive,original};
// Screen fit (Display, top rows): how the 640x384 frame meets the screen.
// automatic picks expanded on handhelds and pixelCrop on TVs and PCs;
// custom leaves it to the advanced rows below it.
enum class ScreenFit {automatic,expanded,pixelPerfect,pixelCrop,custom};
// The most of each axis pixel-perfect crop may hide before it zooms out.
inline constexpr int screenFitMaxHiddenPercent=10;

// Ranges. Fractions are stored in hundredths to keep the file format exact.
inline constexpr int presentationMaxScale=12;
inline constexpr int presentationMinFraction=100,presentationMaxFraction=800,presentationFractionStep=25;
inline constexpr int presentationMinUiPercent=50,presentationMaxUiPercent=200,presentationUiPercentStep=25;
inline constexpr int presentationMaxSafeMargin=64;
inline constexpr int presentationMinWindowWidth=640,presentationMinWindowHeight=384;
inline constexpr int presentationMaxWindowWidth=7680,presentationMaxWindowHeight=4320;

struct PresentationSettings {
    PresentationMode mode=PresentationMode::adaptive;
    AspectPreset aspect=AspectPreset::automatic;
    int aspectWidth=16,aspectHeight=9;   // custom aspect only
    int windowWidth=0,windowHeight=0;    // windowed client size; 0 keeps the default/current size
    BattleZoomMode battleZoom=BattleZoomMode::autoCover;
    int battleScale=3;                   // manual integer multiplier
    int battleFraction=250;              // fractional multiplier x100
    bool battleVisibilitySafe=false;     // presentation-only pan inside the crop range
    bool classicBattleLayout=true; // the Windows tool only; the player game uses its menu looks
    FieldZoomMode fieldZoom=FieldZoomMode::automatic;
    int fieldScale=2;
    int fieldFraction=200;
    bool fieldPerspective=false;        // Experimental, local to this launcher.
    UiLayoutMode uiLayout=UiLayoutMode::adaptive;
    int uiScalePercent=100;              // of the automatic (fit) UI size
    bool uiFractional=false;             // explicit opt-in to non-integer UI enlargement
    int safeMargin=0;                    // UI pixels kept clear at every edge
    ScreenFit fit=ScreenFit::automatic;
    int fitZoom=0;                       // 0 automatic, else the whole-number zoom
    void sanitize() {
        const auto clampInt=[](int v,int lo,int hi){return std::clamp(v,lo,hi);};
        const auto snap=[](int v,int lo,int hi,int step){v=std::clamp(v,lo,hi);return lo+(v-lo+step/2)/step*step;};
        if(aspectWidth<1||aspectHeight<1||aspectWidth>64||aspectHeight>64||
           aspectWidth>aspectHeight*4||aspectHeight>aspectWidth*4){aspectWidth=16;aspectHeight=9;if(aspect==AspectPreset::custom)aspect=AspectPreset::automatic;}
        if(windowWidth||windowHeight) {
            if(windowWidth<presentationMinWindowWidth||windowHeight<presentationMinWindowHeight||
               windowWidth>presentationMaxWindowWidth||windowHeight>presentationMaxWindowHeight)windowWidth=windowHeight=0;
        }
        battleScale=clampInt(battleScale,1,presentationMaxScale);
        fieldScale=clampInt(fieldScale,1,presentationMaxScale);
        battleFraction=snap(battleFraction,presentationMinFraction,presentationMaxFraction,presentationFractionStep);
        fieldFraction=snap(fieldFraction,presentationMinFraction,presentationMaxFraction,presentationFractionStep);
        uiScalePercent=snap(uiScalePercent,presentationMinUiPercent,presentationMaxUiPercent,presentationUiPercentStep);
        safeMargin=clampInt(safeMargin,0,presentationMaxSafeMargin);
        fitZoom=clampInt(fitZoom,0,presentationMaxScale);
    }
    friend bool operator==(const PresentationSettings& a,const PresentationSettings& b) {
        return a.mode==b.mode&&a.aspect==b.aspect&&a.aspectWidth==b.aspectWidth&&a.aspectHeight==b.aspectHeight&&
            a.windowWidth==b.windowWidth&&a.windowHeight==b.windowHeight&&a.battleZoom==b.battleZoom&&a.battleScale==b.battleScale&&
            a.battleFraction==b.battleFraction&&a.battleVisibilitySafe==b.battleVisibilitySafe&&a.classicBattleLayout==b.classicBattleLayout&&a.fieldZoom==b.fieldZoom&&
            a.fieldScale==b.fieldScale&&a.fieldFraction==b.fieldFraction&&a.fieldPerspective==b.fieldPerspective&&a.uiLayout==b.uiLayout&&a.uiScalePercent==b.uiScalePercent&&
            a.uiFractional==b.uiFractional&&a.safeMargin==b.safeMargin&&a.fit==b.fit&&a.fitZoom==b.fitZoom;
    }
    friend bool operator!=(const PresentationSettings& a,const PresentationSettings& b){return !(a==b);}
};

// ---------------------------------------------------------------- names
inline const char* presentationModeName(PresentationMode m){return m==PresentationMode::original?"original":"adaptive";}
inline const char* uiLayoutName(UiLayoutMode m){return m==UiLayoutMode::original?"original":"adaptive";}
inline std::string aspectName(const PresentationSettings& s) {
    switch(s.aspect){case AspectPreset::wide16x9:return "16:9";case AspectPreset::standard4x3:return "4:3";
    case AspectPreset::original5x3:return "5:3";case AspectPreset::custom:return std::to_string(s.aspectWidth)+":"+std::to_string(s.aspectHeight);
    default:return "auto";}
}
inline const char* battleZoomName(BattleZoomMode m) {
    switch(m){case BattleZoomMode::autoFit:return "fit";case BattleZoomMode::manual:return "manual";case BattleZoomMode::fractional:return "fractional";default:return "cover";}
}
inline const char* screenFitName(ScreenFit f) {
    switch(f){case ScreenFit::expanded:return "expanded";case ScreenFit::pixelPerfect:return "pixel";
    case ScreenFit::pixelCrop:return "crop";case ScreenFit::custom:return "custom";default:return "auto";}
}
inline const char* fieldZoomName(FieldZoomMode m) {
    switch(m){case FieldZoomMode::manual:return "manual";case FieldZoomMode::fractional:return "fractional";default:return "auto";}
}
inline std::string presentationFractionText(int hundredths) {
    std::string text=std::to_string(hundredths/100)+"."+(hundredths%100<10?"0":"")+std::to_string(hundredths%100);
    return text;
}
inline std::optional<int> parsePresentationFraction(const std::string& text) {
    // "2.5", "2.25", "3" -> hundredths. Rejects anything else.
    if(text.empty()||text.size()>6)return std::nullopt;
    int whole=0,fraction=0,digits=0;bool dot=false;
    for(char c:text){
        if(c=='.'){if(dot)return std::nullopt;dot=true;continue;}
        if(c<'0'||c>'9')return std::nullopt;
        if(!dot)whole=whole*10+(c-'0');else{if(++digits>2)return std::nullopt;fraction=fraction*10+(c-'0');}
    }
    if(dot&&digits==1)fraction*=10;
    return whole*100+fraction;
}
inline bool parseAspect(const std::string& value,PresentationSettings& s) {
    if(value=="auto"){s.aspect=AspectPreset::automatic;return true;}
    if(value=="16:9"){s.aspect=AspectPreset::wide16x9;return true;}
    if(value=="4:3"){s.aspect=AspectPreset::standard4x3;return true;}
    if(value=="5:3"||value=="original"){s.aspect=AspectPreset::original5x3;return true;}
    const auto colon=value.find(':');if(colon==std::string::npos||colon==0||colon+1>=value.size()||value.size()>5)return false;
    int w=0,h=0;
    for(std::size_t i=0;i<value.size();++i){if(i==colon)continue;const char c=value[i];if(c<'0'||c>'9')return false;(i<colon?w:h)=(i<colon?w:h)*10+(c-'0');}
    if(w<1||h<1||w>64||h>64||w>h*4||h>w*4)return false;
    s.aspect=AspectPreset::custom;s.aspectWidth=w;s.aspectHeight=h;return true;
}
inline std::array<int,2> aspectRatio(const PresentationSettings& s) {
    switch(s.aspect){case AspectPreset::wide16x9:return {16,9};case AspectPreset::standard4x3:return {4,3};
    case AspectPreset::original5x3:return {5,3};case AspectPreset::custom:return {s.aspectWidth,s.aspectHeight};default:return {0,0};}
}

// ---------------------------------------------------------------- settings file
// preview-display.cfg. Version 1 ("FFSERAPH_DISPLAY 1\n<e> <d> <f>") is still
// read; version 2 is "FFSERAPH_DISPLAY 2" followed by one "key value" per line.
// Unknown keys are ignored (forward compatible); malformed values of known keys
// are replaced by the defaults (sanitized), never trusted.
struct DisplayFileState {
    bool expanded=false,debug=true,fullscreen=false;
    PresentationSettings presentation;
    int version=0;          // 0: no/unsupported file, 1: migrated v1, 2: current
    bool fitGiven=false;    // the file names a Screen fit (0.3.2 and later)
    int rejectedValues=0;   // known keys whose values were invalid
};
// One "key value [value]" setting (file line or command-line option).
// Returns false for invalid values of known keys; unknown keys are ignored.
inline bool applyDisplaySetting(DisplayFileState& out,const std::string& key,const std::string& value,const std::string& second={}) {
    auto& p=out.presentation;
    const auto flag=[&](const std::string& v,bool& target){if(v=="0"||v=="1"){target=v=="1";return true;}return false;};
    const auto integer=[&](const std::string& v,int& target,int lo,int hi){
        if(v.empty()||v.size()>6){return false;}
        int n=0;
        for(char c:v){if(c<'0'||c>'9'){return false;}n=n*10+(c-'0');}
        if(n<lo||n>hi){return false;}
        target=n;return true;
    };
    const auto fraction=[&](const std::string& v,int& target){
        const auto f=parsePresentationFraction(v);if(!f||*f<presentationMinFraction||*f>presentationMaxFraction){return false;}
        target=*f;return true;
    };
    if(key=="expanded")return flag(value,out.expanded);
    if(key=="debug")return flag(value,out.debug);
    if(key=="fullscreen")return flag(value,out.fullscreen);
    if(key=="mode"){if(value=="adaptive")p.mode=PresentationMode::adaptive;else if(value=="original")p.mode=PresentationMode::original;else return false;return true;}
    if(key=="aspect")return parseAspect(value,p);
    if(key=="window"){int w=0,h=0;
        if(!integer(value,w,0,presentationMaxWindowWidth)||!integer(second,h,0,presentationMaxWindowHeight)||
           !((w==0&&h==0)||(w>=presentationMinWindowWidth&&h>=presentationMinWindowHeight)))return false;
        p.windowWidth=w;p.windowHeight=h;return true;}
    if(key=="battle_zoom"){
        if(value=="cover"){p.battleZoom=BattleZoomMode::autoCover;}
        else if(value=="fit"){p.battleZoom=BattleZoomMode::autoFit;}
        else if(value=="manual"){p.battleZoom=BattleZoomMode::manual;}
        else if(value=="fractional"){p.battleZoom=BattleZoomMode::fractional;}
        else{return false;}
        return true;
    }
    if(key=="battle_scale")return integer(value,p.battleScale,1,presentationMaxScale);
    if(key=="battle_fraction")return fraction(value,p.battleFraction);
    if(key=="battle_safe")return flag(value,p.battleVisibilitySafe);
    if(key=="field_zoom"){
        if(value=="auto"){p.fieldZoom=FieldZoomMode::automatic;}
        else if(value=="manual"){p.fieldZoom=FieldZoomMode::manual;}
        else if(value=="fractional"){p.fieldZoom=FieldZoomMode::fractional;}
        else{return false;}
        return true;
    }
    if(key=="field_scale")return integer(value,p.fieldScale,1,presentationMaxScale);
    if(key=="field_fraction")return fraction(value,p.fieldFraction);
    if(key=="field_perspective")return flag(value,p.fieldPerspective);
    if(key=="classic_battle_layout")return flag(value,p.classicBattleLayout);
    if(key=="ui_layout"){if(value=="adaptive")p.uiLayout=UiLayoutMode::adaptive;else if(value=="original")p.uiLayout=UiLayoutMode::original;else return false;return true;}
    if(key=="ui_scale")return integer(value,p.uiScalePercent,presentationMinUiPercent,presentationMaxUiPercent);
    if(key=="ui_fractional")return flag(value,p.uiFractional);
    if(key=="safe_margin")return integer(value,p.safeMargin,0,presentationMaxSafeMargin);
    if(key=="fit"){
        for(auto f:{ScreenFit::automatic,ScreenFit::expanded,ScreenFit::pixelPerfect,ScreenFit::pixelCrop,ScreenFit::custom})
            if(value==screenFitName(f)){p.fit=f;out.fitGiven=true;return true;}
        return false;
    }
    if(key=="fit_zoom")return integer(value,p.fitZoom,0,presentationMaxScale);
    return true;
}
inline DisplayFileState parseDisplayFile(const std::string& text) {
    DisplayFileState out;std::istringstream in(text);std::string magic;int version=0;
    if(!(in>>magic>>version)||magic!="FFSERAPH_DISPLAY")return out;
    if(version==1) {
        int e=0,d=1,f=0;std::string extra;
        if(in>>e>>d>>f && !(in>>extra) && (e==0||e==1)&&(d==0||d==1)&&(f==0||f==1)) {
            out.expanded=e!=0;out.debug=d!=0;out.fullscreen=f!=0;out.version=1;
        }
        return out;
    }
    if(version!=2)return out;
    out.version=2;std::string line;std::getline(in,line);
    while(std::getline(in,line)) {
        if(!line.empty()&&line.back()=='\r')line.pop_back();
        if(line.empty()||line[0]=='#')continue;
        std::istringstream fields(line);std::string key,value,second;fields>>key>>value>>second;
        if(!applyDisplaySetting(out,key,value,second))++out.rejectedValues;
    }
    auto& p=out.presentation;
    p.sanitize();
    // Files from before Screen fit keep what their advanced rows chose. Only
    // untouched settings move to the automatic fit.
    if(!out.fitGiven){
        auto plain=p;plain.windowWidth=plain.windowHeight=0;
        PresentationSettings defaults;
        if(!(plain==defaults))p.fit=ScreenFit::custom;
    }
    return out;
}
inline std::string serializeDisplayFile(bool expanded,bool debug,bool fullscreen,PresentationSettings p) {
    p.sanitize();std::ostringstream out;
    out<<"FFSERAPH_DISPLAY 2\n"<<"expanded "<<expanded<<"\ndebug "<<debug<<"\nfullscreen "<<fullscreen
       <<"\nmode "<<presentationModeName(p.mode)<<"\naspect "<<aspectName(p)<<"\nwindow "<<p.windowWidth<<' '<<p.windowHeight
       <<"\nbattle_zoom "<<battleZoomName(p.battleZoom)<<"\nbattle_scale "<<p.battleScale<<"\nbattle_fraction "<<presentationFractionText(p.battleFraction)
       <<"\nbattle_safe "<<p.battleVisibilitySafe<<"\nfield_zoom "<<fieldZoomName(p.fieldZoom)<<"\nfield_scale "<<p.fieldScale
       <<"\nfield_fraction "<<presentationFractionText(p.fieldFraction)<<"\nfield_perspective "<<p.fieldPerspective<<"\nui_layout "<<uiLayoutName(p.uiLayout)
       <<"\nui_scale "<<p.uiScalePercent<<"\nui_fractional "<<p.uiFractional<<"\nsafe_margin "<<p.safeMargin
       <<"\nclassic_battle_layout "<<p.classicBattleLayout<<"\nfit "<<screenFitName(p.fit)<<"\nfit_zoom "<<p.fitZoom<<'\n';
    return out.str();
}

// ---------------------------------------------------------------- viewport
// The largest centred rectangle of the selected aspect inside the available
// game region. Auto uses the complete region. Never stretches.
inline PixelRect presentationViewport(const PixelRect& region,const PresentationSettings& s) {
    if(region.empty())return {region.x,region.y,0,0};
    const auto ratio=aspectRatio(s);
    if(!ratio[0])return region;
    int w=region.width,h=int(std::int64_t(region.width)*ratio[1]/ratio[0]);
    if(h>region.height){h=region.height;w=int(std::int64_t(region.height)*ratio[0]/ratio[1]);}
    w=std::max(1,std::min(w,region.width));h=std::max(1,std::min(h,region.height));
    return {region.x+(region.width-w)/2,region.y+(region.height-h)/2,w,h};
}

// ---------------------------------------------------------------- scene transforms
struct SceneBox {float left=0,top=0,right=0,bottom=0;};
struct SceneTransform {
    double scale=1;          // physical pixels per scene pixel
    int integerScale=1;      // valid when integer
    bool integer=true;
    double originX=0,originY=0; // physical position of scene (0,0)
    PixelRect clip;          // physical clip; never larger than the viewport
    PixelRect logical;       // scene rectangle that must be rendered/composited
    std::array<int,4> crop{};// physical pixels of the native frame hidden left/top/right/bottom
    double physicalX(double sx)const{return originX+sx*scale;}
    double physicalY(double sy)const{return originY+sy*scale;}
    std::array<double,2> toScene(double px,double py)const{return {(px-originX)/scale,(py-originY)/scale};}
    // Exact physical rectangle of a scene rectangle (integer scales are exact).
    std::array<double,4> physicalRect(const PixelRect& r)const{return {physicalX(r.x),physicalY(r.y),r.width*scale,r.height*scale};}
    bool cropped()const{return crop[0]>0||crop[1]>0||crop[2]>0||crop[3]>0;}
};
// Physical crop in scene coordinates, including partial edge pixels at
// fractional scales. Keep the existing transform for all UI and camera math.
inline PixelRect visibleSceneArea(const SceneTransform& t) {
    if(t.clip.empty()||t.scale<=0)return {};
    const auto first=t.toScene(t.clip.x,t.clip.y);
    const auto end=t.toScene(t.clip.right(),t.clip.bottom());
    const int x=int(std::floor(first[0])),y=int(std::floor(first[1]));
    return intersectRect(t.logical,{x,y,int(std::ceil(end[0]))-x,int(std::ceil(end[1]))-y});
}
namespace presentation_detail {
inline void finishFrameCrop(SceneTransform& t) {
    const double l=t.physicalX(0),tp=t.physicalY(0),r=t.physicalX(presentationNativeWidth),b=t.physicalY(presentationNativeHeight);
    t.crop={std::max(0,int(std::lround(t.clip.x-l))),std::max(0,int(std::lround(t.clip.y-tp))),
            std::max(0,int(std::lround(r-t.clip.right()))),std::max(0,int(std::lround(b-t.clip.bottom())))};
}
inline void centreOrigin(SceneTransform& t,const PixelRect& v) {
    if(t.integer){
        t.originX=v.x+presentationFloorDiv(v.width-presentationNativeWidth*t.integerScale,2);
        t.originY=v.y+presentationFloorDiv(v.height-presentationNativeHeight*t.integerScale,2);
    }else{
        t.originX=std::floor(v.x+(v.width-presentationNativeWidth*t.scale)/2);
        t.originY=std::floor(v.y+(v.height-presentationNativeHeight*t.scale)/2);
    }
}
}
inline int integerFitScale(const PixelRect& v,int w=presentationNativeWidth,int h=presentationNativeHeight) {
    return std::max(1,std::min(v.width/w,v.height/h));
}
// Pixel-perfect crop: the largest whole-number zoom that hides at most
// maxHidden percent of the frame on each axis (never below the fit).
inline int integerCropScale(const PixelRect& v,int maxHidden=screenFitMaxHiddenPercent) {
    int scale=std::max(1,std::min(v.width/presentationNativeWidth,v.height/presentationNativeHeight));
    for(int next=scale+1;next<=presentationMaxScale;++next){
        const auto hidden=[&](int size,int native){
            const std::int64_t shown=std::int64_t(native)*next;
            return shown<=size?0:int((shown-size)*100/shown);
        };
        if(hidden(v.width,presentationNativeWidth)>maxHidden||hidden(v.height,presentationNativeHeight)>maxHidden)break;
        scale=next;
    }
    return scale;
}
inline int integerCoverScale(const PixelRect& v,int w=presentationNativeWidth,int h=presentationNativeHeight) {
    return std::max(1,std::max(presentationCeilDiv(std::max(v.width,1),w),presentationCeilDiv(std::max(v.height,1),h)));
}
// Pan an oversize scene inside its own crop range so that `focus` (scene
// pixels) is visible when it fits. Presentation only: no actor is moved.
inline void applyVisibilitySafePan(SceneTransform& t,const PixelRect& v,const SceneBox& focus) {
    const auto axis=[](double origin,double scale,int vstart,int vsize,int native,float lo,float hi){
        const double size=native*scale;if(size<=vsize)return origin;
        const double minOrigin=vstart+vsize-size,maxOrigin=vstart;
        // Required: origin+lo*scale>=vstart and origin+hi*scale<=vstart+vsize.
        const double needMin=vstart-lo*scale,needMax=vstart+vsize-hi*scale;
        double o=origin;
        if((hi-lo)*scale<=vsize){o=std::clamp(o,needMin,needMax);}
        else o=vstart-((lo+hi)/2*scale-vsize/2.0);
        o=std::clamp(o,minOrigin,maxOrigin);
        return std::floor(o);
    };
    t.originX=axis(t.originX,t.scale,v.x,v.width,presentationNativeWidth,focus.left,focus.right);
    t.originY=axis(t.originY,t.scale,v.y,v.height,presentationNativeHeight,focus.top,focus.bottom);
    presentation_detail::finishFrameCrop(t);
}
// Battle: the native 640x384 composition, uniformly scaled, centred and
// cropped only at presentation. Actor/effect/background geometry is untouched.
inline SceneTransform battleSceneTransform(const PixelRect& v,const PresentationSettings& s,const std::optional<SceneBox>& focus={}) {
    SceneTransform t;t.clip=v;t.logical={0,0,presentationNativeWidth,presentationNativeHeight};
    switch(s.battleZoom) {
    case BattleZoomMode::autoCover:t.integerScale=integerCoverScale(v);break;
    case BattleZoomMode::autoFit:t.integerScale=integerFitScale(v);break;
    case BattleZoomMode::manual:t.integerScale=std::clamp(s.battleScale,1,presentationMaxScale);break;
    case BattleZoomMode::fractional:t.integer=false;t.scale=std::clamp(s.battleFraction,presentationMinFraction,presentationMaxFraction)/100.0;break;
    }
    if(t.integer)t.scale=t.integerScale;
    else if(std::fabs(t.scale-std::round(t.scale))<1e-9){t.integer=true;t.integerScale=int(std::lround(t.scale));}
    presentation_detail::centreOrigin(t,v);
    presentation_detail::finishFrameCrop(t);
    if(s.battleVisibilitySafe&&focus&&t.cropped())applyVisibilitySafePan(t,v,*focus);
    return t;
}
// Field: the original frame is centred; with Expanded View the complete
// viewport is filled with genuine map pixels around it. Zooming in shrinks the
// logical area, zooming out enlarges it; the camera owners never change.
inline SceneTransform fieldSceneTransform(const PixelRect& v,const PresentationSettings& s,bool expanded) {
    SceneTransform t;
    switch(s.fieldZoom) {
    case FieldZoomMode::automatic:t.integerScale=integerFitScale(v);break;
    case FieldZoomMode::manual:t.integerScale=std::clamp(s.fieldScale,1,presentationMaxScale);break;
    case FieldZoomMode::fractional:t.integer=false;t.scale=std::clamp(s.fieldFraction,presentationMinFraction,presentationMaxFraction)/100.0;break;
    }
    if(t.integer)t.scale=t.integerScale;
    else if(std::fabs(t.scale-std::round(t.scale))<1e-9){t.integer=true;t.integerScale=int(std::lround(t.scale));}
    presentation_detail::centreOrigin(t,v);
    if(expanded) {
        const int x0=int(std::floor((v.x-t.originX)/t.scale)),y0=int(std::floor((v.y-t.originY)/t.scale));
        const int x1=int(std::ceil((v.right()-t.originX)/t.scale)),y1=int(std::ceil((v.bottom()-t.originY)/t.scale));
        t.logical={x0,y0,std::max(1,x1-x0),std::max(1,y1-y0)};
        t.clip=v;
    } else {
        t.logical={0,0,presentationNativeWidth,presentationNativeHeight};
        const auto r=t.physicalRect(t.logical);
        const PixelRect frame{int(std::floor(r[0])),int(std::floor(r[1])),int(std::ceil(r[0]+r[2]))-int(std::floor(r[0])),int(std::ceil(r[1]+r[3]))-int(std::floor(r[1]))};
        t.clip=intersectRect(v,frame);
    }
    presentation_detail::finishFrameCrop(t);
    return t;
}

// Pixel-perfect crop follows the hero: along an axis where the frame is
// larger than the viewport, move the frame inside its crop range so focus
// stays visible, then recompute what an expanded view must render.
inline void followFieldFocus(SceneTransform& t,const PixelRect& v,const SceneBox& focus,bool expanded) {
    if(!t.integer)return;
    applyVisibilitySafePan(t,v,focus);
    if(expanded){
        const int x0=int(std::floor((v.x-t.originX)/t.scale)),y0=int(std::floor((v.y-t.originY)/t.scale));
        const int x1=int(std::ceil((v.right()-t.originX)/t.scale)),y1=int(std::ceil((v.bottom()-t.originY)/t.scale));
        t.logical={x0,y0,std::max(1,x1-x0),std::max(1,y1-y0)};
        t.clip=v;
    }else{
        const auto r=t.physicalRect({0,0,presentationNativeWidth,presentationNativeHeight});
        const PixelRect frame{int(std::floor(r[0])),int(std::floor(r[1])),int(std::ceil(r[0]+r[2]))-int(std::floor(r[0])),int(std::ceil(r[1]+r[3]))-int(std::floor(r[1]))};
        t.clip=intersectRect(v,frame);
    }
    presentation_detail::finishFrameCrop(t);
}
// The settings a Screen fit stands for on viewport v. fit must be resolved
// (not automatic). fieldExpanded says whether the field may show more map.
inline PresentationSettings screenFitSettings(PresentationSettings p,ScreenFit fit,const PixelRect& v,bool& fieldExpanded) {
    if(fit==ScreenFit::custom||fit==ScreenFit::automatic)return p;
    p.aspect=AspectPreset::automatic;
    int zoom=p.fitZoom;
    if(fit==ScreenFit::pixelPerfect){zoom=zoom?zoom:integerFitScale(v);fieldExpanded=false;}
    if(fit==ScreenFit::pixelCrop)zoom=zoom?zoom:integerCropScale(v);
    if(zoom){
        p.fieldZoom=FieldZoomMode::manual;p.fieldScale=zoom;
        p.battleZoom=BattleZoomMode::manual;p.battleScale=zoom;
    }else{p.fieldZoom=FieldZoomMode::automatic;p.battleZoom=BattleZoomMode::autoCover;}
    p.sanitize();
    return p;
}

// ---------------------------------------------------------------- UI spaces
enum class UiAnchor {topLeft,top,topRight,left,center,right,bottomLeft,bottom,bottomRight};
// Overlay families (battle HUD, dialogue, banners) sit at the viewport edges and
// may use a larger UI scale. Panel families (menus, Help, results) need the
// complete 640x384 design block and clamp to the largest scale that holds it.
enum class UiFamily {overlay,panel};
struct UiSpace {
    double scale=1;int integerScale=1;bool integer=true;
    int width=presentationNativeWidth,height=presentationNativeHeight; // logical canvas
    double originX=0,originY=0;      // physical position of canvas (0,0)
    PixelRect clip;                   // physical
    int marginX=0,marginY=0;          // effective safe margins (UI pixels)
    bool adaptive=true;
    int clippedTop=0,clippedBottom=0; // classic battle, in whole scene pixels
    // Re-flow (adaptive only): the 640x384 design block spans 640*stretchX by
    // 384*stretchY canvas pixels. Positions and window sizes stretch; text
    // and pictures keep their whole-pixel size (frontends draw them so).
    double stretchX=1,stretchY=1;
    int blockWidth()const{return int(std::lround(presentationNativeWidth*stretchX));}
    int blockHeight()const{return int(std::lround(presentationNativeHeight*stretchY));}
    // Offset of a 640x384 design block for an anchor, in canvas pixels.
    std::array<int,2> offset(UiAnchor a)const {
        if(!adaptive){
            switch(a){
            case UiAnchor::topLeft:case UiAnchor::top:case UiAnchor::topRight:return {0,clippedTop};
            case UiAnchor::bottomLeft:case UiAnchor::bottom:case UiAnchor::bottomRight:return {0,-clippedBottom};
            default:return {0,(clippedTop-clippedBottom)/2};
            }
        }
        const int spareX=width-blockWidth(),spareY=height-blockHeight();
        int dx=spareX/2,dy=spareY/2;
        switch(a){case UiAnchor::topLeft:case UiAnchor::left:case UiAnchor::bottomLeft:dx=std::min(marginX,std::max(0,spareX));break;
        case UiAnchor::topRight:case UiAnchor::right:case UiAnchor::bottomRight:dx=spareX-std::min(marginX,std::max(0,spareX));break;default:break;}
        switch(a){case UiAnchor::topLeft:case UiAnchor::top:case UiAnchor::topRight:dy=std::min(marginY,std::max(0,spareY));break;
        case UiAnchor::bottomLeft:case UiAnchor::bottom:case UiAnchor::bottomRight:dy=spareY-std::min(marginY,std::max(0,spareY));break;default:break;}
        return {dx,dy};
    }
    // Full-width band (design y/height) for windows that span the original
    // width; returned in the design coordinates of `a`.
    PixelRect band(UiAnchor a,int y,int h)const {
        const auto o=offset(a);if(!adaptive)return {0,y,presentationNativeWidth,h};
        const int mx=std::min(marginX,std::max(0,(width-blockWidth())/2));
        return {int(std::floor((mx-o[0])/stretchX)),y,int(std::ceil((width-2*mx)/stretchX)),h};
    }
    // Whole canvas in the design coordinates of `a` (backgrounds).
    PixelRect canvas(UiAnchor a)const {
        const auto o=offset(a);
        if(stretchX==1&&stretchY==1)return {-o[0],-o[1],width,height};
        // Floor, never past the screen: full-screen menus keep their right
        // and bottom borders visible.
        return {int(std::ceil(-o[0]/stretchX)),int(std::ceil(-o[1]/stretchY)),int(std::floor(width/stretchX)),int(std::floor(height/stretchY))};
    }
    std::array<double,2> toCanvas(double px,double py)const{return {(px-originX)/scale,(py-originY)/scale};}
    std::array<double,2> toDesign(double px,double py,UiAnchor a)const{const auto c=toCanvas(px,py);const auto o=offset(a);return {(c[0]-o[0])/stretchX,(c[1]-o[1])/stretchY};}
    std::array<double,4> physicalCanvas()const{return {originX,originY,width*scale,height*scale};}
};
inline UiSpace uiSpace(const PixelRect& v,const PresentationSettings& s,UiFamily family) {
    UiSpace u;u.clip=v;u.adaptive=s.uiLayout==UiLayoutMode::adaptive;
    const int base=integerFitScale(v);
    const double requested=base*s.uiScalePercent/100.0;
    // Overlay families tolerate up to 24 design pixels of vertical overlap.
    // The original UI layout always needs the complete fixed design block.
    const int needH=family==UiFamily::panel||!u.adaptive?presentationNativeHeight:presentationNativeHeight-24;
    const double available=std::min(double(v.width)/presentationNativeWidth,double(v.height)/needH);
    const double fit=std::max(1.0,available);
    if(u.adaptive&&available>0.0&&available<1.0) {
        // A handheld display or narrow aspect preset can be smaller than the
        // original design. Fit its panels and overlays on screen.
        u.scale=available;u.integer=false;
    } else if(s.uiFractional) {
        u.scale=std::clamp(requested,1.0,fit);
        if(std::fabs(u.scale-std::round(u.scale))<1e-9){u.integer=true;u.integerScale=int(std::lround(u.scale));u.scale=u.integerScale;}
        else u.integer=false;
    } else {
        u.integer=true;
        u.integerScale=std::max(1,std::min(int(std::lround(requested)),std::max(1,int(std::floor(fit+1e-9)))));
        u.scale=u.integerScale;
    }
    if(u.adaptive) {
        u.width=std::max(1,int(std::floor(v.width/u.scale+1e-9)));u.height=std::max(1,int(std::floor(v.height/u.scale+1e-9)));
    }
    const double w=u.width*u.scale,h=u.height*u.scale;
    u.originX=u.integer?v.x+presentationFloorDiv(v.width-int(std::lround(w)),2):std::floor(v.x+(v.width-w)/2);
    u.originY=u.integer?v.y+presentationFloorDiv(v.height-int(std::lround(h)),2):std::floor(v.y+(v.height-h)/2);
    u.marginX=std::min(s.safeMargin,std::max(0,(u.width-presentationNativeWidth)/2));
    u.marginY=std::min(s.safeMargin,std::max(0,(u.height-presentationNativeHeight)/2));
    return u;
}

// Re-flow at a whole scale (owner decision, 15 December): the largest whole
// scale at which the 640x384 design block, stretched or squeezed by at most
// the given factors, fills `v`. Windows and spacing stretch to fill; glyphs and
// pictures keep the whole scale. Returns a UiSpace with stretch set.
inline UiSpace reflowUiSpace(const PixelRect& v,double minStretch=0.84,double maxStretch=1.5) {
    if(v.width>0&&v.height>0&&(v.width<presentationNativeWidth*minStretch||
        v.height<presentationNativeHeight*minStretch))
        return uiSpace(v,PresentationSettings{},UiFamily::panel);
    UiSpace u;u.clip=v;u.adaptive=true;u.integer=true;
    int scale=1;
    for(int s=presentationMaxScale;s>1;--s)
        if(v.width>=presentationNativeWidth*s*minStretch&&v.height>=presentationNativeHeight*s*minStretch){scale=s;break;}
    u.integerScale=scale;u.scale=scale;
    u.width=std::max(1,v.width/scale);u.height=std::max(1,v.height/scale);
    u.stretchX=std::clamp(double(u.width)/presentationNativeWidth,std::min(1.0,minStretch),maxStretch);
    u.stretchY=std::clamp(double(u.height)/presentationNativeHeight,std::min(1.0,minStretch),maxStretch);
    u.originX=v.x+presentationFloorDiv(v.width-u.width*scale,2);
    u.originY=v.y+presentationFloorDiv(v.height-u.height*scale,2);
    return u;
}

// ---------------------------------------------------------------- complete layout
struct PresentationLayout {
    PixelRect region;    // available game region (client minus debug chrome)
    PixelRect viewport;  // aspect-corrected presentation viewport
    PixelRect effects;   // fullscreen effect coverage
    SceneTransform battle,field;
    UiSpace overlay,panel;
};
inline PresentationLayout computePresentationLayout(const PixelRect& region,const PresentationSettings& s,bool expandedField,
    const std::optional<SceneBox>& battleFocus={}) {
    PresentationLayout l;l.region=region;l.viewport=presentationViewport(region,s);l.effects=l.viewport;
    l.battle=battleSceneTransform(l.viewport,s,battleFocus);
    l.field=fieldSceneTransform(l.viewport,s,expandedField);
    l.overlay=uiSpace(l.viewport,s,UiFamily::overlay);
    l.panel=uiSpace(l.viewport,s,UiFamily::panel);
    return l;
}
inline void applyClassicBattleLayout(PresentationLayout& layout,const PresentationSettings& settings,
    const std::optional<SceneBox>& focus) {
    const auto& viewport=layout.viewport;
    constexpr int compactHeight=360;
    const int room=integerFitScale(viewport,presentationNativeWidth,compactHeight);
    auto options=settings;
    options.battleZoom=BattleZoomMode::manual;
    options.battleScale=std::clamp(int(std::lround(layout.battle.scale)),1,room);
    options.battleVisibilitySafe=true;
    auto battle=battleSceneTransform(viewport,options,focus);
    if(viewport.width>0&&viewport.height>0&&
        (viewport.width<presentationNativeWidth||viewport.height<compactHeight)){
        battle.integer=false;
        battle.scale=std::min(double(viewport.width)/presentationNativeWidth,
            double(viewport.height)/presentationNativeHeight);
        presentation_detail::centreOrigin(battle,viewport);
        presentation_detail::finishFrameCrop(battle);
    }
    if(focus&&battle.cropped()&&(battle.physicalX(focus->left)<viewport.x||battle.physicalY(focus->top)<viewport.y||
        battle.physicalX(focus->right)>viewport.right()||battle.physicalY(focus->bottom)>viewport.bottom())){
        options.battleZoom=BattleZoomMode::autoFit;
        battle=battleSceneTransform(viewport,options);
    }
    // A cropped picture loses rows from the top first (owner polish,
    // 16 December): the windows then cover the same bottom rows as in the
    // original 640x384 screen, so the lowest fighter stays clear of them.
    // Only while every fighter and enemy (the focus box) keeps its top.
    if(battle.crop[1]+battle.crop[3]>0){
        const double bottomAligned=viewport.bottom()-presentationNativeHeight*battle.scale;
        if(!focus||bottomAligned+focus->top*battle.scale>=viewport.y){
            battle.originY=std::floor(bottomAligned);presentation_detail::finishFrameCrop(battle);
        }
    }
    layout.battle=battle;
    const auto bounds=battle.physicalRect(battle.logical);
    UiSpace ui;
    ui.adaptive=false;ui.scale=battle.scale;ui.integer=battle.integer;ui.integerScale=battle.integerScale;
    ui.originX=battle.originX;ui.originY=battle.originY;
    ui.clip=intersectRect(viewport,{int(bounds[0]),int(bounds[1]),int(bounds[2]),int(bounds[3])});
    ui.clippedTop=presentationCeilDiv(battle.crop[1],battle.integerScale);
    ui.clippedBottom=presentationCeilDiv(battle.crop[3],battle.integerScale);
    layout.overlay=layout.panel=ui;
}
// Classic battle windows that would cover a fighter (owner decision,
// 16 December): the bottom windows shrink a little in proportion, their
// bottom edge fixed, until the lowest fighter (the focus box's bottom) clears
// them, by at most 20%. Glyphs and icons keep the whole scale; only window
// heights and row gaps shrink. Returns the overlay to draw the windows with.
constexpr int classicBattleHudTop=275; // battle_hud.cpp windows: y 275..384
inline UiSpace classicHudSpace(const UiSpace& overlay,const std::optional<SceneBox>& focus) {
    if(!focus||overlay.clippedBottom!=0||overlay.adaptive)return overlay; // only the bottom-aligned classic picture
    const int visibleBottom=presentationNativeHeight;
    const double clear=focus->bottom+2.0;
    if(clear<=classicBattleHudTop||visibleBottom<=classicBattleHudTop)return overlay;
    auto u=overlay;
    u.stretchY=std::clamp((visibleBottom-clear)/double(visibleBottom-classicBattleHudTop),0.8,1.0);
    u.originY+=visibleBottom*(1-u.stretchY)*u.scale;
    return u;
}
// The game region inside the desktop chrome. Debug panels keep the 960x736
// desktop layout's (0,48,960,576) game area; hidden panels use the client.
inline PixelRect presentationRegion(int clientWidth,int clientHeight,bool debugPanels,int chromeHeight=736) {
    if(clientWidth<=0||clientHeight<=0)return {0,0,0,0};
    if(!debugPanels)return {0,0,clientWidth,clientHeight};
    const double ui=std::min(double(clientWidth)/960,double(clientHeight)/chromeHeight);
    const double origin=(clientHeight-chromeHeight*ui)/2;
    const int top=int(std::lround(origin+48*ui)),bottom=int(std::lround(origin+624*ui));
    return {0,top,clientWidth,std::max(0,bottom-top)};
}
// Count of boxes not completely inside the clip (debug status / Auto Fit hint).
inline int presentationCroppedBoxes(const SceneTransform& t,const std::vector<SceneBox>& boxes) {
    int n=0;
    for(const auto& b:boxes){
        if(b.right<=b.left||b.bottom<=b.top)continue;
        if(t.physicalX(b.left)<t.clip.x-0.5||t.physicalY(b.top)<t.clip.y-0.5||
           t.physicalX(b.right)>t.clip.right()+0.5||t.physicalY(b.bottom)>t.clip.bottom()+0.5)++n;
    }
    return n;
}
inline std::optional<SceneBox> presentationUnion(const std::vector<SceneBox>& boxes) {
    std::optional<SceneBox> u;
    for(const auto& b:boxes){if(b.right<=b.left||b.bottom<=b.top)continue;
        if(!u)u=b;else{u->left=std::min(u->left,b.left);u->top=std::min(u->top,b.top);u->right=std::max(u->right,b.right);u->bottom=std::max(u->bottom,b.bottom);}}
    return u;
}
// Short human-readable description used by the options page and debug status.
inline std::string battleZoomLabel(const PresentationSettings& s) {
    switch(s.battleZoom){case BattleZoomMode::autoFit:return "Auto Fit";case BattleZoomMode::manual:return "Manual "+std::to_string(s.battleScale)+"x";
    case BattleZoomMode::fractional:return "Fractional "+presentationFractionText(s.battleFraction)+"x";default:return "Auto Cover";}
}
inline std::string fieldZoomLabel(const PresentationSettings& s) {
    switch(s.fieldZoom){case FieldZoomMode::manual:return "Manual "+std::to_string(s.fieldScale)+"x";
    case FieldZoomMode::fractional:return "Fractional "+presentationFractionText(s.fieldFraction)+"x";default:return "Auto";}
}

// ---------------------------------------------------------------- controls
// Zoom steps used by the hotkeys and the Display options page. `current` is
// the effective scale of the active transform so that leaving an automatic
// mode continues from what is on screen.
inline void stepBattleZoom(PresentationSettings& s,double current,int delta) {
    if(s.battleZoom==BattleZoomMode::fractional){s.battleFraction+=delta*presentationFractionStep;s.sanitize();return;}
    const int base=std::max(1,int(std::lround(current)));
    s.battleZoom=BattleZoomMode::manual;s.battleScale=std::clamp(base+delta,1,presentationMaxScale);
}
inline void stepFieldZoom(PresentationSettings& s,double current,int delta) {
    if(s.fieldZoom==FieldZoomMode::fractional){s.fieldFraction+=delta*presentationFractionStep;s.sanitize();return;}
    const int base=std::max(1,int(std::lround(current)));
    s.fieldZoom=FieldZoomMode::manual;s.fieldScale=std::clamp(base+delta,1,presentationMaxScale);
}
// "Immediate return to Auto Fit"; pressed again it restores Auto Cover.
inline void toggleBattleFit(PresentationSettings& s) {
    s.battleZoom=s.battleZoom==BattleZoomMode::autoFit?BattleZoomMode::autoCover:BattleZoomMode::autoFit;
}
inline void stepUiScale(PresentationSettings& s,int delta) {s.uiScalePercent+=delta*presentationUiPercentStep;s.sanitize();}
inline void cycleAspect(PresentationSettings& s,int delta=1) {
    constexpr AspectPreset order[]{AspectPreset::automatic,AspectPreset::wide16x9,AspectPreset::standard4x3,AspectPreset::original5x3};
    int i=0;for(int k=0;k<4;++k)if(order[k]==s.aspect)i=k;
    s.aspect=order[(i+delta+4)%4];
}
inline void cycleBattleZoomMode(PresentationSettings& s,int delta=1) {
    constexpr BattleZoomMode order[]{BattleZoomMode::autoCover,BattleZoomMode::autoFit,BattleZoomMode::manual,BattleZoomMode::fractional};
    int i=0;for(int k=0;k<4;++k)if(order[k]==s.battleZoom)i=k;
    s.battleZoom=order[(i+delta+4)%4];
}
inline void cycleFieldZoomMode(PresentationSettings& s,int delta=1) {
    constexpr FieldZoomMode order[]{FieldZoomMode::automatic,FieldZoomMode::manual,FieldZoomMode::fractional};
    int i=0;for(int k=0;k<3;++k)if(order[k]==s.fieldZoom)i=k;
    s.fieldZoom=order[(i+delta+3)%3];
}
// Windowed client-size presets offered by the options page (0x0 = keep).
inline constexpr std::array<std::array<int,2>,12> presentationWindowPresets{{
    {0,0},{640,384},{1280,768},{1024,768},{1280,960},{1600,1200},{1280,720},{1600,900},{1920,1080},{2560,1440},{3840,2160},{1920,1152}}};
inline void cycleWindowPreset(PresentationSettings& s,int delta) {
    int i=0;for(int k=0;k<int(presentationWindowPresets.size());++k)
        if(presentationWindowPresets[k][0]==s.windowWidth&&presentationWindowPresets[k][1]==s.windowHeight)i=k;
    const int n=int(presentationWindowPresets.size());i=(i+delta+n)%n;
    s.windowWidth=presentationWindowPresets[i][0];s.windowHeight=presentationWindowPresets[i][1];
}
}
