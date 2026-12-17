#pragma once
#include <windows.h>
#include <xinput.h> // Lower case: MinGW headers are case-sensitive; Windows is not.
#include "desktop_controls.h"

namespace seraph {
static_assert(controllerStickDeadZone==XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE);
static_assert(controllerTriggerPress==XINPUT_GAMEPAD_TRIGGER_THRESHOLD+1);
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
