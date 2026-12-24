#pragma once
#include "audio_assets.h"
#include "audio_loading.h"
#include "field_runtime.h"

namespace seraph {
// Platform output owns sample lifetimes. Playback cannot advance gameplay clocks.
class AudioOutput {
public:
    virtual ~AudioOutput()=default;
    virtual void play(unsigned,std::shared_ptr<const AudioClip>,bool loop)=0;
    virtual void stop(unsigned)=0;
    virtual void gain(unsigned,float)=0;
    virtual bool playing(unsigned) const=0;
    virtual std::uint64_t framesPlayed(unsigned) const=0;
    virtual void pause(bool)=0;
    virtual void master(float)=0;
};
struct AudioFadeStep {bool complete=false,stop=false;std::optional<float> gain;};
AudioFadeStep advanceAudioFade(FieldBgmFade&,int originalVolume=100);
struct AudioChannel {int kind=-1,id=0;bool loop=false;unsigned starts=0,stops=0;float gain=1;std::filesystem::path file;};
class AudioRuntime {
    AudioCatalog catalog_;
    std::unique_ptr<AudioOutput> output_;
    std::unique_ptr<MusicLoader> music_;
    struct PendingMusic {int kind,id;std::filesystem::path file;};
    std::optional<PendingMusic> pendingMusic_;
    std::array<AudioChannel,3> channels_{};
    bool fadeStop_=false,muted_=false;
    int volume_=50;
    int bgmVolume_=100,seVolume_=100;
    Soundtrack soundtrack_=Soundtrack::original;
    std::string warning_;
    float musicGain_=1;
    void request(unsigned,int kind,int id,bool restart);
    bool requestMusic(int kind,int id,bool restart);
public:
    AudioRuntime(std::filesystem::path,std::unique_ptr<AudioOutput>,std::unique_ptr<MusicLoader> = {});
    void synchronize(FieldSceneServices&);
    // TitleScene case 0 reserves bank 0, track 1 independently of any saved field.
    void startTitle(){requestMusic(0,1,false);}
    void titleConfirmCue(){request(1,2,1,true);}
    // A menu sound outside the game's own menus (1 move or confirm, 3 refuse).
    void menuCue(int id){request(1,2,id,true);}
    std::uint64_t musicFramesPlayed()const{return output_->framesPlayed(0);}
    bool pump(FieldSceneServices* playbackOwner=nullptr); // PCM/status handoff only; never tick gameplay/fade clocks.
    void setSoundtrack(Soundtrack);
    void pause(bool value){output_->pause(value);}
    void battlePauseCue();
    void setMuted(bool);
    void setVolume(int);
    void setCategoryVolumes(int bgm,int se);
    bool muted() const{return muted_;}
    int volume() const{return volume_;}
    Soundtrack soundtrack() const{return soundtrack_;}
    bool loading() const{return pendingMusic_.has_value();}
    const std::string& warning() const{return warning_;}
    MusicCacheStats cacheStats() const{return music_->stats();}
    const std::array<AudioChannel,3>& channels() const{return channels_;}
};
#ifdef _WIN32
std::unique_ptr<AudioOutput> createWindowsAudioOutput();
#endif
}
