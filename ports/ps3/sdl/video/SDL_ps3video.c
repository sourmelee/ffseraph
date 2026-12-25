/*
  SDL 2.32 video driver for the PS3, for the PSL1GHT SDK.

  One fullscreen window at 1280x720, or at the console's own setting where the
  television has no 720p. SDL_render_ps3.c draws it with the RSX. The window
  surface, for SDL's software renderer, is copied to the screen.

  Copyright (C) 2026 FFSeraph contributors. Released under the zlib license,
  the same terms as SDL. See LICENSE.txt in the SDL source.
*/
#include "../../SDL_internal.h"

#ifdef SDL_VIDEO_DRIVER_PS3

#include "../SDL_sysvideo.h"
#include "../../events/SDL_events_c.h"
#include "SDL_ps3video.h"

#include <malloc.h>
#include <sys/systime.h>
#include <sysutil/sysutil.h>
#include <sysutil/video.h>

#define PS3_COMMAND_SIZE (1024 * 1024)
#define PS3_HOST_SIZE (5 * 1024 * 1024)
#define PS3_LABEL 128 /* the system uses the labels below 64 */
#define PS3_SURFACE "_SDL_PS3Surface"

PS3_Screen PS3_screen;
static Uint32 submitted;

Uint32 PS3_Submit(void)
{
    rsxSetWriteBackendLabel(PS3_screen.context, PS3_LABEL, ++submitted);
    rsxFlushBuffer(PS3_screen.context);
    return submitted;
}

SDL_bool PS3_Finished(Uint32 submission)
{
    return (Sint32)(*(volatile u32 *)gcmGetLabelAddress(PS3_LABEL) - submission) >= 0;
}

void PS3_WaitFor(Uint32 submission)
{
    while (!PS3_Finished(submission)) {
        sysUsleep(50);
    }
}

void PS3_ShowBackBuffer(void)
{
    /* At most one frame waits for the screen while the next one is drawn. */
    while (PS3_screen.flipping && gcmGetFlipStatus() != 0) {
        sysUsleep(100);
    }
    gcmResetFlipStatus();
    gcmSetFlip(PS3_screen.context, (u8)PS3_screen.back);
    rsxFlushBuffer(PS3_screen.context);
    /* The RSX starts on the other buffer once it has left the screen. */
    gcmSetWaitFlip(PS3_screen.context);
    PS3_screen.flipping = SDL_TRUE;
    PS3_screen.back = (PS3_screen.back + 1) % PS3_SCREEN_BUFFERS;
}

static void PS3_SystemEvent(u64 status, u64 param, void *data)
{
    if (status == SYSUTIL_EXIT_GAME) {
        SDL_SendQuit();
    }
}

static int PS3_ChooseMode(void)
{
    static const Uint8 modes[] = { VIDEO_RESOLUTION_720, VIDEO_RESOLUTION_1080, VIDEO_RESOLUTION_576, VIDEO_RESOLUTION_480 };
    videoConfiguration config;
    videoResolution size;
    videoState state;
    int i, result = -1;

    SDL_zero(config);
    SDL_zero(size);
    SDL_zero(state);
    for (i = 0; i < SDL_arraysize(modes); ++i) {
        if (videoGetResolutionAvailability(VIDEO_PRIMARY, modes[i], VIDEO_ASPECT_AUTO, 0) == 1 &&
            videoGetResolution(modes[i], &size) == 0) {
            config.resolution = modes[i];
            config.format = VIDEO_BUFFER_FORMAT_XRGB;
            config.aspect = VIDEO_ASPECT_AUTO;
            config.pitch = size.width * 4;
            result = videoConfigure(VIDEO_PRIMARY, &config, NULL, 0);
            if (result == 0) {
                break;
            }
        }
    }
    if (result != 0) {
        return SDL_SetError("No display mode works: 0x%08x", (unsigned)result);
    }
    PS3_screen.width = PS3_screen.window_width = size.width;
    PS3_screen.height = PS3_screen.window_height = size.height;
    PS3_screen.pitch = size.width * 4;
    if (size.height < 720 && videoGetState(VIDEO_PRIMARY, 0, &state) == 0) {
        /* Standard definition has 720 columns for both picture shapes. */
        PS3_screen.window_width = state.displayMode.aspect == VIDEO_ASPECT_16_9 ? size.height * 16 / 9 : size.height * 4 / 3;
    }
    return 0;
}

/* The RSX can be started once in a process, so SDL_VideoQuit() keeps it. */
static int PS3_StartRSX(void)
{
    void *host;
    int i, result;

    if (PS3_screen.context) {
        return 0;
    }
    host = memalign(1024 * 1024, PS3_HOST_SIZE);
    if (!host) {
        return SDL_OutOfMemory();
    }
    result = rsxInit(&PS3_screen.context, PS3_COMMAND_SIZE, PS3_HOST_SIZE, host);
    if (result != 0) {
        PS3_screen.context = NULL;
        free(host);
        return SDL_SetError("rsxInit failed: 0x%08x", (unsigned)result);
    }
    PS3_screen.vertices = (Uint8 *)host + PS3_COMMAND_SIZE;
    PS3_screen.vertices_size = PS3_HOST_SIZE - PS3_COMMAND_SIZE;
    rsxAddressToOffset(PS3_screen.vertices, &PS3_screen.vertices_offset);
    *(volatile u32 *)gcmGetLabelAddress(PS3_LABEL) = submitted;

    if (PS3_ChooseMode() < 0) {
        return -1;
    }
    gcmSetFlipMode(GCM_FLIP_VSYNC);
    for (i = 0; i < PS3_SCREEN_BUFFERS; ++i) {
        const u32 size = PS3_screen.pitch * PS3_screen.height;
        PS3_screen.buffers[i] = rsxMemalign(64, size);
        if (!PS3_screen.buffers[i]) {
            return SDL_OutOfMemory();
        }
        SDL_memset(PS3_screen.buffers[i], 0, size);
        rsxAddressToOffset(PS3_screen.buffers[i], &PS3_screen.offsets[i]);
        gcmSetDisplayBuffer((u8)i, PS3_screen.offsets[i], PS3_screen.pitch, PS3_screen.width, PS3_screen.height);
    }
    return 0;
}

