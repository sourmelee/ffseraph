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
// The first 14 actions preserve the exact ordering of FFSERAPH_CONTROLS_1.
// Function-key host actions are independent of the gameplay input journal.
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
    ControlAction{L"Toggle Android / Mobile graphics",VK_F1,0,0},
    ControlAction{L"Audio settings",VK_F3,0,0},
    ControlAction{L"Debug tools",VK_F4,0,0},
    ControlAction{L"Replay save states",VK_F5,0,0},
    ControlAction{L"Replay load states",VK_F6,0,0},
    ControlAction{L"Aspect ratio",VK_F7,0,0},
    ControlAction{L"Expanded field",VK_F8,0,0},
    ControlAction{L"Debug panels",VK_F9,0,0},
    ControlAction{L"Pause menu",VK_F10,0,0},
    ControlAction{L"Fullscreen",VK_F11,0,0},
    ControlAction{L"Screenshot",VK_F12,0,0}
};
inline constexpr int legacyControlCount=14;
inline constexpr int controlCount=int(controlActions.size());
inline constexpr unsigned supportedPadButtons=
    XINPUT_GAMEPAD_DPAD_UP|XINPUT_GAMEPAD_DPAD_DOWN|XINPUT_GAMEPAD_DPAD_LEFT|XINPUT_GAMEPAD_DPAD_RIGHT|
    XINPUT_GAMEPAD_START|XINPUT_GAMEPAD_BACK|XINPUT_GAMEPAD_LEFT_THUMB|XINPUT_GAMEPAD_RIGHT_THUMB|
    XINPUT_GAMEPAD_LEFT_SHOULDER|XINPUT_GAMEPAD_RIGHT_SHOULDER|
    XINPUT_GAMEPAD_A|XINPUT_GAMEPAD_B|XINPUT_GAMEPAD_X|XINPUT_GAMEPAD_Y;
inline bool bindableControlKey(unsigned key) {
    return (key>='0'&&key<='9')||(key>='A'&&key<='Z'&&key!='B'&&key!='M'&&key!='N'&&key!='P')||
        (key>=VK_LEFT&&key<=VK_DOWN)||key==VK_ESCAPE||key==VK_RETURN||key==VK_SPACE||
        key==VK_BACK||key==VK_TAB||(key>=VK_F1&&key<=VK_F12)||
        key==VK_INSERT||key==VK_DELETE;
}
inline bool validControllerMask(unsigned mask,int action) {
    if(mask & ~supportedPadButtons)return false;
    const auto bits=[](unsigned value){int n=0;while(value){n+=int(value&1U);value>>=1;}return n;};
    return (mask!=0 || action>=legacyControlCount) &&
        bits(mask)<=(action>=legacyControlCount?2:1);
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
    void bind(int action,unsigned code,bool gamepad) {
        auto& bindings=gamepad?pad:keys;
        if(action<0||action>=controlCount)return;
        if(gamepad&&!validControllerMask(code,action))return;
        if(!gamepad&&!bindableControlKey(code))return;
        if(code!=0) {
            const auto found=std::find(bindings.begin(),bindings.end(),code);
            if(found!=bindings.end()&&found!=bindings.begin()+action) {
                // Host shortcuts may be unbound. Swapping with an old single
                // button gameplay binding would otherwise produce a chord in
                // the gameplay slot; unbind that shortcut instead.
                if(gamepad && int(found-bindings.begin())<legacyControlCount &&
                   int(action)>=legacyControlCount &&
                   !validControllerMask(bindings[action],int(found-bindings.begin()))) {
                    // Do not silently remove a gameplay button to assign a
                    // shortcut; use an available two-button chord instead.
                    return;
                }
                std::swap(*found,bindings.at(action));
            }
        }
        bindings.at(action)=code;
    }
    bool load() {
        if(file.empty()||!std::filesystem::exists(file))return true;
        std::ifstream in(file);std::string tag;int enabled=0;
        if(!(in>>tag>>enabled)||(tag!="FFSERAPH_CONTROLS_1"&&tag!="FFSERAPH_CONTROLS_2")||
           (enabled!=0&&enabled!=1))return false;
        auto nextKeys=keys,nextPad=pad;
        const int count=tag=="FFSERAPH_CONTROLS_1"?legacyControlCount:controlCount;
        for(int i=0;i<count;++i) {
            if(!(in>>nextKeys[i]>>nextPad[i])||!bindableControlKey(nextKeys[i])||
                !validControllerMask(nextPad[i],i))return false;
            if(std::count(nextKeys.begin(),nextKeys.begin()+i+1,nextKeys[i])!=1||
               (nextPad[i] && std::count(nextPad.begin(),nextPad.begin()+i+1,nextPad[i])!=1))return false;
        }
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