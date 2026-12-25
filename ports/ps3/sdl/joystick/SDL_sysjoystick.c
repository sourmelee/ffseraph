/*
  SDL 2.32 joystick driver for the PS3, for the PSL1GHT SDK.

  Reports one controller: the first one that is switched on. The game has one
  player, and a controller that comes back may get another number.

  Copyright (C) 2026 FFSeraph contributors. Released under the zlib license,
  the same terms as SDL. See LICENSE.txt in the SDL source.
*/
#include "../../SDL_internal.h"

#ifdef SDL_JOYSTICK_PS3

#include "../SDL_sysjoystick.h"
#include "SDL_events.h"

#include <io/pad.h>

/* The two button bytes of padData, high byte first. The console keeps the PS
 * button. L2 and R2 report as triggers. */
#define PS3_BUTTON(first, second) (((first) << 8) | (second))
static const Uint16 button_masks[] = {
    PS3_BUTTON(0, PAD_CTRL_CROSS), PS3_BUTTON(0, PAD_CTRL_CIRCLE), PS3_BUTTON(0, PAD_CTRL_SQUARE), PS3_BUTTON(0, PAD_CTRL_TRIANGLE),
    PS3_BUTTON(PAD_CTRL_SELECT, 0), PS3_BUTTON(PAD_CTRL_START, 0),
    PS3_BUTTON(PAD_CTRL_L3, 0), PS3_BUTTON(PAD_CTRL_R3, 0), PS3_BUTTON(0, PAD_CTRL_L1), PS3_BUTTON(0, PAD_CTRL_R1),
    PS3_BUTTON(PAD_CTRL_UP, 0), PS3_BUTTON(PAD_CTRL_DOWN, 0), PS3_BUTTON(PAD_CTRL_LEFT, 0), PS3_BUTTON(PAD_CTRL_RIGHT, 0)
};

static SDL_bool ready;
static int port = -1;
static Uint16 buttons;
static Uint8 sticks[4];

static int PS3_JoystickInit(void)
{
    const int result = ioPadInit(MAX_PORT_NUM);

    if (result != 0 && result != (int)PAD_ERROR_ALREADY_INITIALIZED) {
        return SDL_SetError("ioPadInit failed: 0x%08x", (unsigned)result);
    }
    ready = SDL_TRUE;
    return 0;
}

static int PS3_JoystickGetCount(void)
{
    return ready ? 1 : 0;
}

static void PS3_JoystickDetect(void)
{
}

static const char *PS3_JoystickGetDeviceName(int device_index)
{
    return "PS3 Controller";
}

static const char *PS3_JoystickGetDevicePath(int device_index)
{
    return NULL;
}

static int PS3_JoystickGetDeviceSteamVirtualGamepadSlot(int device_index)
{
    return -1;
}

static int PS3_JoystickGetDevicePlayerIndex(int device_index)
{
    return 0;
}

static void PS3_JoystickSetDevicePlayerIndex(int device_index, int player_index)
{
}

static SDL_JoystickGUID PS3_JoystickGetDeviceGUID(int device_index)
{
    return SDL_CreateJoystickGUIDForName("PS3 Controller");
}

static SDL_JoystickID PS3_JoystickGetDeviceInstanceID(int device_index)
{
    return device_index;
}

static int PS3_JoystickOpen(SDL_Joystick *joystick, int device_index)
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

static void PS3_ReleaseEverything(void)
{
    buttons = 0;
    sticks[0] = sticks[1] = sticks[2] = sticks[3] = 128;
}

/* Reads the pad. The system reports only changes, so the last state is kept. */
static void PS3_ReadPad(void)
{
    padInfo2 info;
    padData data;
    int i;

    if (ioPadGetInfo2(&info) != 0) {
        PS3_ReleaseEverything();
        return;
    }
    if (port < 0 || !(info.port_status[port] & 1)) {
        port = -1;
        PS3_ReleaseEverything();
        for (i = 0; i < MAX_PORT_NUM; ++i) {
            if ((info.port_status[i] & 1) && info.device_type[i] == PAD_TYPE_STANDARD) {
                port = i;
                break;
            }
        }
        if (port < 0) {
            return;
        }
    }
    if (info.info & 1) {
        /* The system menu is open and takes the input. */
        PS3_ReleaseEverything();
        ioPadClearBuf(port);
        return;
    }
    SDL_zero(data);
    if (ioPadGetData(port, &data) == 0 && data.len >= PAD_BUTTON_OFFSET_ANALOG_LEFT_Y + 1) {
        buttons = (Uint16)PS3_BUTTON(data.button[PAD_BUTTON_OFFSET_DIGITAL1] & 0xff, data.button[PAD_BUTTON_OFFSET_DIGITAL2] & 0xff);
        sticks[0] = (Uint8)data.button[PAD_BUTTON_OFFSET_ANALOG_LEFT_X];
        sticks[1] = (Uint8)data.button[PAD_BUTTON_OFFSET_ANALOG_LEFT_Y];
        sticks[2] = (Uint8)data.button[PAD_BUTTON_OFFSET_ANALOG_RIGHT_X];
        sticks[3] = (Uint8)data.button[PAD_BUTTON_OFFSET_ANALOG_RIGHT_Y];
    }
}

