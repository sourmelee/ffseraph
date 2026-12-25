/*
  SDL 2.32 audio driver for the Xbox 360, for xsdk.

  The console takes 48 kHz floating-point sound, 256 samples of each of six
  channels at a time. SDL's stereo goes to the front pair.

  Copyright (C) 2026 FFSeraph contributors. Released under the zlib license,
  the same terms as SDL. See LICENSE.txt in the SDL source.
*/
#include "../../SDL_internal.h"

#ifdef SDL_AUDIO_DRIVER_XBOX360

#include "SDL_audio.h"
#include "../SDL_audio_c.h"
#include "../SDL_sysaudio.h"

#define _THIS SDL_AudioDevice *_this

#include "xsdk/audio.h"

struct SDL_PrivateAudioData
{
    SDL_bool opened;
    Uint8 *mix;
};

static void XBOX360AUDIO_CloseDevice(_THIS)
{
    if (_this->hidden->opened) {
        xsdk_audio_close();
    }
    SDL_free(_this->hidden->mix);
    SDL_free(_this->hidden);
    _this->hidden = NULL;
}

static int XBOX360AUDIO_OpenDevice(_THIS, const char *devname)
{
    int samples;
    NTSTATUS status;

    _this->hidden = (struct SDL_PrivateAudioData *)SDL_calloc(1, sizeof(*_this->hidden));
    if (!_this->hidden) {
        return SDL_OutOfMemory();
    }
    samples = (_this->spec.samples + XSDK_AUDIO_FRAME_SAMPLES - 1) / XSDK_AUDIO_FRAME_SAMPLES * XSDK_AUDIO_FRAME_SAMPLES;
    _this->spec.samples = (Uint16)SDL_clamp(samples, XSDK_AUDIO_FRAME_SAMPLES, XSDK_AUDIO_FRAME_SAMPLES * 4);
    _this->spec.freq = XSDK_AUDIO_RATE_HZ;
    _this->spec.format = AUDIO_F32MSB;
    _this->spec.channels = 2;
    SDL_CalculateAudioSpec(&_this->spec);
    _this->hidden->mix = (Uint8 *)SDL_calloc(1, _this->spec.size);
    if (!_this->hidden->mix) {
        return SDL_OutOfMemory();
    }
    status = xsdk_audio_open(XSDK_AUDIO_FRAMES_AHEAD_DEFAULT);
    if (!NT_SUCCESS(status)) {
        return SDL_SetError("xsdk_audio_open failed: 0x%08x", (unsigned)status);
    }
    _this->hidden->opened = SDL_TRUE;
    return 0;
}

static Uint8 *XBOX360AUDIO_GetDeviceBuf(_THIS)
{
    return _this->hidden->mix;
}

static void XBOX360AUDIO_PlayDevice(_THIS)
{
    const float *from = (const float *)_this->hidden->mix;
    int left, i;

    for (left = _this->spec.samples; left > 0; left -= XSDK_AUDIO_FRAME_SAMPLES) {
        float *frame;
        /* Blocks until the console has room, which paces the callback. */
        while (!NT_SUCCESS(xsdk_audio_next_frame(100, &frame))) {
            if (SDL_AtomicGet(&_this->shutdown)) {
                return;
            }
        }
        SDL_memset(frame, 0, XSDK_AUDIO_FRAME_FLOATS * sizeof(float));
        for (i = 0; i < XSDK_AUDIO_FRAME_SAMPLES; ++i, from += 2) {
            frame[XSDK_AUDIO_FRONT_LEFT * XSDK_AUDIO_FRAME_SAMPLES + i] = from[0];
            frame[XSDK_AUDIO_FRONT_RIGHT * XSDK_AUDIO_FRAME_SAMPLES + i] = from[1];
        }
        xsdk_audio_queue_frame();
    }
}

static SDL_bool XBOX360AUDIO_Init(SDL_AudioDriverImpl *impl)
{
    impl->OpenDevice = XBOX360AUDIO_OpenDevice;
    impl->PlayDevice = XBOX360AUDIO_PlayDevice;
    impl->GetDeviceBuf = XBOX360AUDIO_GetDeviceBuf;
    impl->CloseDevice = XBOX360AUDIO_CloseDevice;
    impl->OnlyHasDefaultOutputDevice = SDL_TRUE;
    return SDL_TRUE;
}

AudioBootStrap XBOX360AUDIO_bootstrap = { "xbox360", "Xbox 360 audio output", XBOX360AUDIO_Init, SDL_FALSE };

#endif /* SDL_AUDIO_DRIVER_XBOX360 */
