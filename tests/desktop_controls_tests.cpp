#include "desktop_controls.h"
#include "preview_window_colors.h"
#ifdef _WIN32
#include "preview_controls.h"
#endif
#include <chrono>
#include <iostream>
#include <stdexcept>

using namespace seraph;
using namespace seraph::desktop;
namespace {
void check(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
constexpr unsigned left=padLeftShoulder,right=padRightShoulder;
void testChords(DesktopControls controls) {
    constexpr int art=gameplayControlCount;
    check(controls.bind(art,left|right,true),"Cannot bind a two-button shortcut");
    check(!controls.bind(art,left,true),"A shortcut should not take a gameplay button");
    ControllerChords chords;
    auto first=chords.sample(left,controls);
    auto pair=chords.sample(left|right,controls);
    auto hold=chords.sample(left|right,controls);
    auto finish=chords.sample(right,controls);
    auto release=chords.sample(0,controls);
    check(!first.held&&pair.shortcuts[art]&&!pair.held&&!hold.shortcuts[art]&&!hold.held&&
        !finish.held&&!release.held,"Staggered chord sent standalone input or repeated");
    first=chords.sample(left,controls);
    release=chords.sample(0,controls);
    check(!first.held&&release.pressed==left&&!release.shortcuts[art],"A short standalone tap was lost");
    chords.sample(0,controls);
    chords.sample(left,controls);chords.sample(left,controls);
    auto solo=chords.sample(left,controls);
    pair=chords.sample(left|right,controls);
    check(solo.pressed==left&&!pair.shortcuts[art]&&(pair.held&left),"An already delivered press was stolen");
    check(controls.bind(art,0,true)&&controls.pad[art]==0,"Cannot clear a controller shortcut");
}
void testConsoleDefaults() {
    DesktopControls controls;
    check(DesktopControls::validBindings(controls.keys,controls.pad),"Invalid console defaults");
    check(controls.sharedCancelKey(keyShift)&&controls.logicalKey(keyBack)==keyBack&&
          controls.logicalKey(keySpace)==keyReturn,"Shared keyboard control or fallback missing");
    check(controls.pad[cancelControl]==padB&&controls.pad[dashControl]==padB&&
          controls.pad[partyMenuControl]==padMenuDefault&&controls.pad[shopModeControl]==padMapDefault&&
          padMenuDefault==padY&&padMapDefault==padX&&
          controls.pad[pauseControl]==padStart&&controls.pad[minimapControl]==padBack,
          "Incorrect console buttons");
    check(padButtonName(controls.pad[partyMenuControl])=="Y"&&
          padButtonName(controls.pad[shopModeControl])=="X","Prompts do not show the physical button");
    check(controls.bind(dashControl,'D',false)&&controls.logicalKey(keyShift)==keyBack&&
          controls.bind(dashControl,keyShift,false)&&controls.sharedCancelKey(keyShift),
          "Cancel and Dash cannot be split and combined");
    check(!controls.bind(dashControl,padStart,true)&&!controls.bind(dashControl,padBack,true),
          "Dash can conflict with a display or pause shortcut");

#ifdef _WIN32
    XINPUT_GAMEPAD pad{};
    pad.bLeftTrigger=XINPUT_GAMEPAD_TRIGGER_THRESHOLD;
    check(controllerButtonMask(pad)==0,"Trigger dead zone admitted an input");
    ControllerChords chords;
    pad.bLeftTrigger=255;
    for(int i=0;i<8;++i){
        const auto s=chords.sample(controllerButtonMask(pad),controls);
        check(!s.held&&!s.shortcuts[gameplayControlCount],"Holding one trigger emitted an action");
    }
    pad.bRightTrigger=255;
    check(chords.sample(controllerButtonMask(pad),controls).shortcuts[gameplayControlCount],"Staggered triggers did not switch artwork");
    check(!chords.sample(controllerButtonMask(pad),controls).shortcuts[gameplayControlCount],"Held triggers switched again");
    pad.bRightTrigger=0;chords.sample(controllerButtonMask(pad),controls);pad.bRightTrigger=255;
    check(!chords.sample(controllerButtonMask(pad),controls).shortcuts[gameplayControlCount],"Partly released chord repeated");
    chords.sample(0,controls);
    check(chords.sample(controllerButtonMask(pad),controls).shortcuts[gameplayControlCount],"Released chord failed to rearm");
#endif
}
void testFiles(const std::filesystem::path& directory) {
    DesktopControls defaults,controls;
    const auto prefix="desktop-controls-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    controls.file=directory/(prefix+".cfg");
    for(int version=1;version<=4;++version){
        std::ofstream legacy(controls.file);
        legacy<<"FFSERAPH_CONTROLS_"<<version<<" 0\nartwork 75 768\n";
        legacy.close();
        check(controls.load()&&controls.migrated&&!controls.controller&&controls.keys==defaults.keys&&
              controls.pad==defaults.pad,"Older preferences failed to migrate to the console defaults");
    }
    check(controls.bind(gameplayControlCount,'K',false)&&controls.bind(gameplayControlCount,left|right,true)&&
          controls.save(),"Could not save named shortcuts");
    DesktopControls loaded;loaded.file=controls.file;
    check(loaded.load()&&!loaded.migrated&&loaded.keys==controls.keys&&loaded.pad==controls.pad&&
          loaded.controller==controls.controller,"Named controls did not round trip");
    const int art=gameplayControlCount;
    auto oldPad=defaults.pad;
    oldPad[partyMenuControl]=padY;
    oldPad[shopModeControl]=padX;
    std::swap(oldPad[confirmControl],oldPad[partyMenuControl]);
    oldPad[art]=padY|left;
    std::ofstream old(controls.file);
    old<<"FFSERAPH_CONTROLS_5 0\n";
    for(int i=0;i<controlCount;++i)old<<controlIds[i]<<' '<<controls.keys[i]<<' '<<oldPad[i]<<'\n';
    old.close();
    check(loaded.load()&&loaded.migrated&&!loaded.controller&&loaded.keys==controls.keys&&
          loaded.pad[confirmControl]==padX&&loaded.pad[partyMenuControl]==padA&&loaded.pad[shopModeControl]==padY&&
          loaded.pad[art]==(padX|left),"X/Y migration lost a custom binding, chord or enablement");
    const auto migratedPad=loaded.pad;
    check(loaded.save()&&loaded.load()&&!loaded.migrated&&loaded.pad==migratedPad,"X/Y migration repeated after saving");
    {
        // Files written before the Game speed control keep every binding and
        // give the new control G, or the first free letter if G is taken.
        auto keys=defaults.keys;
        std::ofstream before(controls.file);before<<"FFSERAPH_CONTROLS_6 1\n";
        for(int i=0;i<firstAddedControl;++i)before<<controlIds[i]<<' '<<keys[i]<<' '<<defaults.pad[i]<<'\n';
        before.close();
        check(loaded.load()&&loaded.keys[gameSpeedControl]=='G'&&loaded.pad[gameSpeedControl]==0,"Old controls did not gain the Game speed key");
        keys[sortControl]='G';
        std::ofstream taken(controls.file);taken<<"FFSERAPH_CONTROLS_6 1\n";
        for(int i=0;i<firstAddedControl;++i)taken<<controlIds[i]<<' '<<keys[i]<<' '<<defaults.pad[i]<<'\n';
        taken.close();
        check(loaded.load()&&loaded.keys[sortControl]=='G'&&loaded.keys[gameSpeedControl]=='A',"Game speed took a key the player already bound");
        // A version 6 file with the old default pair (menu X, map Y) moves
        // to menu Y, map X once; a changed pair stays as the player set it.
        {
            auto pad=defaults.pad;pad[partyMenuControl]=padX;pad[shopModeControl]=padY;
            std::ofstream six(controls.file);six<<"FFSERAPH_CONTROLS_6 1\n";
            for(int i=0;i<controlCount;++i)six<<controlIds[i]<<' '<<defaults.keys[i]<<' '<<pad[i]<<'\n';
            six.close();
            check(loaded.load()&&loaded.migrated&&loaded.pad[partyMenuControl]==padY&&loaded.pad[shopModeControl]==padX,
                  "Old default menu and map buttons did not swap");
            check(loaded.save()&&loaded.load()&&!loaded.migrated&&loaded.pad[partyMenuControl]==padY,"The menu button swap repeated");
            pad[partyMenuControl]=padX;pad[shopModeControl]=padLeftThumb;pad[optimizeControl]=padY;
            std::ofstream custom(controls.file);custom<<"FFSERAPH_CONTROLS_6 1\n";
            for(int i=0;i<controlCount;++i)custom<<controlIds[i]<<' '<<defaults.keys[i]<<' '<<pad[i]<<'\n';
            custom.close();
            check(loaded.load()&&!loaded.migrated&&loaded.pad[partyMenuControl]==padX&&loaded.pad[shopModeControl]==padLeftThumb,
                  "A changed menu button was moved");
        }
        std::ofstream missing(controls.file);missing<<"FFSERAPH_CONTROLS_6 1\n";
        for(int i=1;i<controlCount;++i)missing<<controlIds[i]<<' '<<defaults.keys[i]<<' '<<defaults.pad[i]<<'\n';
        missing.close();
        check(!loaded.load(),"A file missing an original control still loaded");
    }
    std::filesystem::remove(controls.file);
}
void testColorFile(const std::filesystem::path& directory){
    WindowColors color;
    color.file=directory/("desktop-colors-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())+".cfg");
    color.preset=WindowPreset::mobile;
    check(color.save(),"Could not save a window preset");
    color.setChannel(3,0,0x31);
    check(color.save(),"Could not replace a window preset");
    WindowColors loaded;loaded.file=color.file;
    check(loaded.load()&&loaded.preset==WindowPreset::custom&&loaded.corners()==color.corners(),"Window color file changed its corners");
    check(windowGradientColor(loaded.corners(),32,32,32)==0x311058,"Gradient lost the bottom-right corner");
    std::filesystem::remove(color.file);
}
}
int main(int argc,char** argv){
    try{
        check(argc==2,"Expected test build directory");
        testChords(DesktopControls{});
        testConsoleDefaults();
        testFiles(argv[1]);
        testColorFile(argv[1]);
        std::cout<<"Desktop shortcut, chord and migration contracts passed\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
