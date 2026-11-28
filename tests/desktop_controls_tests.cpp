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
void testFiles(const std::filesystem::path& directory) {
    DesktopControls defaults,controls;
    const auto prefix="desktop-controls-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    controls.file=directory/(prefix+".cfg");
    {
        std::ofstream draft(controls.file);draft<<"FFSERAPH_CONTROLS_2 1\n";
        for(int i=0;i<controlCount;++i)if(i!=dashControl){
            const bool artwork=i==gameplayControlCount;
            draft<<(artwork?'K':defaults.keys[i])<<' '<<(artwork?left|right:defaults.pad[i])<<'\n';
        }
    }
    check(controls.load()&&controls.logicalKey('K')==VK_F1&&controls.pad[gameplayControlCount]==(left|right)&&
          controls.keys[dashControl]==VK_SHIFT&&controls.pad[dashControl]==left,"Archived shortcut format lost settings");
    {
        std::ofstream current(controls.file);current<<"FFSERAPH_CONTROLS_2 0\n";
        for(int i=0;i<gameplayControlCount;++i)current<<(i==dashControl?'D':defaults.keys[i])<<' '<<defaults.pad[i]<<'\n';
    }
    check(controls.load()&&!controls.controller&&controls.logicalKey('D')==VK_SHIFT&&
          controls.logicalKey(VK_F1)==VK_F1,"Current Dash format failed to migrate");
    check(controls.bind(gameplayControlCount,'K',false)&&controls.bind(gameplayControlCount,left|right,true)&&
          controls.save(),"Could not save named shortcuts");
    DesktopControls loaded;loaded.file=controls.file;
    check(loaded.load()&&loaded.keys==controls.keys&&loaded.pad==controls.pad&&
          loaded.controller==controls.controller,"Named controls did not round trip");
    std::filesystem::remove(controls.file);
}
}
int main(int argc,char** argv){
    try{
        check(argc==2,"Expected test build directory");
        testChords(DesktopControls{});
        testFiles(argv[1]);
        std::cout<<"Desktop shortcut, chord and migration contracts passed\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
