/*
  SDL 2.32 video driver for the Xbox 360, for xsdk.

  One fullscreen window: 1280x720, which the console scales to the television,
  or 640x480 on an interlaced output. SDL_render_xbox360.c draws it.

  Copyright (C) 2026 FFSeraph contributors. Released under the zlib license,
  the same terms as SDL. See LICENSE.txt in the SDL source.
*/
#include "../../SDL_internal.h"

#ifdef SDL_VIDEO_DRIVER_XBOX360

#include "../SDL_sysvideo.h"
#include "../../events/SDL_events_c.h"
#include "SDL_xbox360video.h"

#include "xsdk/gpu.h"
#include "xsdk/present.h"

uint32_t XBOX360_width, XBOX360_height;

static void XBOX360_VideoQuit(_THIS)
{
    if (XBOX360_width) {
        xsdk_present_close();
        XBOX360_width = XBOX360_height = 0;
    }
    xsdk_gpu_close();
}

static int XBOX360_VideoInit(_THIS)
{
    SDL_DisplayMode mode;
    uint32_t width = 0, height = 0;
    NTSTATUS status = xsdk_gpu_open();

    if (!NT_SUCCESS(status)) {
        return SDL_SetError("xsdk_gpu_open failed: 0x%08x", (unsigned)status);
    }
    /* Two buffers: a frame waits for the screen while the next one is drawn. */
    status = xsdk_present_open(XSDK_DISPLAY_720P, 2, 1, &width, &height);
    if (!NT_SUCCESS(status)) {
        xsdk_gpu_close();
        return SDL_SetError("xsdk_present_open failed: 0x%08x", (unsigned)status);
    }
    XBOX360_width = width;
    XBOX360_height = height;

    SDL_zero(mode);
    mode.w = (int)width;
    mode.h = (int)height;
    mode.refresh_rate = 60;
    mode.format = SDL_PIXELFORMAT_ARGB8888;
    if (SDL_AddBasicVideoDisplay(&mode) < 0) {
        XBOX360_VideoQuit(_this);
        return -1;
    }
    SDL_AddDisplayMode(&_this->displays[0], &mode);
    return 0;
}

static void XBOX360_GetDisplayModes(_THIS, SDL_VideoDisplay *display)
{
    SDL_AddDisplayMode(display, &display->desktop_mode);
}

static int XBOX360_SetDisplayMode(_THIS, SDL_VideoDisplay *display, SDL_DisplayMode *mode)
{
    return 0;
}

static int XBOX360_CreateWindow(_THIS, SDL_Window *window)
{
    window->x = window->y = 0;
    window->w = (int)XBOX360_width;
    window->h = (int)XBOX360_height;
    window->flags |= SDL_WINDOW_FULLSCREEN;
    SDL_SetMouseFocus(window);
    SDL_SetKeyboardFocus(window);
    return 0;
}

static void XBOX360_DestroyWindow(_THIS, SDL_Window *window)
{
}

static void XBOX360_PumpEvents(_THIS)
{
}

static void XBOX360_DeleteDevice(SDL_VideoDevice *device)
{
    SDL_free(device);
}

static SDL_VideoDevice *XBOX360_CreateDevice(void)
{
    SDL_VideoDevice *device = (SDL_VideoDevice *)SDL_calloc(1, sizeof(*device));

    if (!device) {
        SDL_OutOfMemory();
        return NULL;
    }
    device->VideoInit = XBOX360_VideoInit;
    device->VideoQuit = XBOX360_VideoQuit;
    device->GetDisplayModes = XBOX360_GetDisplayModes;
    device->SetDisplayMode = XBOX360_SetDisplayMode;
    device->CreateSDLWindow = XBOX360_CreateWindow;
    device->DestroyWindow = XBOX360_DestroyWindow;
    device->PumpEvents = XBOX360_PumpEvents;
    device->free = XBOX360_DeleteDevice;
    device->quirk_flags = VIDEO_DEVICE_QUIRK_FULLSCREEN_ONLY;
    return device;
}

VideoBootStrap XBOX360_bootstrap = { "xbox360", "Xbox 360 video output", XBOX360_CreateDevice, NULL };

#endif /* SDL_VIDEO_DRIVER_XBOX360 */
