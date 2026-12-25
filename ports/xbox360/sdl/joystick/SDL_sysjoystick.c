/*
  SDL 2.32 joystick driver for the Xbox 360, for xsdk.

  Reports one controller: the first one that is switched on. The game has one
  player, and the console decides which quarter of the ring a controller gets.

  Copyright (C) 2026 FFSeraph contributors. Released under the zlib license,
  the same terms as SDL. See LICENSE.txt in the SDL source.
*/
#include "../../SDL_internal.h"

#ifdef SDL_JOYSTICK_XBOX360

#include "../SDL_sysjoystick.h"
#include "SDL_events.h"

#include "xsdk/kernel.h"

#define XBOX360_USERS 4

/* The console keeps the Guide button. */
static const Uint16 button_masks[] = {
    INPUT_GAMEPAD_A, INPUT_GAMEPAD_B, INPUT_GAMEPAD_X, INPUT_GAMEPAD_Y,
    INPUT_GAMEPAD_BACK, INPUT_GAMEPAD_START,
    INPUT_GAMEPAD_LEFT_THUMB, INPUT_GAMEPAD_RIGHT_THUMB, INPUT_GAMEPAD_LEFT_SHOULDER, INPUT_GAMEPAD_RIGHT_SHOULDER,
    INPUT_GAMEPAD_DPAD_UP, INPUT_GAMEPAD_DPAD_DOWN, INPUT_GAMEPAD_DPAD_LEFT, INPUT_GAMEPAD_DPAD_RIGHT
};

static int user;

static int XBOX360_JoystickInit(void)
{
    return 0;
}

static int XBOX360_JoystickGetCount(void)
{
    return 1;
}

static void XBOX360_JoystickDetect(void)
{
}

static const char *XBOX360_JoystickGetDeviceName(int device_index)
{
    return "Xbox 360 Controller";
}

static const char *XBOX360_JoystickGetDevicePath(int device_index)
{
    return NULL;
}

static int XBOX360_JoystickGetDeviceSteamVirtualGamepadSlot(int device_index)
{
    return -1;
}

static int XBOX360_JoystickGetDevicePlayerIndex(int device_index)
{
    return 0;
}

static void XBOX360_JoystickSetDevicePlayerIndex(int device_index, int player_index)
{
}

static SDL_JoystickGUID XBOX360_JoystickGetDeviceGUID(int device_index)
{
    return SDL_CreateJoystickGUIDForName("Xbox 360 Controller");
}

static SDL_JoystickID XBOX360_JoystickGetDeviceInstanceID(int device_index)
{
    return device_index;
}

static int XBOX360_JoystickOpen(SDL_Joystick *joystick, int device_index)
{
    joystick->nbuttons = SDL_arraysize(button_masks);
    joystick->naxes = 6;
    joystick->nhats = 0;
    joystick->instance_id = device_index;
    return 0;
}

static void XBOX360_JoystickUpdate(SDL_Joystick *joystick)
{
    INPUT_STATE state;
    int i;

    SDL_zero(state);
    if (XamInputGetState((uint32_t)user, 0, &state) != ERROR_SUCCESS) {
        /* Everything is released while no controller is on. */
        user = (user + 1) % XBOX360_USERS;
        SDL_zero(state);
    }
    for (i = 0; i < SDL_arraysize(button_masks); ++i) {
        SDL_PrivateJoystickButton(joystick, (Uint8)i, (state.gamepad.buttons & button_masks[i]) ? SDL_PRESSED : SDL_RELEASED);
    }
    /* The console counts up as positive, SDL as negative. */
    SDL_PrivateJoystickAxis(joystick, 0, state.gamepad.thumb_lx);
    SDL_PrivateJoystickAxis(joystick, 1, (Sint16)(-1 - state.gamepad.thumb_ly));
    SDL_PrivateJoystickAxis(joystick, 2, state.gamepad.thumb_rx);
    SDL_PrivateJoystickAxis(joystick, 3, (Sint16)(-1 - state.gamepad.thumb_ry));
    SDL_PrivateJoystickAxis(joystick, 4, (Sint16)(state.gamepad.left_trigger * 257 - 32768));
    SDL_PrivateJoystickAxis(joystick, 5, (Sint16)(state.gamepad.right_trigger * 257 - 32768));
}

static int XBOX360_JoystickRumble(SDL_Joystick *joystick, Uint16 low_frequency_rumble, Uint16 high_frequency_rumble)
{
    INPUT_VIBRATION vibration;

    vibration.left_motor_speed = low_frequency_rumble;
    vibration.right_motor_speed = high_frequency_rumble;
    if (XamInputSetState((uint32_t)user, 0, &vibration) != ERROR_SUCCESS) {
        return SDL_SetError("XamInputSetState failed");
    }
    return 0;
}

static int XBOX360_JoystickRumbleTriggers(SDL_Joystick *joystick, Uint16 left_rumble, Uint16 right_rumble)
{
    return SDL_Unsupported();
}

static Uint32 XBOX360_JoystickGetCapabilities(SDL_Joystick *joystick)
{
    return SDL_JOYCAP_RUMBLE;
}

static int XBOX360_JoystickSetLED(SDL_Joystick *joystick, Uint8 red, Uint8 green, Uint8 blue)
{
    return SDL_Unsupported();
}

static int XBOX360_JoystickSendEffect(SDL_Joystick *joystick, const void *data, int size)
{
    return SDL_Unsupported();
}

static int XBOX360_JoystickSetSensorsEnabled(SDL_Joystick *joystick, SDL_bool enabled)
{
    return SDL_Unsupported();
}

static void XBOX360_JoystickClose(SDL_Joystick *joystick)
{
}

static void XBOX360_JoystickQuit(void)
{
}

static SDL_bool XBOX360_JoystickGetGamepadMapping(int device_index, SDL_GamepadMapping *out)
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

SDL_JoystickDriver SDL_XBOX360_JoystickDriver = {
    .Init = XBOX360_JoystickInit,
    .GetCount = XBOX360_JoystickGetCount,
    .Detect = XBOX360_JoystickDetect,
    .GetDeviceName = XBOX360_JoystickGetDeviceName,
    .GetDevicePath = XBOX360_JoystickGetDevicePath,
    .GetDeviceSteamVirtualGamepadSlot = XBOX360_JoystickGetDeviceSteamVirtualGamepadSlot,
    .GetDevicePlayerIndex = XBOX360_JoystickGetDevicePlayerIndex,
    .SetDevicePlayerIndex = XBOX360_JoystickSetDevicePlayerIndex,
    .GetDeviceGUID = XBOX360_JoystickGetDeviceGUID,
    .GetDeviceInstanceID = XBOX360_JoystickGetDeviceInstanceID,
    .Open = XBOX360_JoystickOpen,
    .Rumble = XBOX360_JoystickRumble,
    .RumbleTriggers = XBOX360_JoystickRumbleTriggers,
    .GetCapabilities = XBOX360_JoystickGetCapabilities,
    .SetLED = XBOX360_JoystickSetLED,
    .SendEffect = XBOX360_JoystickSendEffect,
    .SetSensorsEnabled = XBOX360_JoystickSetSensorsEnabled,
    .Update = XBOX360_JoystickUpdate,
    .Close = XBOX360_JoystickClose,
    .Quit = XBOX360_JoystickQuit,
    .GetGamepadMapping = XBOX360_JoystickGetGamepadMapping
};

#endif /* SDL_JOYSTICK_XBOX360 */
