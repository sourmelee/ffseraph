// The shared Display menu (app_display_menu.h) is the one list every
// frontend shows. No game data needed.
#include "app_display_menu.h"
#include <iostream>
#include <stdexcept>
#include <string>

using namespace seraph;
namespace {
void check(bool condition,const std::string& reason){if(!condition)throw std::runtime_error(reason);}
bool starts(const std::string& text,const std::string& prefix){return text.rfind(prefix,0)==0;}
}

int main() {
    try {
        PresentationSettings p;bool fullscreen=false,expanded=false;
        auto labels=displayMenuLabels(p,fullscreen,expanded);
        check(int(labels.size())==int(DisplayMenuRow::count),"one label per row");
        const char* prefixes[]={"Screen fit","Zoom","Presentation","Aspect ratio","Window size","Full screen","Battle zoom    ","Battle zoom level",
            "Keep combatants visible","Field zoom    ","Field zoom level","Expanded field view","UI layout","UI scale",
            "Fractional UI","Safe margin","Experimental field perspective","Battle layout","Back"};
        for(int i=0;i<int(labels.size());++i)check(starts(labels[i],prefixes[i]),"row order: "+labels[i]);

        check(adjustDisplayMenu(p,fullscreen,expanded,int(DisplayMenuRow::fullscreen),1)==DisplayMenuEffect::fullscreen&&fullscreen,
            "full screen toggles and asks the frontend to apply it");
        check(adjustDisplayMenu(p,fullscreen,expanded,int(DisplayMenuRow::expandedField),-1)==DisplayMenuEffect::none&&expanded,
            "expanded field toggles on either direction");
        check(adjustDisplayMenu(p,fullscreen,expanded,int(DisplayMenuRow::back),1)==DisplayMenuEffect::back,"back");
        check(adjustDisplayMenu(p,fullscreen,expanded,int(DisplayMenuRow::windowSize),1)==DisplayMenuEffect::windowSize&&p.windowWidth>0,
            "window size picks a preset and asks the frontend to resize");

        const int before=p.battleScale;
        adjustDisplayMenu(p,fullscreen,expanded,int(DisplayMenuRow::battleZoomLevel),1);
        check(p.battleZoom==BattleZoomMode::manual&&p.battleScale==before+1,"zoom level switches integer zoom to manual");
        for(int i=0;i<100;++i)adjustDisplayMenu(p,fullscreen,expanded,int(DisplayMenuRow::battleZoomLevel),1);
        check(p.battleScale==presentationMaxScale,"zoom level is clamped");
        for(int i=0;i<100;++i)adjustDisplayMenu(p,fullscreen,expanded,int(DisplayMenuRow::safeMargin),1);
        check(p.safeMargin==presentationMaxSafeMargin,"safe margin is clamped");
        for(int i=0;i<100;++i)adjustDisplayMenu(p,fullscreen,expanded,int(DisplayMenuRow::safeMargin),-1);
        check(p.safeMargin==0,"safe margin floor");

        // Screen fit: Automatic by default; advanced rows make it Custom.
        check(p.fit==ScreenFit::custom,"advanced rows set the fit to Custom");
        PresentationSettings q;
        check(q.fit==ScreenFit::automatic&&q.fitZoom==0,"Screen fit starts Automatic");
        adjustDisplayMenu(q,fullscreen,expanded,int(DisplayMenuRow::screenFit),1);
        check(q.fit==ScreenFit::expanded,"Screen fit steps to Expanded");
        adjustDisplayMenu(q,fullscreen,expanded,int(DisplayMenuRow::zoom),1);
        check(q.fit==ScreenFit::expanded&&q.fitZoom==1,"Zoom steps from Auto to 1x");
        adjustDisplayMenu(q,fullscreen,expanded,int(DisplayMenuRow::zoom),-2);
        check(q.fitZoom==8,"Zoom wraps from Auto back to 8x");
        check(starts(displayMenuLabels(PresentationSettings{},false,false,ScreenFit::pixelCrop)[0],"Screen fit    Automatic (Pixel-perfect crop)"),
              "Automatic names its choice");
        // Pixel-perfect crop hides at most 10% of an axis.
        check(integerCropScale({0,0,1280,720})==2&&integerCropScale({0,0,1920,1080})==3&&integerCropScale({0,0,2560,1440})==4&&
              integerCropScale({0,0,1280,800})==2&&integerCropScale({0,0,960,544})==1&&integerCropScale({0,0,1024,768})==1&&
              integerCropScale({0,0,3840,2160})==6&&integerCropScale({0,0,640,480})==1,"crop zoom per screen");
        bool more=true;
        auto crop=screenFitSettings(PresentationSettings{},ScreenFit::pixelCrop,{0,0,1920,1080},more);
        check(more&&crop.fieldZoom==FieldZoomMode::manual&&crop.fieldScale==3&&crop.battleScale==3,"crop uses one zoom for field and battle");
        auto perfect=screenFitSettings(PresentationSettings{},ScreenFit::pixelPerfect,{0,0,1920,1080},more);
        check(!more&&perfect.fieldScale==2&&perfect.battleZoom==BattleZoomMode::manual,"pixel-perfect fits whole and shows no extra map");
        {
            // The crop follows the hero: a hero at the frame's foot stays on screen.
            const PixelRect v{0,0,1920,1080};
            for(const bool expandedView:{true,false}){
                PresentationSettings c;c.fieldZoom=FieldZoomMode::manual;c.fieldScale=3;
                auto t=fieldSceneTransform(v,c,expandedView);
                check(t.cropped()&&t.physicalY(384)>v.bottom(),"3x on 1080p hides part of the frame");
                followFieldFocus(t,v,SceneBox{300,330,364,384},expandedView);
                check(t.physicalY(384)<=v.bottom()&&t.physicalY(0)>=v.y-3*384+1080&&t.originY<=0,"the crop moves to keep the hero's feet");
                followFieldFocus(t,v,SceneBox{300,0,364,40},expandedView);
                check(t.physicalY(0)>=v.y,"the crop moves to keep a hero at the top");
                if(expandedView)check(t.logical.y<=0&&t.logical.y+t.logical.height>=360&&t.clip==v,"expanded crop renders the moved rows");
            }
        }
        {
            // Untouched files from before Screen fit become Automatic; customised ones Custom.
            PresentationSettings old;old.windowWidth=1280;old.windowHeight=720;
            auto text=serializeDisplayFile(true,false,false,old);
            text=text.substr(0,text.find("fit "));
            check(parseDisplayFile(text).presentation.fit==ScreenFit::automatic,"an untouched old file becomes Automatic");
            old.fieldZoom=FieldZoomMode::manual;
            text=serializeDisplayFile(true,false,false,old);text=text.substr(0,text.find("fit "));
            check(parseDisplayFile(text).presentation.fit==ScreenFit::custom,"a customised old file stays Custom");
        }
        // The menu changes presentation only; the stored file round-trips.
        const auto text=serializeDisplayFile(expanded,false,fullscreen,p);
        const auto parsed=parseDisplayFile(text);
        check(parsed.version&&parsed.expanded==expanded&&parsed.fullscreen==fullscreen&&
            serializeDisplayFile(parsed.expanded,false,parsed.fullscreen,parsed.presentation)==text,"display file round trip");
        std::cout<<"app display menu: "<<labels.size()<<" rows OK\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
