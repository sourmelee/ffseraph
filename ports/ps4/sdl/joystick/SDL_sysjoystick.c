/*
  SDL 2.32 joystick driver for the PS4, for the OpenOrbis toolchain.

  Reports the controller of the user who started the application.

  Copyright (C) 2026 FFSeraph contributors. Released under the zlib license,
  the same terms as SDL. See LICENSE.txt in the SDL source.
*/
#include "../../SDL_internal.h"

#ifdef SDL_JOYSTICK_PS4

#include "../SDL_sysjoystick.h"
#include "SDL_events.h"

#include <orbis/Pad.h>
#include <orbis/UserService.h>

/* The console keeps the Share and PS buttons. The touch pad click is Back. */
static const Uint32 button_masks[] = {
    ORBIS_PAD_BUTTON_CROSS, ORBIS_PAD_BUTTON_CIRCLE, ORBIS_PAD_BUTTON_SQUARE, ORBIS_PAD_BUTTON_TRIANGLE,
    ORBIS_PAD_BUTTON_TOUCH_PAD, ORBIS_PAD_BUTTON_OPTIONS,
    ORBIS_PAD_BUTTON_L3, ORBIS_PAD_BUTTON_R3, ORBIS_PAD_BUTTON_L1, ORBIS_PAD_BUTTON_R1,
    ORBIS_PAD_BUTTON_UP, ORBIS_PAD_BUTTON_DOWN, ORBIS_PAD_BUTTON_LEFT, ORBIS_PAD_BUTTON_RIGHT
};

static int pad = -1;

static int PS4_JoystickInit(void)
{
    int32_t user = ORBIS_USER_SERVICE_USER_ID_INVALID;
    int result;

    sceUserServiceInitialize(NULL);
    result = scePadInit();
    if (result != 0) {
        return SDL_SetError("scePadInit failed: 0x%08x", (unsigned)result);
    }
    result = sceUserServiceGetInitialUser(&user);
    if (result != 0) {
        return SDL_SetError("sceUserServiceGetInitialUser failed: 0x%08x", (unsigned)result);
    }
    pad = scePadOpen(user, ORBIS_PAD_PORT_TYPE_STANDARD, 0, NULL);
    if (pad < 0) {
        result = pad;
        pad = scePadGetHandle(user, ORBIS_PAD_PORT_TYPE_STANDARD, 0);
        if (pad < 0) {
            return SDL_SetError("scePadOpen failed: 0x%08x", (unsigned)result);
        }
    }
    return 0;
}

static int PS4_JoystickGetCount(void)
{
    return pad >= 0;
}

static void PS4_JoystickDetect(void)
{
}

static const char *PS4_JoystickGetDeviceName(int device_index)
{
    return "PS4 Controller";
}

static const char *PS4_JoystickGetDevicePath(int device_index)
{
    return NULL;
}

static int PS4_JoystickGetDeviceSteamVirtualGamepadSlot(int device_index)
{
    return -1;
}

static int PS4_JoystickGetDevicePlayerIndex(int device_index)
{
    return 0;
}

static void PS4_JoystickSetDevicePlayerIndex(int device_index, int player_index)
{
}

static SDL_JoystickGUID PS4_JoystickGetDeviceGUID(int device_index)
{
    return SDL_CreateJoystickGUIDForName("PS4 Controller");
}

static SDL_JoystickID PS4_JoystickGetDeviceInstanceID(int device_index)
{
    return device_index;
}

static int PS4_JoystickOpen(SDL_Joystick *joystick, int device_index)
{
    joystick->nbuttons = SDL_arraysize(button_masks);
    joystick->naxes = 6;
    joystick->nhats = 0;
    joystick->instance_id = device_index;
    return 0;
}

static Sint16 AxisValue(Uint8 value)
{
    return (Sint16)(value * 257 - 32768);
}

static void PS4_JoystickUpdate(SDL_Joystick *joystick)
{
    OrbisPadData state;
    int i;

    SDL_zero(state);
    if (pad < 0 || scePadReadState(pad, &state) != 0 || !state.connected) {
        /* Release everything while the controller is off. */
        SDL_zero(state);
        state.leftStick.x = state.leftStick.y = state.rightStick.x = state.rightStick.y = 128;
    }
    for (i = 0; i < SDL_arraysize(button_masks); ++i) {
        SDL_PrivateJoystickButton(joystick, (Uint8)i, (state.buttons & button_masks[i]) ? SDL_PRESSED : SDL_RELEASED);
    }
    SDL_PrivateJoystickAxis(joystick, 0, AxisValue(state.leftStick.x));
    SDL_PrivateJoystickAxis(joystick, 1, AxisValue(state.leftStick.y));
    SDL_PrivateJoystickAxis(joystick, 2, AxisValue(state.rightStick.x));
    SDL_PrivateJoystickAxis(joystick, 3, AxisValue(state.rightStick.y));
    SDL_PrivateJoystickAxis(joystick, 4, AxisValue(state.analogButtons.l2));
    SDL_PrivateJoystickAxis(joystick, 5, AxisValue(state.analogButtons.r2));
}

