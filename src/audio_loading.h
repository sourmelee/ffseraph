#pragma once
#include "audio_assets.h"

namespace seraph {
enum class MusicLoadState { waiting,ready,failed };
struct MusicLoadResult {
    MusicLoadState state=MusicLoadState::waiting;
    std::shared_ptr<const AudioClip> clip;
    std::string error;
};
struct MusicCacheStats {std::size_t bytes=0,entries=0;unsigned decoded=0,hits=0,cancelled=0;};
class MusicLoader {
public:
    virtual ~MusicLoader()=default;
    virtual void request(const std::filesystem::path&)=0;
    virtual void prefetch(const std::filesystem::path&)=0;
    virtual MusicLoadResult poll(const std::filesystem::path&)=0;
    virtual void cancel()=0;
    virtual MusicCacheStats stats() const=0;
};
using MusicDecode=std::function<std::shared_ptr<const AudioClip>(const std::filesystem::path&,const std::atomic<bool>&)>;
std::unique_ptr<MusicLoader> createBackgroundMusicLoader(std::size_t cacheBytes=96U*1024*1024,MusicDecode={});
// Deterministic test/inspection seam; the interactive preview uses the worker.
std::unique_ptr<MusicLoader> createImmediateMusicLoader();
}
