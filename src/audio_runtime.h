#pragma once
#include "audio_assets.h"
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
struct AudioChannel {int kind=-1,id=0;bool loop=false;unsigned starts=0,stops=0;float gain=1;};
class AudioRuntime {
    AudioCatalog catalog_;
    std::unique_ptr<AudioOutput> output_;
    std::array<AudioChannel,3> channels_{};
    bool fadeStop_=false,muted_=false;
    int volume_=50;
    void request(unsigned,int kind,int id,bool restart);
public:
    AudioRuntime(std::filesystem::path,std::unique_ptr<AudioOutput>);
    void synchronize(FieldSceneServices&);
    void pause(bool value){output_->pause(value);}
    void setMuted(bool);
    void setVolume(int);
    bool muted() const{return muted_;}
    int volume() const{return volume_;}
    const std::array<AudioChannel,3>& channels() const{return channels_;}
};
#ifdef _WIN32
std::unique_ptr<AudioOutput> createWindowsAudioOutput();
#endif
}
