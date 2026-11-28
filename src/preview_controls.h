#pragma once
#include <windows.h>
#include <Xinput.h>
#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <string>

namespace seraph {
struct ControlAction {
    const wchar_t* label;
    unsigned key,alternate,pad;
};
inline constexpr std::array controlActions{
    ControlAction{L"Up",VK_UP,0,XINPUT_GAMEPAD_DPAD_UP},ControlAction{L"Down",VK_DOWN,0,XINPUT_GAMEPAD_DPAD_DOWN},
    ControlAction{L"Left",VK_LEFT,0,XINPUT_GAMEPAD_DPAD_LEFT},ControlAction{L"Right",VK_RIGHT,0,XINPUT_GAMEPAD_DPAD_RIGHT},
    ControlAction{L"Confirm / interact",VK_RETURN,VK_SPACE,XINPUT_GAMEPAD_A},
    ControlAction{L"Cancel",VK_BACK,0,XINPUT_GAMEPAD_B},ControlAction{L"Party menu / back",VK_ESCAPE,0,XINPUT_GAMEPAD_START},
    ControlAction{L"Previous member",'Q',0,XINPUT_GAMEPAD_LEFT_SHOULDER},ControlAction{L"Next member",'E',0,XINPUT_GAMEPAD_RIGHT_SHOULDER},
    ControlAction{L"Sort",'S',0,XINPUT_GAMEPAD_Y},ControlAction{L"Buy / sell",VK_TAB,0,XINPUT_GAMEPAD_X},
    ControlAction{L"Optimize equipment",'O',0,XINPUT_GAMEPAD_LEFT_THUMB},
    ControlAction{L"Remove equipment",'R',0,XINPUT_GAMEPAD_RIGHT_THUMB},
    ControlAction{L"Restore default name",VK_F2,0,XINPUT_GAMEPAD_BACK},
    ControlAction{L"Field dash (hold)",VK_SHIFT,0,XINPUT_GAMEPAD_LEFT_SHOULDER}
};
inline constexpr int controlCount=int(controlActions.size());
inline constexpr int dashControl=controlCount-1;
inline bool bindableControlKey(unsigned key) {
    // Gameplay owns these physical keys. Display, audio and debug shortcuts stay separate.
    return (key>='0'&&key<='9')||(key>='A'&&key<='Z'&&key!='B'&&key!='M'&&key!='N'&&key!='P')||
        (key>=VK_LEFT&&key<=VK_DOWN)||key==VK_ESCAPE||key==VK_RETURN||key==VK_SPACE||
        key==VK_BACK||key==VK_TAB||key==VK_F2||key==VK_INSERT||key==VK_DELETE||key==VK_SHIFT;
}
struct DesktopControls {
    std::array<unsigned,controlCount> keys{},pad{};
    std::filesystem::path file;
    bool controller=true;
    DesktopControls(){reset();}
    void reset(){
        for(int i=0;i<controlCount;++i){keys[i]=controlActions[i].key;pad[i]=controlActions[i].pad;}
        controller=true;
    }
    unsigned logicalKey(unsigned physical)const {
        const auto found=std::find(keys.begin(),keys.end(),physical);
        if(found!=keys.end())return controlActions[found-keys.begin()].key;
        for(int i=0;i<controlCount;++i)
            if((keys[i]==controlActions[i].key&&physical==controlActions[i].alternate)&&physical)
                return controlActions[i].key;
        for(const auto& action:controlActions)if(physical==action.key||physical==action.alternate)return 0;
        return physical;
    }
    static bool validDashPad(const std::array<unsigned,controlCount>& bindings) {
        // Dash can share a menu-only button. Field controls retain exclusive
        // ownership so that dashing cannot also interact, move or open a menu.
        for(int i=0;i<dashControl;++i)if(bindings[i]==bindings[dashControl]) {
            const auto key=controlActions[i].key;
            return key=='Q'||key=='E'||key=='S'||key=='O'||key=='R';
        }
        return true;
    }
    bool bind(int action,unsigned code,bool gamepad) {
        auto bindings=gamepad?pad:keys;
        if(gamepad&&action==dashControl)bindings.at(action)=code;
        else {
            const auto end=bindings.begin()+(gamepad?dashControl:controlCount);
            const auto found=std::find(bindings.begin(),end,code);
            if(found!=end)std::swap(*found,bindings.at(action));
            else bindings.at(action)=code;
        }
        if(gamepad&&!validDashPad(bindings))return false;
        (gamepad?pad:keys)=bindings;return true;
    }
    bool load() {
        if(file.empty()||!std::filesystem::exists(file))return true;
        std::ifstream in(file);std::string tag;int enabled=0;
        std::array<unsigned,controlCount> nextKeys{},nextPad{};
        if(!(in>>tag>>enabled)||(enabled!=0&&enabled!=1))return false;
        const bool legacy=tag=="FFSERAPH_CONTROLS_1";
        if(!legacy&&tag!="FFSERAPH_CONTROLS_2")return false;
        for(int i=0;i<(legacy?dashControl:controlCount);++i) {
            if(!(in>>nextKeys[i]>>nextPad[i])||!bindableControlKey(nextKeys[i]))return false;
            const auto supported=std::any_of(controlActions.begin(),controlActions.end(),
                [&](const ControlAction& entry){return entry.pad==nextPad[i];});
            if(!supported||std::count(nextKeys.begin(),nextKeys.end(),nextKeys[i])!=1||
                (i<dashControl&&std::count(nextPad.begin(),nextPad.begin()+dashControl,nextPad[i])!=1))return false;
        }
        if(legacy) {
            nextKeys[dashControl]=controlActions[dashControl].key;
            nextPad[dashControl]=controlActions[dashControl].pad;
            if(!validDashPad(nextPad)) {
                const auto previous=std::find_if(controlActions.begin(),controlActions.end(),
                    [](const ControlAction& action){return action.key=='Q';});
                nextPad[dashControl]=nextPad[previous-controlActions.begin()];
            }
        }
        if(!validDashPad(nextPad)||std::count(nextKeys.begin(),nextKeys.end(),nextKeys[dashControl])!=1)return false;
        if(in>>tag)return false;
        keys=nextKeys;pad=nextPad;controller=enabled!=0;return true;
    }
    bool save()const {
        if(file.empty())return true;
        auto temp=file;temp+=L".tmp";
        std::ofstream out(temp,std::ios::trunc);out<<"FFSERAPH_CONTROLS_2 "<<controller<<'\n';
        for(int i=0;i<controlCount;++i)out<<keys[i]<<' '<<pad[i]<<'\n';
        out.close();
        return out&&MoveFileExW(temp.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
    }
};
inline unsigned controllerButtons(){
    // Windows includes XInput 9.1.0. Launchers also work if the DLL or pad is absent.
    using ReadState=DWORD(WINAPI*)(DWORD,XINPUT_STATE*);
    static const auto module=LoadLibraryW(L"xinput9_1_0.dll");
    static const auto read=module?reinterpret_cast<ReadState>(GetProcAddress(module,"XInputGetState")):nullptr;
    XINPUT_STATE s{};
    if(!read||read(0,&s)!=ERROR_SUCCESS)return 0;
    unsigned buttons=s.Gamepad.wButtons;
    if(s.Gamepad.sThumbLX<-XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE)buttons|=XINPUT_GAMEPAD_DPAD_LEFT;
    if(s.Gamepad.sThumbLX> XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE)buttons|=XINPUT_GAMEPAD_DPAD_RIGHT;
    if(s.Gamepad.sThumbLY<-XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE)buttons|=XINPUT_GAMEPAD_DPAD_DOWN;
    if(s.Gamepad.sThumbLY> XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE)buttons|=XINPUT_GAMEPAD_DPAD_UP;
    return buttons;
}
}
