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
inline constexpr unsigned leftTrigger=0x0400U,rightTrigger=0x0800U;
inline constexpr std::array controlActions{
    ControlAction{L"Up",VK_UP,0,XINPUT_GAMEPAD_DPAD_UP},ControlAction{L"Down",VK_DOWN,0,XINPUT_GAMEPAD_DPAD_DOWN},
    ControlAction{L"Left",VK_LEFT,0,XINPUT_GAMEPAD_DPAD_LEFT},ControlAction{L"Right",VK_RIGHT,0,XINPUT_GAMEPAD_DPAD_RIGHT},
    ControlAction{L"Confirm / interact",VK_RETURN,VK_SPACE,XINPUT_GAMEPAD_A},
    ControlAction{L"Cancel",VK_BACK,VK_BACK,XINPUT_GAMEPAD_B},ControlAction{L"Party menu / back",VK_ESCAPE,0,XINPUT_GAMEPAD_Y},
    ControlAction{L"Previous member",'Q',0,XINPUT_GAMEPAD_LEFT_SHOULDER},ControlAction{L"Next member",'E',0,XINPUT_GAMEPAD_RIGHT_SHOULDER},
    ControlAction{L"Sort",'S',0,0},ControlAction{L"Map / context",'M',0,XINPUT_GAMEPAD_X},
    ControlAction{L"Optimize equipment",'O',0,XINPUT_GAMEPAD_LEFT_THUMB},
    ControlAction{L"Remove equipment",'R',0,XINPUT_GAMEPAD_RIGHT_THUMB},
    ControlAction{L"Restore default name",VK_F2,0,0},
    ControlAction{L"Field dash (hold)",VK_SHIFT,0,XINPUT_GAMEPAD_B},
    ControlAction{L"Pause gameplay",'P',0,XINPUT_GAMEPAD_START},
    ControlAction{L"Toggle minimap",VK_TAB,0,XINPUT_GAMEPAD_BACK},
    ControlAction{L"Switch artwork",VK_F1,0,leftTrigger|rightTrigger},
    ControlAction{L"Audio options",VK_F3,0,0},
    ControlAction{L"Debug tools",VK_F4,0,0},
    ControlAction{L"Save replay state",VK_F5,0,0},
    ControlAction{L"Load replay state",VK_F6,0,0},
    ControlAction{L"Aspect ratio",VK_F7,0,0},
    ControlAction{L"Expanded map",VK_F8,0,0},
    ControlAction{L"Debug panels",VK_F9,0,0},
    ControlAction{L"Pause menu",VK_F10,0,0},
    ControlAction{L"Fullscreen",VK_F11,0,0},
    ControlAction{L"Screenshot",VK_F12,0,0}
};
inline constexpr int controlCount=int(controlActions.size());
inline constexpr int dashControl=14,gameplayControlCount=dashControl+3;
inline constexpr int confirmControl=4,cancelControl=5,partyMenuControl=6,previousMemberControl=7,nextMemberControl=8,sortControl=9,shopModeControl=10,restoreNameControl=13;
inline constexpr int upControl=0,downControl=1,leftControl=2,rightControl=3,optimizeControl=11,removeEquipmentControl=12;
inline constexpr int pauseControl=dashControl+1,minimapControl=dashControl+2;
// Parenthesised std::min/std::max: windows.h defines min/max macros.
inline bool sharesSecondaryMenuButton(int a,int b){return (std::min)(a,b)==sortControl&&(std::max)(a,b)==shopModeControl;}
inline constexpr std::array<const char*,controlCount> controlIds{
    "up","down","left","right","confirm","cancel","party_menu","previous_member","next_member",
    "sort","context","optimize","remove_equipment","restore_name","field_dash",
    "gameplay_pause","minimap","artwork","audio","debug","save_state","load_state","aspect","expanded","panels","pause","fullscreen","screenshot"};
