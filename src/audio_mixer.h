#pragma once
// The one software mixer every audio output uses (milestone G3, H5). Outputs
// are sinks: SDL, XAudio2 and future console backends pull interleaved
// 16-bit stereo from mix() and only move bytes to the device.
//
// Three voices (BGM, SE, cue) as in AudioRuntime. Each voice reads its clip
// through an AudioStreamCursor, so decoded and streamed clips play alike.
// Clips at the output rate pass through unchanged; other rates are linearly
// interpolated, with the loop end continuing into the loop start.
//
// Thread safety: control calls and mix() may run on different threads; one
// internal mutex guards the voices. Opening a decoder happens before the
// lock, so the audio thread never waits for it.
#include "audio_assets.h"
#include <array>
#include <cstdint>
#include <mutex>
#include <optional>

namespace seraph {
class AudioMixer {
public:
    static constexpr unsigned voiceCount=3;
    explicit AudioMixer(unsigned outputRate=48000);
    unsigned outputRate() const {return rate_;}
    // Validates the clip; throws Unsupported for a format the mixer cannot play.
    void play(unsigned voice,std::shared_ptr<const AudioClip>,bool loop);
    void stop(unsigned voice);
    void gain(unsigned voice,float);
    void master(float);
    bool playing(unsigned voice) const;
    // Source frames consumed since play(), counting every loop pass.
    std::uint64_t framesPlayed(unsigned voice) const;
    // Fills `frames` stereo frames (2 samples each).
    void mix(std::int16_t* stereo,std::size_t frames);
private:
    struct Voice {
        std::shared_ptr<const AudioClip> clip;
        std::optional<AudioStreamCursor> cursor;
        bool loop=false;
        float gain=1;
        std::uint64_t frame=0;      // Current source frame.
        std::uint64_t phase=0;      // Position inside it, in 1/outputRate frames.
        std::uint64_t played=0;     // Source frames consumed.
        std::uint64_t held=UINT64_MAX; // Frame whose samples are in `current`.
        std::array<float,2> current{},next{};
        std::uint64_t begin() const;
        std::uint64_t end() const;
        void fetch(std::uint64_t index,std::array<float,2>&);
        void load();
    };
    const unsigned rate_;
    mutable std::mutex mutex_;
    std::array<Voice,voiceCount> voices_{};
    float master_=1;
};
}
