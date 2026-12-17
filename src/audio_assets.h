#pragma once
#include "seraph.h"
#include <memory>
#include <map>
#include <atomic>

namespace seraph {
struct AudioLoop {unsigned start=0,length=0;};
struct AudioClip {
    unsigned rate=0,channels=0;
    std::vector<std::int16_t> samples;
    std::optional<AudioLoop> loop;
    // A streamed clip keeps its compressed Ogg and leaves `samples` empty;
    // outputs read it through AudioStreamCursor while playing.
    std::shared_ptr<const std::vector<std::uint8_t>> encoded;
    std::size_t streamFrames=0;
    bool streamed() const {return encoded!=nullptr;}
    std::size_t frames() const {return streamed()?streamFrames:(channels?samples.size()/channels:0);}
    // Memory the clip holds (cache budgets).
    std::size_t bytes() const {return samples.capacity()*sizeof(std::int16_t)+(encoded?encoded->size():0);}
};
AudioClip decodeVorbis(const Bytes&);
// Worker-only decoder; cancellation is checked between bounded PCM blocks.
std::shared_ptr<const AudioClip> decodeVorbisFile(const std::filesystem::path&,const std::atomic<bool>&);
// Worker-only: reads and validates the Ogg (format, length, loop tags) without
// decoding PCM. Memory stays at the compressed size, whatever the duration.
std::shared_ptr<const AudioClip> openVorbisStreamFile(const std::filesystem::path&,const std::atomic<bool>&);
// Sequential PCM access to a clip, decoded or streamed. One cursor per voice;
// not thread-safe. frame() returns `channels` samples for a frame index below
// frames(); a backwards or far jump (a loop) seeks, which stb_vorbis does
// sample-accurately.
class AudioStreamCursor {
    struct Decoder;
    std::shared_ptr<const AudioClip> clip_;
    std::unique_ptr<Decoder> decoder_;
public:
    explicit AudioStreamCursor(std::shared_ptr<const AudioClip>);
    ~AudioStreamCursor();
    AudioStreamCursor(AudioStreamCursor&&) noexcept;
    AudioStreamCursor& operator=(AudioStreamCursor&&) noexcept;
    const std::int16_t* frame(std::uint64_t index);
    const AudioClip& clip() const {return *clip_;}
};
enum class Soundtrack { original,chiptune };
class AudioCatalog {
    std::filesystem::path root_;
    std::vector<bool> musicLoops_,effectLoops_;
    std::map<int,std::shared_ptr<const AudioClip>> effects_;
public:
    explicit AudioCatalog(std::filesystem::path);
    bool loops(int kind,int id) const;
    std::filesystem::path path(int kind,int id,Soundtrack=Soundtrack::original) const;
    std::shared_ptr<const AudioClip> load(int kind,int id);
};
}
