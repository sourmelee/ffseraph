#include "audio_loading.h"
#include <condition_variable>
#include <mutex>
#include <thread>
#include <algorithm>

namespace seraph {
namespace {
class BackgroundMusic final:public MusicLoader {
    struct Entry {std::shared_ptr<const AudioClip> clip;std::uint64_t used;};
    std::size_t budget_;MusicDecode decode_;
    mutable std::mutex mutex_;std::condition_variable changed_;std::thread worker_;
    bool stopping_=false;
    std::optional<std::filesystem::path> wanted_,prefetch_,active_,transientPath_;
    std::shared_ptr<const AudioClip> transient_;
    std::shared_ptr<std::atomic<bool>> activeCancel_;
    std::map<std::filesystem::path,Entry> cache_;
    std::map<std::filesystem::path,std::string> errors_;
    MusicCacheStats stats_;std::uint64_t clock_=0;
    void run() {
        for(;;) {
            std::filesystem::path path;std::shared_ptr<std::atomic<bool>> cancel;
            {
                std::unique_lock<std::mutex> lock(mutex_);changed_.wait(lock,[&]{return stopping_ || wanted_ || prefetch_;});
                if(stopping_)return;
                path=wanted_?*wanted_:*prefetch_;if(wanted_)wanted_.reset();else prefetch_.reset();
                if(cache_.count(path) || (transientPath_ && *transientPath_==path))continue;
                active_=path;activeCancel_=cancel=std::make_shared<std::atomic<bool>>(false);
            }
            std::shared_ptr<const AudioClip> clip;std::string error;
            try {clip=decode_(path,*cancel);if(!clip && !cancel->load())error="Music decoder returned no PCM";}
            catch(const std::exception& e){error=e.what();}
            {
                std::lock_guard<std::mutex> lock(mutex_);active_.reset();activeCancel_.reset();
                if(stopping_)return;
                if(cancel->load()){++stats_.cancelled;continue;}
                if(!error.empty()){errors_[path]=std::move(error);continue;}
                ++stats_.decoded;const auto bytes=clip->samples.capacity()*sizeof(std::int16_t);
                if(bytes>budget_){transientPath_=path;transient_=std::move(clip);continue;}
                while(stats_.bytes+bytes>budget_ && !cache_.empty()) {
                    const auto old=std::min_element(cache_.begin(),cache_.end(),[](const auto& a,const auto& b){return a.second.used<b.second.used;});
                    stats_.bytes-=old->second.clip->samples.capacity()*sizeof(std::int16_t);cache_.erase(old);
                }
                cache_[path]={std::move(clip),++clock_};stats_.bytes+=bytes;stats_.entries=cache_.size();
            }
        }
    }
public:
    BackgroundMusic(std::size_t budget,MusicDecode decode):budget_(budget),decode_(std::move(decode)) {
        if(!decode_)decode_=[](const auto& path,const auto& cancelled){if(cancelled.load())return std::shared_ptr<const AudioClip>{};return decodeVorbisCancellable(Bytes::load(path),cancelled);};
        worker_=std::thread([this]{run();});
    }
    ~BackgroundMusic() override {
        {std::lock_guard<std::mutex> lock(mutex_);stopping_=true;if(activeCancel_)activeCancel_->store(true);}
        changed_.notify_one();worker_.join();
    }
    void request(const std::filesystem::path& path) override {
        std::lock_guard<std::mutex> lock(mutex_);prefetch_.reset();
        if(active_ && *active_==path && activeCancel_ && !activeCancel_->load())return;
        if(activeCancel_)activeCancel_->store(true);
        if(transientPath_ && *transientPath_!=path){transientPath_.reset();transient_.reset();}
        errors_.erase(path);
        const auto ready=cache_.find(path);
        if(ready!=cache_.end()){ready->second.used=++clock_;++stats_.hits;wanted_.reset();return;}
        wanted_=path;changed_.notify_one();
    }
    void prefetch(const std::filesystem::path& path) override {
        std::lock_guard<std::mutex> lock(mutex_);
        if(cache_.count(path) || errors_.count(path) || (active_ && *active_==path) || (wanted_ && *wanted_==path))return;
        prefetch_=path;changed_.notify_one();
    }
    MusicLoadResult poll(const std::filesystem::path& path) override {
        std::lock_guard<std::mutex> lock(mutex_);
        const auto ready=cache_.find(path);if(ready!=cache_.end()){ready->second.used=++clock_;return {MusicLoadState::ready,ready->second.clip,{}};}
        if(transientPath_ && *transientPath_==path){auto clip=std::move(transient_);transientPath_.reset();return {MusicLoadState::ready,std::move(clip),{}};}
        const auto failed=errors_.find(path);if(failed!=errors_.end())return {MusicLoadState::failed,{},failed->second};
        return {};
    }
    void cancel() override {std::lock_guard<std::mutex> lock(mutex_);wanted_.reset();prefetch_.reset();transient_.reset();transientPath_.reset();if(activeCancel_)activeCancel_->store(true);}
    MusicCacheStats stats() const override {std::lock_guard<std::mutex> lock(mutex_);return stats_;}
};
class ImmediateMusic final:public MusicLoader {
    MusicLoadResult result_;std::filesystem::path path_;
public:
    void request(const std::filesystem::path& path) override {path_=path;try{result_={MusicLoadState::ready,std::make_shared<AudioClip>(decodeVorbis(Bytes::load(path))),{}};}catch(const std::exception& e){result_={MusicLoadState::failed,{},e.what()};}}
    void prefetch(const std::filesystem::path&) override{}
    MusicLoadResult poll(const std::filesystem::path& path) override{return path==path_?result_:MusicLoadResult{};}
    void cancel() override{result_={};path_.clear();}
    MusicCacheStats stats() const override{return {};}
};
}
std::unique_ptr<MusicLoader> createBackgroundMusicLoader(std::size_t bytes,MusicDecode decode){return std::make_unique<BackgroundMusic>(bytes,std::move(decode));}
std::unique_ptr<MusicLoader> createImmediateMusicLoader(){return std::make_unique<ImmediateMusic>();}
}