static int PS3_VideoInit(_THIS)
{
    SDL_DisplayMode mode;

    if (PS3_StartRSX() < 0) {
        return -1;
    }
    sysUtilRegisterCallback(SYSUTIL_EVENT_SLOT0, PS3_SystemEvent, NULL);

    SDL_zero(mode);
    mode.w = PS3_screen.window_width;
    mode.h = PS3_screen.window_height;
    mode.refresh_rate = 60;
    mode.format = SDL_PIXELFORMAT_ARGB8888;
    if (SDL_AddBasicVideoDisplay(&mode) < 0) {
        return -1;
    }
    SDL_AddDisplayMode(&_this->displays[0], &mode);
    return 0;
}

static void PS3_VideoQuit(_THIS)
{
    if (PS3_screen.context) {
        PS3_WaitFor(PS3_Submit());
    }
    sysUtilUnregisterCallback(SYSUTIL_EVENT_SLOT0);
}

static void PS3_GetDisplayModes(_THIS, SDL_VideoDisplay *display)
{
    SDL_AddDisplayMode(display, &display->desktop_mode);
}

static int PS3_SetDisplayMode(_THIS, SDL_VideoDisplay *display, SDL_DisplayMode *mode)
{
    return 0;
}

static int PS3_CreateWindow(_THIS, SDL_Window *window)
{
    window->x = window->y = 0;
    window->w = PS3_screen.window_width;
    window->h = PS3_screen.window_height;
    window->flags |= SDL_WINDOW_FULLSCREEN;
    SDL_SetMouseFocus(window);
    SDL_SetKeyboardFocus(window);
    return 0;
}

static void PS3_DestroyWindow(_THIS, SDL_Window *window)
{
}

static void PS3_DestroyWindowFramebuffer(_THIS, SDL_Window *window)
{
    SDL_FreeSurface((SDL_Surface *)SDL_SetWindowData(window, PS3_SURFACE, NULL));
}

static int PS3_CreateWindowFramebuffer(_THIS, SDL_Window *window, Uint32 *format, void **pixels, int *pitch)
{
    SDL_Surface *surface;

    PS3_DestroyWindowFramebuffer(_this, window);
    surface = SDL_CreateRGBSurfaceWithFormat(0, window->w, window->h, 32, SDL_PIXELFORMAT_ARGB8888);
    if (!surface) {
        return -1;
    }
    SDL_SetWindowData(window, PS3_SURFACE, surface);
    *format = SDL_PIXELFORMAT_ARGB8888;
    *pixels = surface->pixels;
    *pitch = surface->pitch;
    return 0;
}

static int PS3_UpdateWindowFramebuffer(_THIS, SDL_Window *window, const SDL_Rect *rects, int numrects)
{
    SDL_Surface *surface = (SDL_Surface *)SDL_GetWindowData(window, PS3_SURFACE);
    int x, y;

    if (!surface) {
        return SDL_SetError("The PS3 window has no surface");
    }
    PS3_WaitFor(PS3_Submit()); /* the back buffer has left the screen */
    for (y = 0; y < PS3_screen.height; ++y) {
        const Uint32 *from = (const Uint32 *)((const Uint8 *)surface->pixels + (size_t)surface->pitch * y);
        Uint32 *to = (Uint32 *)((Uint8 *)PS3_screen.buffers[PS3_screen.back] + (size_t)PS3_screen.pitch * y);
        if (surface->w == PS3_screen.width) {
            SDL_memcpy(to, from, (size_t)surface->w * 4);
        } else {
            for (x = 0; x < PS3_screen.width; ++x) {
                to[x] = from[x * surface->w / PS3_screen.width];
            }
        }
    }
    PS3_ShowBackBuffer();
    rsxFlushBuffer(PS3_screen.context);
    return 0;
}

static void PS3_PumpEvents(_THIS)
{
    sysUtilCheckCallback();
}

static void PS3_DeleteDevice(SDL_VideoDevice *device)
{
    SDL_free(device);
}

static SDL_VideoDevice *PS3_CreateDevice(void)
{
    SDL_VideoDevice *device = (SDL_VideoDevice *)SDL_calloc(1, sizeof(*device));

    if (!device) {
        SDL_OutOfMemory();
        return NULL;
    }
    device->VideoInit = PS3_VideoInit;
    device->VideoQuit = PS3_VideoQuit;
    device->GetDisplayModes = PS3_GetDisplayModes;
    device->SetDisplayMode = PS3_SetDisplayMode;
    device->CreateSDLWindow = PS3_CreateWindow;
    device->DestroyWindow = PS3_DestroyWindow;
    device->CreateWindowFramebuffer = PS3_CreateWindowFramebuffer;
    device->UpdateWindowFramebuffer = PS3_UpdateWindowFramebuffer;
    device->DestroyWindowFramebuffer = PS3_DestroyWindowFramebuffer;
    device->PumpEvents = PS3_PumpEvents;
    device->free = PS3_DeleteDevice;
    device->quirk_flags = VIDEO_DEVICE_QUIRK_FULLSCREEN_ONLY;
    return device;
}

VideoBootStrap PS3_bootstrap = { "ps3", "PS3 video output", PS3_CreateDevice, NULL };

#endif /* SDL_VIDEO_DRIVER_PS3 */
