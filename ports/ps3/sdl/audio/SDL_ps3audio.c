/*
  SDL 2.32 audio driver for the PS3, for the PSL1GHT SDK.

  The system mixes 48 kHz floating-point sound from a ring of 256-sample
  blocks. SDL converts everything else.

  Copyright (C) 2026 FFSeraph contributors. Released under the zlib license,
  the same terms as SDL. See LICENSE.txt in the SDL source.
*/
#include "../../SDL_internal.h"

#ifdef SDL_AUDIO_DRIVER_PS3

#include "SDL_audio.h"
#include "../SDL_audio_c.h"
#include "../SDL_sysaudio.h"

#define _THIS SDL_AudioDevice *_this

#include <audio/audio.h>
#include <sys/event_queue.h>

#define PS3_AUDIO_BLOCKS AUDIO_BLOCK_32

struct SDL_PrivateAudioData
{
    u32 port;
    audioPortConfig config;
    sys_event_queue_t queue;
    sys_ipc_key_t key;
    SDL_bool started, opened, notified;
    Uint32 next; /* block that the next sound goes to */
    Uint8 *mix;
};

/* The mixer's place in the ring. The system updates it as a 64-bit number. */
static Uint32 PlayingBlock(_THIS)
{
    return (Uint32)(*(volatile u64 *)(uintptr_t)_this->hidden->config.readIndex);
}

static void PS3AUDIO_CloseDevice(_THIS)
{
    struct SDL_PrivateAudioData *hidden = _this->hidden;

    if (hidden->started) {
        audioPortStop(hidden->port);
    }
    if (hidden->notified) {
        audioRemoveNotifyEventQueue(hidden->key);
        sysEventQueueDestroy(hidden->queue, 0);
    }
    if (hidden->opened) {
        audioPortClose(hidden->port);
    }
    SDL_free(hidden->mix);
    SDL_free(hidden);
    _this->hidden = NULL;
}

static int PS3AUDIO_OpenDevice(_THIS, const char *devname)
{
    struct SDL_PrivateAudioData *hidden;
    audioPortParam param;
    int samples, result;

    hidden = _this->hidden = (struct SDL_PrivateAudioData *)SDL_calloc(1, sizeof(*hidden));
    if (!hidden) {
        return SDL_OutOfMemory();
    }
    samples = (_this->spec.samples + AUDIO_BLOCK_SAMPLES - 1) / AUDIO_BLOCK_SAMPLES * AUDIO_BLOCK_SAMPLES;
    _this->spec.samples = (Uint16)SDL_clamp(samples, AUDIO_BLOCK_SAMPLES, AUDIO_BLOCK_SAMPLES * PS3_AUDIO_BLOCKS / 8);
    _this->spec.freq = 48000;
    _this->spec.format = AUDIO_F32MSB;
    _this->spec.channels = 2;
    SDL_CalculateAudioSpec(&_this->spec);
    hidden->mix = (Uint8 *)SDL_calloc(1, _this->spec.size);
    if (!hidden->mix) {
        return SDL_OutOfMemory();
    }

    SDL_zero(param);
    param.numChannels = AUDIO_PORT_2CH;
    param.numBlocks = PS3_AUDIO_BLOCKS;
    param.level = 1.0f;
    result = audioPortOpen(&param, &hidden->port);
    if (result != 0) {
        return SDL_SetError("audioPortOpen failed: 0x%08x", (unsigned)result);
    }
    hidden->opened = SDL_TRUE;
    result = audioGetPortConfig(hidden->port, &hidden->config);
    if (result != 0) {
        return SDL_SetError("audioGetPortConfig failed: 0x%08x", (unsigned)result);
    }
    /* The system posts an event whenever it has mixed a block. */
    result = audioCreateNotifyEventQueue(&hidden->queue, &hidden->key);
    if (result != 0) {
        return SDL_SetError("audioCreateNotifyEventQueue failed: 0x%08x", (unsigned)result);
    }
    hidden->notified = SDL_TRUE;
    result = audioSetNotifyEventQueue(hidden->key);
    if (result == 0) {
        sysEventQueueDrain(hidden->queue);
        SDL_memset((void *)(uintptr_t)hidden->config.audioDataStart, 0, hidden->config.portSize);
        result = audioPortStart(hidden->port);
    }
    if (result != 0) {
        return SDL_SetError("audioPortStart failed: 0x%08x", (unsigned)result);
    }
    hidden->started = SDL_TRUE;
    hidden->next = (PlayingBlock(_this) + 2) % PS3_AUDIO_BLOCKS;
    return 0;
}

static Uint8 *PS3AUDIO_GetDeviceBuf(_THIS)
{
    return _this->hidden->mix;
}

/* Waits until the sound still to be played is no longer than one buffer. */
static void PS3AUDIO_WaitDevice(_THIS)
{
    struct SDL_PrivateAudioData *hidden = _this->hidden;
    const Uint32 blocks = _this->spec.samples / AUDIO_BLOCK_SAMPLES;

    while (!SDL_AtomicGet(&_this->shutdown)) {
        const Uint32 left = (hidden->next - PlayingBlock(_this)) % PS3_AUDIO_BLOCKS;
        sys_event_t event;

        if (left > PS3_AUDIO_BLOCKS / 2) {
            /* The mixer went past the last sound: start again behind it. */
            hidden->next = (PlayingBlock(_this) + 2) % PS3_AUDIO_BLOCKS;
            return;
        }
        if (left <= blocks + 1) {
            return;
        }
        sysEventQueueReceive(hidden->queue, &event, 20000);
    }
}

static void PS3AUDIO_PlayDevice(_THIS)
{
    struct SDL_PrivateAudioData *hidden = _this->hidden;
    const size_t block = AUDIO_BLOCK_SAMPLES * 2 * sizeof(float);
    const Uint32 blocks = _this->spec.samples / AUDIO_BLOCK_SAMPLES;
    Uint8 *ring = (Uint8 *)(uintptr_t)hidden->config.audioDataStart;
    Uint32 i;

    for (i = 0; i < blocks; ++i) {
        SDL_memcpy(ring + hidden->next * block, hidden->mix + i * block, block);
        hidden->next = (hidden->next + 1) % PS3_AUDIO_BLOCKS;
    }
}

static void PS3AUDIO_Deinitialize(void)
{
    audioQuit();
}

static SDL_bool PS3AUDIO_Init(SDL_AudioDriverImpl *impl)
{
    const int result = audioInit();

    if (result != 0) {
        SDL_SetError("audioInit failed: 0x%08x", (unsigned)result);
        return SDL_FALSE;
    }
    impl->OpenDevice = PS3AUDIO_OpenDevice;
    impl->WaitDevice = PS3AUDIO_WaitDevice;
    impl->PlayDevice = PS3AUDIO_PlayDevice;
    impl->GetDeviceBuf = PS3AUDIO_GetDeviceBuf;
    impl->CloseDevice = PS3AUDIO_CloseDevice;
    impl->Deinitialize = PS3AUDIO_Deinitialize;
    impl->OnlyHasDefaultOutputDevice = SDL_TRUE;
    return SDL_TRUE;
}

AudioBootStrap PS3AUDIO_bootstrap = { "ps3", "PS3 audio output", PS3AUDIO_Init, SDL_FALSE };

#endif /* SDL_AUDIO_DRIVER_PS3 */
