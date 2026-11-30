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
    std::size_t frames() const {return channels?samples.size()/channels:0;}
};
AudioClip decodeVorbis(const Bytes&);
// Worker-only decoder; cancellation is checked between bounded PCM blocks.
std::shared_ptr<const AudioClip> decodeVorbisFile(const std::filesystem::path&,const std::atomic<bool>&);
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