static void PS3_JoystickUpdate(SDL_Joystick *joystick)
{
    int i;

    PS3_ReadPad();
    for (i = 0; i < SDL_arraysize(button_masks); ++i) {
        SDL_PrivateJoystickButton(joystick, (Uint8)i, (buttons & button_masks[i]) ? SDL_PRESSED : SDL_RELEASED);
    }
    for (i = 0; i < 4; ++i) {
        SDL_PrivateJoystickAxis(joystick, (Uint8)i, AxisValue(sticks[i]));
    }
    SDL_PrivateJoystickAxis(joystick, 4, (buttons & PAD_CTRL_L2) ? SDL_JOYSTICK_AXIS_MAX : SDL_JOYSTICK_AXIS_MIN);
    SDL_PrivateJoystickAxis(joystick, 5, (buttons & PAD_CTRL_R2) ? SDL_JOYSTICK_AXIS_MAX : SDL_JOYSTICK_AXIS_MIN);
}

static int PS3_JoystickRumble(SDL_Joystick *joystick, Uint16 low_frequency_rumble, Uint16 high_frequency_rumble)
{
    padActParam motors;

    SDL_zero(motors);
    motors.small_motor = high_frequency_rumble >= 0x4000;
    motors.large_motor = low_frequency_rumble >> 8;
    if (port < 0 || ioPadSetActDirect(port, &motors) != 0) {
        return SDL_SetError("ioPadSetActDirect failed");
    }
    return 0;
}

static int PS3_JoystickRumbleTriggers(SDL_Joystick *joystick, Uint16 left_rumble, Uint16 right_rumble)
{
    return SDL_Unsupported();
}

static Uint32 PS3_JoystickGetCapabilities(SDL_Joystick *joystick)
{
    return SDL_JOYCAP_RUMBLE;
}

static int PS3_JoystickSetLED(SDL_Joystick *joystick, Uint8 red, Uint8 green, Uint8 blue)
{
    return SDL_Unsupported();
}

static int PS3_JoystickSendEffect(SDL_Joystick *joystick, const void *data, int size)
{
    return SDL_Unsupported();
}

static int PS3_JoystickSetSensorsEnabled(SDL_Joystick *joystick, SDL_bool enabled)
{
    return SDL_Unsupported();
}

static void PS3_JoystickClose(SDL_Joystick *joystick)
{
}

static void PS3_JoystickQuit(void)
{
    if (ready) {
        ioPadEnd();
        ready = SDL_FALSE;
        port = -1;
    }
}

static SDL_bool PS3_JoystickGetGamepadMapping(int device_index, SDL_GamepadMapping *out)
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

SDL_JoystickDriver SDL_PS3_JoystickDriver = {
    .Init = PS3_JoystickInit,
    .GetCount = PS3_JoystickGetCount,
    .Detect = PS3_JoystickDetect,
    .GetDeviceName = PS3_JoystickGetDeviceName,
    .GetDevicePath = PS3_JoystickGetDevicePath,
    .GetDeviceSteamVirtualGamepadSlot = PS3_JoystickGetDeviceSteamVirtualGamepadSlot,
    .GetDevicePlayerIndex = PS3_JoystickGetDevicePlayerIndex,
    .SetDevicePlayerIndex = PS3_JoystickSetDevicePlayerIndex,
    .GetDeviceGUID = PS3_JoystickGetDeviceGUID,
    .GetDeviceInstanceID = PS3_JoystickGetDeviceInstanceID,
    .Open = PS3_JoystickOpen,
    .Rumble = PS3_JoystickRumble,
    .RumbleTriggers = PS3_JoystickRumbleTriggers,
    .GetCapabilities = PS3_JoystickGetCapabilities,
    .SetLED = PS3_JoystickSetLED,
    .SendEffect = PS3_JoystickSendEffect,
    .SetSensorsEnabled = PS3_JoystickSetSensorsEnabled,
    .Update = PS3_JoystickUpdate,
    .Close = PS3_JoystickClose,
    .Quit = PS3_JoystickQuit,
    .GetGamepadMapping = PS3_JoystickGetGamepadMapping
};

#endif /* SDL_JOYSTICK_PS3 */
