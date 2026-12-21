/*
  SDL 2.32 audio driver for the PS4, for the OpenOrbis toolchain.

  Copyright (C) 2026 FFSeraph contributors. Released under the zlib license,
  the same terms as SDL. See LICENSE.txt in the SDL source.
*/
#include "../../SDL_internal.h"

#ifdef SDL_AUDIO_DRIVER_PS4

#include "SDL_audio.h"
#include "SDL_cpuinfo.h"
#include "../SDL_audio_c.h"
#include "../SDL_sysaudio.h"

#define _THIS SDL_AudioDevice *_this

#include <orbis/AudioOut.h>
#include <orbis/UserService.h>
#include <orbis/_types/errors.h>

#define PS4_AUDIO_BUFFERS 2

struct SDL_PrivateAudioData
{
    int port;
    Uint8 *memory;
    Uint8 *buffers[PS4_AUDIO_BUFFERS];
    int next;
};

static void PS4AUDIO_CloseDevice(_THIS)
{
    if (_this->hidden->port > 0) {
        sceAudioOutOutput(_this->hidden->port, NULL); /* let the last buffer finish */
        sceAudioOutClose(_this->hidden->port);
    }
    SDL_SIMDFree(_this->hidden->memory);
    SDL_free(_this->hidden);
    _this->hidden = NULL;
}

static int PS4AUDIO_OpenDevice(_THIS, const char *devname)
{
    SDL_bool mono = _this->spec.channels == 1;
    int samples, i;

    _this->hidden = (struct SDL_PrivateAudioData *)SDL_calloc(1, sizeof(*_this->hidden));
    if (!_this->hidden) {
        return SDL_OutOfMemory();
    }
    /* The port takes 48 kHz in blocks of 256 to 2048 samples. SDL converts. */
    samples = (_this->spec.samples + 255) / 256 * 256;
    _this->spec.samples = (Uint16)SDL_clamp(samples, 256, 2048);
    _this->spec.freq = 48000;
    _this->spec.format = AUDIO_S16LSB;
    _this->spec.channels = mono ? 1 : 2;
    SDL_CalculateAudioSpec(&_this->spec);

    _this->hidden->memory = (Uint8 *)SDL_SIMDAlloc((size_t)_this->spec.size * PS4_AUDIO_BUFFERS);
    if (!_this->hidden->memory) {
        return SDL_OutOfMemory();
    }
    SDL_memset(_this->hidden->memory, _this->spec.silence, (size_t)_this->spec.size * PS4_AUDIO_BUFFERS);
    for (i = 0; i < PS4_AUDIO_BUFFERS; ++i) {
        _this->hidden->buffers[i] = _this->hidden->memory + (size_t)_this->spec.size * i;
    }
    _this->hidden->port = sceAudioOutOpen(ORBIS_USER_SERVICE_USER_ID_SYSTEM, ORBIS_AUDIO_OUT_PORT_TYPE_MAIN, 0,
                                          _this->spec.samples, 48000,
                                          mono ? ORBIS_AUDIO_OUT_PARAM_FORMAT_S16_MONO : ORBIS_AUDIO_OUT_PARAM_FORMAT_S16_STEREO);
    if (_this->hidden->port <= 0) {
        return SDL_SetError("sceAudioOutOpen failed: 0x%08x", (unsigned)_this->hidden->port);
    }
    return 0;
}

static Uint8 *PS4AUDIO_GetDeviceBuf(_THIS)
{
    return _this->hidden->buffers[_this->hidden->next];
}

static void PS4AUDIO_PlayDevice(_THIS)
{
    /* Blocks until the port accepts the block, which paces the callback. */
    if (sceAudioOutOutput(_this->hidden->port, _this->hidden->buffers[_this->hidden->next]) < 0) {
        SDL_OpenedAudioDeviceDisconnected(_this);
        return;
    }
    _this->hidden->next = (_this->hidden->next + 1) % PS4_AUDIO_BUFFERS;
}

static SDL_bool PS4AUDIO_Init(SDL_AudioDriverImpl *impl)
{
    int result;

    sceUserServiceInitialize(NULL); /* harmless when another subsystem did it */
    result = sceAudioOutInit();
    if (result != 0 && result != (int)ORBIS_AUDIO_OUT_ERROR_ALREADY_INIT) {
        SDL_SetError("sceAudioOutInit failed: 0x%08x", (unsigned)result);
        return SDL_FALSE;
    }
    impl->OpenDevice = PS4AUDIO_OpenDevice;
    impl->PlayDevice = PS4AUDIO_PlayDevice;
    impl->GetDeviceBuf = PS4AUDIO_GetDeviceBuf;
    impl->CloseDevice = PS4AUDIO_CloseDevice;
    impl->OnlyHasDefaultOutputDevice = SDL_TRUE;
    return SDL_TRUE;
}

AudioBootStrap PS4AUDIO_bootstrap = { "ps4", "PS4 audio output", PS4AUDIO_Init, SDL_FALSE };

#endif /* SDL_AUDIO_DRIVER_PS4 */