inline constexpr unsigned supportedPadButtons=0xffffU;
inline bool onePadButton(unsigned code){return code&&!(code&(code-1));}
inline bool twoPadButtons(unsigned code){return code&&onePadButton(code&(code-1));}
inline bool bindableControlKey(unsigned key) {
    return (key>='0'&&key<='9')||(key>='A'&&key<='Z'&&key!='B'&&key!='N')||
        (key>=VK_LEFT&&key<=VK_DOWN)||key==VK_ESCAPE||key==VK_RETURN||key==VK_SPACE||
        key==VK_BACK||key==VK_TAB||(key>=VK_F1&&key<=VK_F12)||key==VK_INSERT||key==VK_DELETE||key==VK_SHIFT;
}
struct DesktopControls {
    std::array<unsigned,controlCount> keys{},pad{};
    std::filesystem::path file;
    bool controller=true,migrated=false;
    DesktopControls(){reset();}
    void reset(){
        for(int i=0;i<controlCount;++i){keys[i]=controlActions[i].key;pad[i]=controlActions[i].pad;}
        keys[cancelControl]=VK_SHIFT;
        controller=true;migrated=false;
    }
    bool sharedCancelKey(unsigned physical)const {return physical==keys[cancelControl]&&physical==keys[dashControl];}
    unsigned logicalKey(unsigned physical)const {
        if(sharedCancelKey(physical))return VK_SHIFT;
        const auto found=std::find(keys.begin(),keys.end(),physical);
        if(found!=keys.end())return controlActions[found-keys.begin()].key;
        for(int i=0;i<controlCount;++i)
            if(physical&&physical==controlActions[i].alternate&&
                (keys[i]==controlActions[i].key||(i==cancelControl&&keys[i]==VK_SHIFT)))
                return controlActions[i].key;
        for(const auto& action:controlActions)if(physical==action.key||physical==action.alternate)return 0;
        return physical;
    }
    static bool validDashPad(const std::array<unsigned,controlCount>& bindings) {
        // Dash can share a menu-only button. Field controls retain exclusive
        // ownership so that dashing cannot also interact, move or open a menu.
        for(int i=0;i<gameplayControlCount;++i)if(i!=dashControl&&bindings[i]==bindings[dashControl]) {
            const auto key=controlActions[i].key;
            if(key!=VK_BACK&&key!='Q'&&key!='E'&&key!='S'&&key!='O'&&key!='R')return false;
        }
        return true;
    }
    static bool validPad(unsigned code,int action) {
        return !(code&~supportedPadButtons)&&(action<gameplayControlCount?onePadButton(code)||(!code&&(action==sortControl||action==restoreNameControl)):!code||twoPadButtons(code));
    }
    static bool validBindings(const std::array<unsigned,controlCount>& keys,const std::array<unsigned,controlCount>& pad) {
        for(int i=0;i<controlCount;++i) {
            if(!bindableControlKey(keys[i])||!validPad(pad[i],i))return false;
            for(int other=0;other<i;++other)
                if(keys[i]==keys[other]&&!(i==dashControl&&other==cancelControl))return false;
            if(pad[i]&&i!=dashControl)for(int other=0;other<i;++other)
                if(pad[other]==pad[i]&&!sharesSecondaryMenuButton(i,other))return false;
        }
        return validDashPad(pad);
    }
    bool bind(int action,unsigned code,bool gamepad) {
        if(action<0||action>=controlCount||(gamepad?!validPad(code,action):!bindableControlKey(code)))return false;
        auto bindings=gamepad?pad:keys;
        if((gamepad&&(action==dashControl||!code))||
            (!gamepad&&((action==cancelControl&&code==keys[dashControl])||(action==dashControl&&code==keys[cancelControl]))))
            bindings.at(action)=code;
        else {
            const auto begin=bindings.begin()+(gamepad&&action>=gameplayControlCount?gameplayControlCount:0);
            const auto end=bindings.begin()+(gamepad&&action<gameplayControlCount?gameplayControlCount:controlCount);
            auto found=std::find(begin,end,code);
            if(gamepad&&found==bindings.begin()+dashControl)found=std::find(found+1,end,code);
            if(found!=end&&!(gamepad&&sharesSecondaryMenuButton(action,int(found-bindings.begin()))))std::swap(*found,bindings.at(action));
            else bindings.at(action)=code;
        }
        if(!validBindings(gamepad?keys:bindings,gamepad?bindings:pad))return false;
        (gamepad?pad:keys)=bindings;return true;
    }
    bool load() {
        if(file.empty()||!std::filesystem::exists(file))return true;
        std::ifstream in(file);std::string tag;int enabled=0;
        DesktopControls defaults;
        auto nextKeys=defaults.keys,nextPad=defaults.pad;
        if(!(in>>tag>>enabled)||(enabled!=0&&enabled!=1))return false;
        if(tag=="FFSERAPH_CONTROLS_1"||tag=="FFSERAPH_CONTROLS_2"||
            tag=="FFSERAPH_CONTROLS_3"||tag=="FFSERAPH_CONTROLS_4") {
            // The console layout resets older bindings once, while retaining controller enablement.
            reset();controller=enabled!=0;migrated=true;return true;
        }
        if(tag!="FFSERAPH_CONTROLS_5")return false;
        std::array<bool,controlCount> seen{};
        for(int row=0;row<controlCount;++row){
            std::string id;if(!(in>>id))return false;
            const auto index=std::find(controlIds.begin(),controlIds.end(),id)-controlIds.begin();
            if(index==controlCount||seen[index]||!(in>>nextKeys[index]>>nextPad[index]))return false;
            seen[index]=true;
        }
        if((in>>tag)||!validBindings(nextKeys,nextPad))return false;
        keys=nextKeys;pad=nextPad;controller=enabled!=0;migrated=false;return true;
    }
    bool save()const {
        if(file.empty())return true;
        auto temp=file;temp+=L".tmp";
        std::ofstream out(temp,std::ios::trunc);out<<"FFSERAPH_CONTROLS_5 "<<controller<<'\n';
        for(int i=0;i<controlCount;++i)out<<controlIds[i]<<' '<<keys[i]<<' '<<pad[i]<<'\n';
        out.close();
        return out&&MoveFileExW(temp.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
    }
};
struct ControllerSample {
    unsigned held=0,pressed=0;
    std::array<bool,controlCount> shortcuts{};
};
class ControllerChords {
public:
    ControllerSample sample(unsigned buttons,const DesktopControls& controls) {
        ControllerSample result;
        // Deliver a short standalone tap when it was released inside the
        // chord window. A consumed chord never leaks its constituent taps.
        unsigned gameplayButtons=0;
        for(int i=0;i<gameplayControlCount;++i)gameplayButtons|=controls.pad[i];
        const auto taps=raw_&~buttons&~standalone_&~consumed_&gameplayButtons;
        standalone_&=buttons;
        consumed_&=buttons;
        unsigned chordButtons=0;
        for(int action=gameplayControlCount;action<controlCount;++action){
            const auto mask=controls.pad[action];
            chordButtons|=mask;
            if(mask&&(buttons&mask)==mask&&(raw_&mask)!=mask&&!((standalone_|consumed_)&mask)){
                result.shortcuts[action]=true;consumed_|=mask;
            }
        }
        for(unsigned i=0;i<age_.size();++i){
            const unsigned bit=1U<<i;
            if(!(buttons&gameplayButtons&bit)||(consumed_&bit)){age_[i]=0;continue;}
            if(!(standalone_&bit)&&(!(chordButtons&bit)||++age_[i]>=3))standalone_|=bit;
        }
        result.held=standalone_|taps;result.pressed=result.held&~held_;
        held_=result.held;raw_=buttons;
        return result;
    }
private:
    unsigned raw_=0,held_=0,standalone_=0,consumed_=0;
    std::array<unsigned,16> age_{};
};
inline unsigned controllerButtonMask(const XINPUT_GAMEPAD& pad){
    unsigned buttons=pad.wButtons;
    if(pad.sThumbLX<-XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE)buttons|=XINPUT_GAMEPAD_DPAD_LEFT;
    if(pad.sThumbLX> XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE)buttons|=XINPUT_GAMEPAD_DPAD_RIGHT;
    if(pad.sThumbLY<-XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE)buttons|=XINPUT_GAMEPAD_DPAD_DOWN;
    if(pad.sThumbLY> XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE)buttons|=XINPUT_GAMEPAD_DPAD_UP;
    if(pad.bLeftTrigger>XINPUT_GAMEPAD_TRIGGER_THRESHOLD)buttons|=leftTrigger;
    if(pad.bRightTrigger>XINPUT_GAMEPAD_TRIGGER_THRESHOLD)buttons|=rightTrigger;
    return buttons;
}

inline unsigned controllerButtons(){
    // Windows includes XInput 9.1.0. Launchers also work if the DLL or pad is absent.
    using ReadState=DWORD(WINAPI*)(DWORD,XINPUT_STATE*);
    static const auto module=LoadLibraryW(L"xinput9_1_0.dll");
    static const auto read=module?reinterpret_cast<ReadState>(GetProcAddress(module,"XInputGetState")):nullptr;
    XINPUT_STATE s{};
    if(!read||read(0,&s)!=ERROR_SUCCESS)return 0;
    return controllerButtonMask(s.Gamepad);
}
}
