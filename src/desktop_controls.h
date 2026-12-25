#pragma once
#include "desktop_preferences.h"
#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <string>

namespace seraph {
namespace desktop {
// These persisted codes retain the existing Windows controls.cfg layout.
inline constexpr unsigned keyBack=8;
inline constexpr unsigned keyTab=9;
inline constexpr unsigned keyReturn=13;
inline constexpr unsigned keyShift=16;
inline constexpr unsigned keyEscape=27;
inline constexpr unsigned keySpace=32;
inline constexpr unsigned keyLeft=37;
inline constexpr unsigned keyUp=38;
inline constexpr unsigned keyRight=39;
inline constexpr unsigned keyDown=40;
inline constexpr unsigned keyInsert=45;
inline constexpr unsigned keyDelete=46;
inline constexpr unsigned keyF1=112;
inline constexpr unsigned keyF2=113;
inline constexpr unsigned keyF3=114;
inline constexpr unsigned keyF4=115;
inline constexpr unsigned keyF5=116;
inline constexpr unsigned keyF6=117;
inline constexpr unsigned keyF7=118;
inline constexpr unsigned keyF8=119;
inline constexpr unsigned keyF9=120;
inline constexpr unsigned keyF10=121;
inline constexpr unsigned keyF11=122;
inline constexpr unsigned keyF12=123;
inline constexpr unsigned padDpadUp=1;
inline constexpr unsigned padDpadDown=2;
inline constexpr unsigned padDpadLeft=4;
inline constexpr unsigned padDpadRight=8;
inline constexpr unsigned padStart=16;
inline constexpr unsigned padBack=32;
inline constexpr unsigned padLeftThumb=64;
inline constexpr unsigned padRightThumb=128;
inline constexpr unsigned padLeftShoulder=256;
inline constexpr unsigned padRightShoulder=512;
inline constexpr unsigned padA=4096;
inline constexpr unsigned padB=8192;
inline constexpr unsigned padX=16384;
inline constexpr unsigned padY=32768;

inline std::string padButtonName(unsigned buttons) {
#if defined(__PS4__)
    constexpr const char* names[]{"D-pad Up","D-pad Down","D-pad Left","D-pad Right","OPTIONS","Touch pad","L3","R3",
        "L1","R1","L2","R2","×","○","□","△"};
#elif defined(__PS3__)
    constexpr const char* names[]{"D-pad Up","D-pad Down","D-pad Left","D-pad Right","START","SELECT","L3","R3",
        "L1","R1","L2","R2","×","○","□","△"};
#elif defined(__XSDK__)
    constexpr const char* names[]{"D-pad Up","D-pad Down","D-pad Left","D-pad Right","START","BACK","L stick","R stick",
        "LB","RB","LT","RT","A","B","X","Y"};
#elif defined(__SWITCH__) || defined(__WIIU__)
    constexpr const char* names[]{"D-pad Up","D-pad Down","D-pad Left","D-pad Right","+","-","L stick","R stick",
        "L","R","ZL","ZR","A","B","X","Y"};
#elif defined(__3DS__)
    constexpr const char* names[]{"D-pad Up","D-pad Down","D-pad Left","D-pad Right","START","SELECT","L3","R3",
        "L","R","ZL","ZR","A","B","X","Y"};
#elif defined(__vita__)
    constexpr const char* names[]{"D-pad Up","D-pad Down","D-pad Left","D-pad Right","START","SELECT","L3","R3",
        "L","R","L2","R2","×","○","□","△"};
#else
    constexpr const char* names[]{"D-pad Up","D-pad Down","D-pad Left","D-pad Right","Start","Select","L3","R3",
        "LB","RB","LT","RT","A","B","X","Y"};
#endif
    std::string name;
    for(unsigned i=0;i<16;++i)if(buttons&(1U<<i)){
        if(!name.empty())name+=" + ";
        name+=names[i];
    }
    return name;
}
}

struct ControlAction {
    const wchar_t* label;
    unsigned key,alternate,pad;
};
inline constexpr unsigned leftTrigger=0x0400U,rightTrigger=0x0800U;
// The party menu is the top face button and the map the left one on every
// controller: X and Y on Nintendo layouts, Y/Triangle and X/Square elsewhere.
#if defined(__SWITCH__) || defined(__3DS__) || defined(__WIIU__)
inline constexpr unsigned padMenuDefault=desktop::padX,padMapDefault=desktop::padY;
#else
inline constexpr unsigned padMenuDefault=desktop::padY,padMapDefault=desktop::padX;
#endif
inline constexpr std::array controlActions{
    ControlAction{L"Up",desktop::keyUp,0,desktop::padDpadUp},ControlAction{L"Down",desktop::keyDown,0,desktop::padDpadDown},
    ControlAction{L"Left",desktop::keyLeft,0,desktop::padDpadLeft},ControlAction{L"Right",desktop::keyRight,0,desktop::padDpadRight},
    ControlAction{L"Confirm / interact",desktop::keyReturn,desktop::keySpace,desktop::padA},
    ControlAction{L"Cancel",desktop::keyBack,desktop::keyBack,desktop::padB},ControlAction{L"Party menu / back",desktop::keyEscape,0,padMenuDefault},
    ControlAction{L"Previous member",'Q',0,desktop::padLeftShoulder},ControlAction{L"Next member",'E',0,desktop::padRightShoulder},
    ControlAction{L"Sort",'S',0,0},ControlAction{L"Map / context",'M',0,padMapDefault},
    ControlAction{L"Optimize equipment",'O',0,desktop::padLeftThumb},
    ControlAction{L"Remove equipment",'R',0,desktop::padRightThumb},
    ControlAction{L"Restore default name",desktop::keyF2,0,0},
    ControlAction{L"Field dash (hold)",desktop::keyShift,0,desktop::padB},
    ControlAction{L"Pause gameplay",'P',0,desktop::padStart},
    ControlAction{L"Toggle minimap",desktop::keyTab,0,desktop::padBack},
    ControlAction{L"Mobile assets",desktop::keyF1,0,leftTrigger|rightTrigger},
    ControlAction{L"Audio options",desktop::keyF3,0,0},
    ControlAction{L"Debug tools",desktop::keyF4,0,0},
    ControlAction{L"Save replay state",desktop::keyF5,0,0},
    ControlAction{L"Load replay state",desktop::keyF6,0,0},
    ControlAction{L"Aspect ratio",desktop::keyF7,0,0},
    ControlAction{L"Expanded map",desktop::keyF8,0,0},
    ControlAction{L"Debug panels",desktop::keyF9,0,0},
    ControlAction{L"Pause menu",desktop::keyF10,0,0},
    ControlAction{L"Fullscreen",desktop::keyF11,0,0},
    ControlAction{L"Screenshot",desktop::keyF12,0,0},
    ControlAction{L"Game speed (1x / 2x / 4x)",'G',0,0},
    ControlAction{L"Fast-forward seen scene",'F',0,0}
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
    "gameplay_pause","minimap","artwork","audio","debug","save_state","load_state","aspect","expanded","panels","pause","fullscreen","screenshot",
    "game_speed","fast_forward"};
// Controls added after FFSERAPH_CONTROLS_6 files existed; such files load with
// these at their default key, or the first free letter if a player took it.
inline constexpr int gameSpeedControl=28,fastForwardControl=29,firstAddedControl=gameSpeedControl;
inline constexpr unsigned supportedPadButtons=0xffffU;
inline constexpr int controllerStickDeadZone=7849,controllerTriggerPress=31;
inline bool onePadButton(unsigned code){return code&&!(code&(code-1));}
inline bool twoPadButtons(unsigned code){return code&&onePadButton(code&(code-1));}
inline bool bindableControlKey(unsigned key) {
    return (key>='0'&&key<='9')||(key>='A'&&key<='Z'&&key!='B'&&key!='N')||
        (key>=desktop::keyLeft&&key<=desktop::keyDown)||key==desktop::keyEscape||key==desktop::keyReturn||key==desktop::keySpace||
        key==desktop::keyBack||key==desktop::keyTab||(key>=desktop::keyF1&&key<=desktop::keyF12)||key==desktop::keyInsert||key==desktop::keyDelete||key==desktop::keyShift;
}
struct DesktopControls {
    std::array<unsigned,controlCount> keys{},pad{};
    std::filesystem::path file;
    bool controller=true,migrated=false;
    DesktopControls(){reset();}
    void reset(){
        for(int i=0;i<controlCount;++i){keys[i]=controlActions[i].key;pad[i]=controlActions[i].pad;}
        keys[cancelControl]=desktop::keyShift;
        controller=true;migrated=false;
    }
    bool sharedCancelKey(unsigned physical)const {return physical==keys[cancelControl]&&physical==keys[dashControl];}
    unsigned logicalKey(unsigned physical)const {
        if(sharedCancelKey(physical))return desktop::keyShift;
        const auto found=std::find(keys.begin(),keys.end(),physical);
        if(found!=keys.end())return controlActions[found-keys.begin()].key;
        for(int i=0;i<controlCount;++i)
            if(physical&&physical==controlActions[i].alternate&&
                (keys[i]==controlActions[i].key||(i==cancelControl&&keys[i]==desktop::keyShift)))
                return controlActions[i].key;
        for(const auto& action:controlActions)if(physical==action.key||physical==action.alternate)return 0;
        return physical;
    }
    static bool validDashPad(const std::array<unsigned,controlCount>& bindings) {
        // Dash can share a menu-only button. Field controls retain exclusive
        // ownership so that dashing cannot also interact, move or open a menu.
        for(int i=0;i<gameplayControlCount;++i)if(i!=dashControl&&bindings[i]==bindings[dashControl]) {
            const auto key=controlActions[i].key;
            if(key!=desktop::keyBack&&key!='Q'&&key!='E'&&key!='S'&&key!='O'&&key!='R')return false;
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
        const bool swapFaces=tag=="FFSERAPH_CONTROLS_5";
        // Files before 7 had the party menu on X and the map on Y everywhere.
        const bool oldMenuButton=swapFaces||tag=="FFSERAPH_CONTROLS_6";
        if(!oldMenuButton&&tag!="FFSERAPH_CONTROLS_7")return false;
        std::array<bool,controlCount> seen{};
        for(std::string id;in>>id;){
            const auto index=std::find(controlIds.begin(),controlIds.end(),id)-controlIds.begin();
            if(index==controlCount||seen[index]||!(in>>nextKeys[index]>>nextPad[index]))return false;
            seen[index]=true;
        }
        for(int i=0;i<controlCount;++i){
            if(seen[i])continue;
            if(i<firstAddedControl)return false;
            nextPad[i]=0;
            const auto taken=[&](unsigned key){for(int other=0;other<controlCount;++other)if(other!=i&&(seen[other]||other<i)&&nextKeys[other]==key)return true;return false;};
            nextKeys[i]=controlActions[i].key;
            for(unsigned key='A';taken(nextKeys[i])&&key<='Z';++key)if(bindableControlKey(key))nextKeys[i]=key;
        }
        if(!validBindings(nextKeys,nextPad))return false;
        if(swapFaces)for(auto& mask:nextPad){
            using namespace desktop;
            mask=(mask&~(padX|padY))|((mask&padX)<<1)|((mask&padY)>>1);
        }
        // A player who kept the old default pair moves to the new one;
        // changed bindings stay as chosen.
        bool moved=false;
        if(oldMenuButton&&padMenuDefault!=desktop::padX&&
           nextPad[partyMenuControl]==desktop::padX&&nextPad[shopModeControl]==desktop::padY){
            nextPad[partyMenuControl]=padMenuDefault;nextPad[shopModeControl]=padMapDefault;moved=true;
        }
        keys=nextKeys;pad=nextPad;controller=enabled!=0;migrated=swapFaces||moved;return true;
    }
    bool save()const {
        if(file.empty())return true;
        const auto temp=desktopPreferenceTemporary(file);
        std::ofstream out(temp,std::ios::trunc);out<<"FFSERAPH_CONTROLS_7 "<<controller<<'\n';
        for(int i=0;i<controlCount;++i)out<<controlIds[i]<<' '<<keys[i]<<' '<<pad[i]<<'\n';
        out.close();
        return finishDesktopPreference(out,temp,file);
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
}
