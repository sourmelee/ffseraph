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
        const char* prefixes[]={"Presentation","Aspect ratio","Window size","Full screen","Battle zoom    ","Battle zoom level",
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

        // The menu changes presentation only; the stored file round-trips.
        const auto text=serializeDisplayFile(expanded,false,fullscreen,p);
        const auto parsed=parseDisplayFile(text);
        check(parsed.version&&parsed.expanded==expanded&&parsed.fullscreen==fullscreen&&
            serializeDisplayFile(parsed.expanded,false,parsed.fullscreen,parsed.presentation)==text,"display file round trip");
        std::cout<<"app display menu: "<<labels.size()<<" rows OK\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
