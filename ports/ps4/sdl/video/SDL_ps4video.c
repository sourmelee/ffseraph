/*
  SDL 2.32 video driver for the PS4, for the OpenOrbis toolchain.

  One fullscreen window drawn by SDL's software renderer. A finished frame is
  copied into one of two linear scan-out buffers and flipped at vertical sync.
  No Sony GL library is involved.

  Copyright (C) 2026 FFSeraph contributors. Released under the zlib license,
  the same terms as SDL. See LICENSE.txt in the SDL source.
*/
#include "../../SDL_internal.h"

#ifdef SDL_VIDEO_DRIVER_PS4

#include "../SDL_sysvideo.h"
#include "../../events/SDL_events_c.h"

#include <orbis/SystemService.h>
#include <orbis/VideoOut.h>
#include <orbis/libkernel.h>

#define PS4_BUFFERS 2
#define PS4_BUFFER_ALIGNMENT (2 * 1024 * 1024)
#define PS4_MEMORY_WC_GARLIC 3
#define PS4_PROT_CPU_GPU_RW 0x33
#define PS4_SURFACE "_SDL_PS4Surface"

typedef struct
{
    int handle;
    int width, height;
    OrbisKernelEqueue flips;
    off_t physical;
    size_t length;
    void *memory;
    Uint8 *buffers[PS4_BUFFERS];
    int next;
    SDL_bool registered, splash_hidden;
} SDL_VideoData;

static void PS4_VideoQuit(_THIS)
{
    SDL_VideoData *data = (SDL_VideoData *)_this->driverdata;

    if (data->handle > 0) {
        if (data->registered) {
            sceVideoOutUnregisterBuffers(data->handle, 0);
        }
        sceVideoOutClose(data->handle);
    }
    if (data->flips) {
        sceKernelDeleteEqueue(data->flips);
    }
    if (data->memory) {
        sceKernelMunmap(data->memory, data->length);
        sceKernelReleaseDirectMemory(data->physical, data->length);
    }
    SDL_zerop(data);
}

static int PS4_VideoInit(_THIS)
{
    SDL_VideoData *data = (SDL_VideoData *)_this->driverdata;
    OrbisVideoOutResolutionStatus status;
    OrbisVideoOutBufferAttribute attribute;
    SDL_DisplayMode mode;
    size_t size;
    int i, result;

    data->handle = sceVideoOutOpen(ORBIS_VIDEO_USER_MAIN, ORBIS_VIDEO_OUT_BUS_MAIN, 0, NULL);
    if (data->handle <= 0) {
        return SDL_SetError("sceVideoOutOpen failed: 0x%08x", (unsigned)data->handle);
    }
    /* The display controller scales these buffers to the television. */
    SDL_zero(status);
    data->width = 1920;
    data->height = 1080;
    if (sceVideoOutGetResolutionStatus(data->handle, &status) == 0 &&
        status.width >= 1280 && status.width < 1920 && status.height >= 720) {
        data->width = 1280;
        data->height = 720;
    }

    result = sceKernelCreateEqueue(&data->flips, "SDL flips");
    if (result == 0) {
        result = sceVideoOutAddFlipEvent(data->flips, data->handle, NULL);
    }
    if (result != 0) {
        PS4_VideoQuit(_this);
        return SDL_SetError("PS4 flip queue failed: 0x%08x", (unsigned)result);
    }

    size = (size_t)data->width * data->height * 4;
    size = (size + PS4_BUFFER_ALIGNMENT - 1) & ~(size_t)(PS4_BUFFER_ALIGNMENT - 1);
    data->length = size * PS4_BUFFERS;
    result = sceKernelAllocateDirectMemory(0, sceKernelGetDirectMemorySize(), data->length,
                                           PS4_BUFFER_ALIGNMENT, PS4_MEMORY_WC_GARLIC, &data->physical);
    if (result == 0) {
        result = sceKernelMapDirectMemory(&data->memory, data->length, PS4_PROT_CPU_GPU_RW, 0,
                                          data->physical, PS4_BUFFER_ALIGNMENT);
        if (result != 0) {
            sceKernelReleaseDirectMemory(data->physical, data->length);
            data->memory = NULL;
        }
    }
    if (result != 0) {
        PS4_VideoQuit(_this);
        return SDL_SetError("PS4 display memory failed: 0x%08x", (unsigned)result);
    }
    SDL_memset(data->memory, 0, data->length);
    for (i = 0; i < PS4_BUFFERS; ++i) {
        data->buffers[i] = (Uint8 *)data->memory + size * i;
    }

    SDL_zero(attribute);
    attribute.format = (int32_t)ORBIS_VIDEO_OUT_PIXEL_FORMAT_A8B8G8R8_SRGB;
    attribute.tmode = ORBIS_VIDEO_OUT_TILING_MODE_LINEAR;
    attribute.aspect = ORBIS_VIDEO_OUT_ASPECT_RATIO_16_9;
    attribute.width = data->width;
    attribute.height = data->height;
    attribute.pixelPitch = data->width;
    result = sceVideoOutRegisterBuffers(data->handle, 0, (void *const *)data->buffers, PS4_BUFFERS, &attribute);
    if (result < 0) {
        PS4_VideoQuit(_this);
        return SDL_SetError("sceVideoOutRegisterBuffers failed: 0x%08x", (unsigned)result);
    }
    data->registered = SDL_TRUE;
    sceVideoOutSetFlipRate(data->handle, ORBIS_VIDEO_OUT_FLIP_60HZ);

    SDL_zero(mode);
    mode.w = data->width;
    mode.h = data->height;
    mode.refresh_rate = 60;
    mode.format = SDL_PIXELFORMAT_XBGR8888;
    if (SDL_AddBasicVideoDisplay(&mode) < 0) {
        PS4_VideoQuit(_this);
        return -1;
    }
    SDL_AddDisplayMode(&_this->displays[0], &mode);
    return 0;
}

