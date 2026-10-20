#pragma once
#include "seraph.h"
#include <memory>
#include <map>

namespace seraph {
struct AudioClip {
    unsigned rate=0,channels=0;
    std::vector<std::int16_t> samples;
    std::size_t frames() const {return channels?samples.size()/channels:0;}
};
AudioClip decodeVorbis(const Bytes&);
class AudioCatalog {
    std::filesystem::path root_;
    std::vector<bool> musicLoops_,effectLoops_;
    std::map<int,std::shared_ptr<const AudioClip>> effects_;
public:
    explicit AudioCatalog(std::filesystem::path);
    bool loops(int kind,int id) const;
    std::filesystem::path path(int kind,int id) const;
    std::shared_ptr<const AudioClip> load(int kind,int id);
};
}
