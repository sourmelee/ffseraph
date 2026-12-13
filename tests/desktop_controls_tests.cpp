#include "preview_controls.h"
#include <chrono>
#include <iostream>
#include <stdexcept>

using namespace seraph;
namespace {
void check(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
constexpr unsigned left=XINPUT_GAMEPAD_LEFT_SHOULDER,right=XINPUT_GAMEPAD_RIGHT_SHOULDER;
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
    check(controls.sharedCancelKey(VK_SHIFT)&&controls.logicalKey(VK_BACK)==VK_BACK&&
          controls.logicalKey(VK_SPACE)==VK_RETURN,"Shared keyboard control or fallback missing");
    check(controls.pad[cancelControl]==XINPUT_GAMEPAD_B&&controls.pad[dashControl]==XINPUT_GAMEPAD_B&&
          controls.pad[partyMenuControl]==XINPUT_GAMEPAD_Y&&controls.pad[shopModeControl]==XINPUT_GAMEPAD_X&&
          controls.pad[pauseControl]==XINPUT_GAMEPAD_START&&controls.pad[minimapControl]==XINPUT_GAMEPAD_BACK,
          "Incorrect console buttons");
    check(controls.bind(dashControl,'D',false)&&controls.logicalKey(VK_SHIFT)==VK_BACK&&
          controls.bind(dashControl,VK_SHIFT,false)&&controls.sharedCancelKey(VK_SHIFT),
          "Cancel and Dash cannot be split and combined");
    check(!controls.bind(dashControl,XINPUT_GAMEPAD_START,true)&&!controls.bind(dashControl,XINPUT_GAMEPAD_BACK,true),
          "Dash can conflict with a display or pause shortcut");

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
    std::filesystem::remove(controls.file);
}
}
int main(int argc,char** argv){
    try{
        check(argc==2,"Expected test build directory");
        testChords(DesktopControls{});
        testConsoleDefaults();
        testFiles(argv[1]);
        std::cout<<"Desktop shortcut, chord and migration contracts passed\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
