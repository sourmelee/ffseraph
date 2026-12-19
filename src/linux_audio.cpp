#include "audio_mixer.h"
#include "audio_runtime.h"
#include <SDL.h>

namespace seraph {
// A paused session can coexist with the title. Keep its sample positions
// in its own mixer, even on SDL backends with only one playback device.
class SdlPlayback {
    SDL_AudioDeviceID device_=0;
    AudioMixer* active_=nullptr;
    static void callback(void* user,Uint8* bytes,int length){
        auto* mixer=static_cast<SdlPlayback*>(user)->active_;
        if(mixer)mixer->mix(reinterpret_cast<std::int16_t*>(bytes),std::size_t(length)/4);
        else SDL_memset(bytes,0,length);
    }
public:
    SdlPlayback(){
        SDL_AudioSpec format{};
        format.freq=48000;format.format=AUDIO_S16SYS;format.channels=2;
        format.samples=1024;format.callback=callback;format.userdata=this;
        device_=SDL_OpenAudioDevice(nullptr,0,&format,nullptr,0);
        if(!device_)throw std::runtime_error(SDL_GetError());
    }
    ~SdlPlayback(){SDL_CloseAudioDevice(device_);}
    void select(AudioMixer& mixer,bool paused){
        SDL_LockAudioDevice(device_);
        if(!paused)active_=&mixer;
        else if(active_==&mixer)active_=nullptr;
        const bool idle=!active_;
        SDL_UnlockAudioDevice(device_);
        SDL_PauseAudioDevice(device_,idle);
    }
};
namespace {
class SdlAudio final : public AudioOutput {
    AudioMixer mixer_{48000};
    std::shared_ptr<SdlPlayback> device_;
public:
    explicit SdlAudio(std::shared_ptr<SdlPlayback> device):device_(std::move(device)){pause(false);}
    ~SdlAudio()override{pause(true);}
    void play(unsigned channel,std::shared_ptr<const AudioClip> clip,bool loop)override{mixer_.play(channel,std::move(clip),loop);}
    void stop(unsigned channel)override{mixer_.stop(channel);}
    void gain(unsigned channel,float value)override{mixer_.gain(channel,value);}
    bool playing(unsigned channel)const override{return mixer_.playing(channel);}
    std::uint64_t framesPlayed(unsigned channel)const override{return mixer_.framesPlayed(channel);}
    void pause(bool value)override{device_->select(mixer_,value);}
    void master(float value)override{mixer_.master(value);}
};
}
std::unique_ptr<AudioOutput> createLinuxAudioOutput(std::shared_ptr<SdlPlayback>& device){
    if(!device)device=std::make_shared<SdlPlayback>();
    return std::make_unique<SdlAudio>(device);
}
}
