#include "audio_mixer.h"
#include "audio_runtime.h"
#include <SDL.h>

namespace seraph {
namespace {
// SDL is only a sink: the shared AudioMixer makes every sample.
class SdlAudio final : public AudioOutput {
    AudioMixer mixer_{48000};
    SDL_AudioDeviceID device_=0;
    static void callback(void* user,Uint8* bytes,int length){
        static_cast<SdlAudio*>(user)->mixer_.mix(reinterpret_cast<std::int16_t*>(bytes),std::size_t(length)/4);
    }
public:
    SdlAudio(){
        SDL_AudioSpec format{};
        format.freq=int(mixer_.outputRate());format.format=AUDIO_S16SYS;format.channels=2;
        format.samples=1024;format.callback=callback;format.userdata=this;
        device_=SDL_OpenAudioDevice(nullptr,0,&format,nullptr,0);
        if(!device_)throw std::runtime_error(SDL_GetError());
        pause(false);
    }
    ~SdlAudio()override{SDL_CloseAudioDevice(device_);}
    void play(unsigned channel,std::shared_ptr<const AudioClip> clip,bool loop)override{mixer_.play(channel,std::move(clip),loop);}
    void stop(unsigned channel)override{mixer_.stop(channel);}
    void gain(unsigned channel,float value)override{mixer_.gain(channel,value);}
    bool playing(unsigned channel)const override{return mixer_.playing(channel);}
    std::uint64_t framesPlayed(unsigned channel)const override{return mixer_.framesPlayed(channel);}
    void pause(bool value)override{SDL_PauseAudioDevice(device_,value);}
    void master(float value)override{mixer_.master(value);}
};
}
std::unique_ptr<AudioOutput> createLinuxAudioOutput(){return std::make_unique<SdlAudio>();}
}