static void PS4_GetDisplayModes(_THIS, SDL_VideoDisplay *display)
{
    SDL_AddDisplayMode(display, &display->desktop_mode);
}

static int PS4_SetDisplayMode(_THIS, SDL_VideoDisplay *display, SDL_DisplayMode *mode)
{
    return 0;
}

static int PS4_CreateWindow(_THIS, SDL_Window *window)
{
    SDL_VideoData *data = (SDL_VideoData *)_this->driverdata;

    window->x = window->y = 0;
    window->w = data->width;
    window->h = data->height;
    window->flags |= SDL_WINDOW_FULLSCREEN;
    SDL_SetMouseFocus(window);
    SDL_SetKeyboardFocus(window);
    return 0;
}

static void PS4_DestroyWindow(_THIS, SDL_Window *window)
{
}

static void PS4_DestroyWindowFramebuffer(_THIS, SDL_Window *window)
{
    SDL_FreeSurface((SDL_Surface *)SDL_SetWindowData(window, PS4_SURFACE, NULL));
}

static int PS4_CreateWindowFramebuffer(_THIS, SDL_Window *window, Uint32 *format, void **pixels, int *pitch)
{
    SDL_VideoData *data = (SDL_VideoData *)_this->driverdata;
    SDL_Surface *surface;

    PS4_DestroyWindowFramebuffer(_this, window);
    /* Scan-out memory is write-combined, so blending happens in this copy.
     * SDL has fast scaled blends for XBGR8888, not for the ABGR8888 twin. */
    surface = SDL_CreateRGBSurfaceWithFormat(0, data->width, data->height, 32, SDL_PIXELFORMAT_XBGR8888);
    if (!surface) {
        return -1;
    }
    SDL_SetWindowData(window, PS4_SURFACE, surface);
    *format = SDL_PIXELFORMAT_XBGR8888;
    *pixels = surface->pixels;
    *pitch = surface->pitch;
    return 0;
}

static int PS4_UpdateWindowFramebuffer(_THIS, SDL_Window *window, const SDL_Rect *rects, int numrects)
{
    SDL_VideoData *data = (SDL_VideoData *)_this->driverdata;
    SDL_Surface *surface = (SDL_Surface *)SDL_GetWindowData(window, PS4_SURFACE);
    int result, attempts;

    if (!surface) {
        return SDL_SetError("The PS4 window has no surface");
    }
    /* Once the previous flip lands, the other buffer is off the screen. */
    for (attempts = 0; attempts < 10 && sceVideoOutIsFlipPending(data->handle) > 0; ++attempts) {
        OrbisKernelEvent event;
        OrbisKernelUseconds timeout = 20000;
        int32_t count = 0;
        sceKernelWaitEqueue(data->flips, &event, 1, &count, &timeout);
    }
    SDL_memcpy(data->buffers[data->next], surface->pixels, (size_t)surface->pitch * surface->h);
    result = sceVideoOutSubmitFlip(data->handle, data->next, ORBIS_VIDEO_OUT_FLIP_VSYNC, 0);
    if (result < 0) {
        return SDL_SetError("sceVideoOutSubmitFlip failed: 0x%08x", (unsigned)result);
    }
    data->next = (data->next + 1) % PS4_BUFFERS;
    if (!data->splash_hidden) {
        data->splash_hidden = SDL_TRUE;
        sceSystemServiceHideSplashScreen();
    }
    return 0;
}

static void PS4_PumpEvents(_THIS)
{
}

static void PS4_DeleteDevice(SDL_VideoDevice *device)
{
    SDL_free(device->driverdata);
    SDL_free(device);
}

static SDL_VideoDevice *PS4_CreateDevice(void)
{
    SDL_VideoDevice *device = (SDL_VideoDevice *)SDL_calloc(1, sizeof(*device));

    if (!device || !(device->driverdata = SDL_calloc(1, sizeof(SDL_VideoData)))) {
        SDL_free(device);
        SDL_OutOfMemory();
        return NULL;
    }
    device->VideoInit = PS4_VideoInit;
    device->VideoQuit = PS4_VideoQuit;
    device->GetDisplayModes = PS4_GetDisplayModes;
    device->SetDisplayMode = PS4_SetDisplayMode;
    device->CreateSDLWindow = PS4_CreateWindow;
    device->DestroyWindow = PS4_DestroyWindow;
    device->CreateWindowFramebuffer = PS4_CreateWindowFramebuffer;
    device->UpdateWindowFramebuffer = PS4_UpdateWindowFramebuffer;
    device->DestroyWindowFramebuffer = PS4_DestroyWindowFramebuffer;
    device->PumpEvents = PS4_PumpEvents;
    device->free = PS4_DeleteDevice;
    device->quirk_flags = VIDEO_DEVICE_QUIRK_FULLSCREEN_ONLY;
    return device;
}

VideoBootStrap PS4_bootstrap = { "ps4", "PS4 video output", PS4_CreateDevice, NULL };

#endif /* SDL_VIDEO_DRIVER_PS4 */