static int PS4_JoystickRumble(SDL_Joystick *joystick, Uint16 low_frequency_rumble, Uint16 high_frequency_rumble)
{
    OrbisPadVibeParam vibration;

    vibration.lgMotor = low_frequency_rumble >> 8;
    vibration.smMotor = high_frequency_rumble >> 8;
    if (scePadSetVibration(pad, &vibration) != 0) {
        return SDL_SetError("scePadSetVibration failed");
    }
    return 0;
}

static int PS4_JoystickRumbleTriggers(SDL_Joystick *joystick, Uint16 left_rumble, Uint16 right_rumble)
{
    return SDL_Unsupported();
}

static Uint32 PS4_JoystickGetCapabilities(SDL_Joystick *joystick)
{
    return SDL_JOYCAP_RUMBLE;
}

static int PS4_JoystickSetLED(SDL_Joystick *joystick, Uint8 red, Uint8 green, Uint8 blue)
{
    return SDL_Unsupported();
}

static int PS4_JoystickSendEffect(SDL_Joystick *joystick, const void *data, int size)
{
    return SDL_Unsupported();
}

static int PS4_JoystickSetSensorsEnabled(SDL_Joystick *joystick, SDL_bool enabled)
{
    return SDL_Unsupported();
}

static void PS4_JoystickClose(SDL_Joystick *joystick)
{
}

static void PS4_JoystickQuit(void)
{
    if (pad >= 0) {
        scePadClose(pad);
        pad = -1;
    }
}

static SDL_bool PS4_JoystickGetGamepadMapping(int device_index, SDL_GamepadMapping *out)
{
    static const SDL_InputMapping none = { EMappingKind_None, 255 };

    *out = (SDL_GamepadMapping){
        .a = { EMappingKind_Button, 0 },
        .b = { EMappingKind_Button, 1 },
        .x = { EMappingKind_Button, 2 },
        .y = { EMappingKind_Button, 3 },
        .back = { EMappingKind_Button, 4 },
        .start = { EMappingKind_Button, 5 },
        .leftstick = { EMappingKind_Button, 6 },
        .rightstick = { EMappingKind_Button, 7 },
        .leftshoulder = { EMappingKind_Button, 8 },
        .rightshoulder = { EMappingKind_Button, 9 },
        .dpup = { EMappingKind_Button, 10 },
        .dpdown = { EMappingKind_Button, 11 },
        .dpleft = { EMappingKind_Button, 12 },
        .dpright = { EMappingKind_Button, 13 },
        .leftx = { EMappingKind_Axis, 0 },
        .lefty = { EMappingKind_Axis, 1 },
        .rightx = { EMappingKind_Axis, 2 },
        .righty = { EMappingKind_Axis, 3 },
        .lefttrigger = { EMappingKind_Axis, 4 },
        .righttrigger = { EMappingKind_Axis, 5 },
    };
    out->guide = out->misc1 = out->paddle1 = out->paddle2 = out->paddle3 = out->paddle4 = out->touchpad = none;
    return SDL_TRUE;
}

SDL_JoystickDriver SDL_PS4_JoystickDriver = {
    .Init = PS4_JoystickInit,
    .GetCount = PS4_JoystickGetCount,
    .Detect = PS4_JoystickDetect,
    .GetDeviceName = PS4_JoystickGetDeviceName,
    .GetDevicePath = PS4_JoystickGetDevicePath,
    .GetDeviceSteamVirtualGamepadSlot = PS4_JoystickGetDeviceSteamVirtualGamepadSlot,
    .GetDevicePlayerIndex = PS4_JoystickGetDevicePlayerIndex,
    .SetDevicePlayerIndex = PS4_JoystickSetDevicePlayerIndex,
    .GetDeviceGUID = PS4_JoystickGetDeviceGUID,
    .GetDeviceInstanceID = PS4_JoystickGetDeviceInstanceID,
    .Open = PS4_JoystickOpen,
    .Rumble = PS4_JoystickRumble,
    .RumbleTriggers = PS4_JoystickRumbleTriggers,
    .GetCapabilities = PS4_JoystickGetCapabilities,
    .SetLED = PS4_JoystickSetLED,
    .SendEffect = PS4_JoystickSendEffect,
    .SetSensorsEnabled = PS4_JoystickSetSensorsEnabled,
    .Update = PS4_JoystickUpdate,
    .Close = PS4_JoystickClose,
    .Quit = PS4_JoystickQuit,
    .GetGamepadMapping = PS4_JoystickGetGamepadMapping
};

#endif /* SDL_JOYSTICK_PS4 */
