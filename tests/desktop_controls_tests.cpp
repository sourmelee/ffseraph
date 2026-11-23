#include "preview_controls.h"
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
using namespace seraph;
namespace fs=std::filesystem;
void require(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    DesktopControls controls;
    require(controlCount==25,"Function-key inventory must cover all F1-F12");
    require(controls.keys[14]==VK_F1&&controls.keys[24]==VK_F12,"Default hotkey inventory changed");
    controls.bind(14,'K',false);
    require(controls.logicalKey('K')==VK_F1,"F1 graphics toggle not remapped");
    controls.bind(14,XINPUT_GAMEPAD_LEFT_SHOULDER|XINPUT_GAMEPAD_RIGHT_SHOULDER,true);
    require(controls.pad[14]==(XINPUT_GAMEPAD_LEFT_SHOULDER|XINPUT_GAMEPAD_RIGHT_SHOULDER),"Pad chord lost");
    require(controls.pad[7]==XINPUT_GAMEPAD_LEFT_SHOULDER&&
            controls.pad[8]==XINPUT_GAMEPAD_RIGHT_SHOULDER,"Chord changed gameplay bindings");
    const auto folder=fs::temp_directory_path()/"ffseraph-desktop-controls-contract";
    fs::create_directories(folder);
    controls.file=folder/"controls.cfg";
    require(controls.save(),"Cannot write remapped control configuration");
    DesktopControls saved;saved.file=controls.file;
    require(saved.load()&&saved.keys==controls.keys&&saved.pad==controls.pad,
            "Cannot roundtrip hotkey / chord control config");
    std::ofstream old(folder/"legacy.cfg");
    old<<"FFSERAPH_CONTROLS_1 1\n";
    DesktopControls defaults;
    for(int i=0;i<legacyControlCount;++i)old<<defaults.keys[i]<<' '<<defaults.pad[i]<<'\n';
    old.close();
    DesktopControls migrated;migrated.file=folder/"legacy.cfg";
    require(migrated.load(),"Legacy v1 controls file no longer readable");
    require(migrated.keys[14]==VK_F1&&migrated.pad[14]==0,"Legacy config did not add function defaults");
    fs::remove_all(folder);
    return 0;
}
