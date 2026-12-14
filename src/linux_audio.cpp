#include "audio_runtime.h"
#include <SDL.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>

namespace seraph {
namespace {
class SdlAudio final : public AudioOutput {
    struct Voice {
        std::shared_ptr<const AudioClip> clip;
        std::optional<AudioStreamCursor> cursor; // Reads decoded and streamed clips alike.
        std::uint64_t samplePosition=0,played=0;
        bool loop=false;
        float gain=1;
    };
    static constexpr int outputRate=48000;
    SDL_AudioDeviceID device_=0;
    std::array<Voice,3> voices_{};
    float master_=1;
    struct Lock {
        SDL_AudioDeviceID device;
        explicit Lock(SDL_AudioDeviceID id):device(id){SDL_LockAudioDevice(device);}
        ~Lock(){SDL_UnlockAudioDevice(device);}
    };

    static void callback(void* user,Uint8* bytes,int length){
        static_cast<SdlAudio*>(user)->mix(reinterpret_cast<std::int16_t*>(bytes),length/4);
    }
    void mix(std::int16_t* dest,int count){
        for(int i=0;i<count;++i){
            float left=0,right=0;
            for(auto& voice:voices_){
                if(!voice.clip)continue;
                const auto& clip=*voice.clip;
                const auto frames=clip.frames();
                const auto interval=voice.loop?clip.loop:std::nullopt;
                const auto end=interval?std::size_t(interval->start)+interval->length:frames;
                auto frame=voice.samplePosition/outputRate;
                if(frame>=end){
                    if(!voice.loop){voice.clip.reset();voice.cursor.reset();continue;}
                    const std::uint64_t start=interval?interval->start:0;
                    const std::uint64_t length=(end-start)*outputRate;
                    voice.samplePosition=start*outputRate+(voice.samplePosition-end*outputRate)%length;
                    frame=voice.samplePosition/outputRate;
                }
                const auto* sample=voice.cursor->frame(frame);
                left+=sample[0]*voice.gain;
                right+=sample[clip.channels==2]*voice.gain;
                voice.samplePosition+=clip.rate;
                voice.played+=clip.rate;
            }
            dest[2*i]=std::int16_t(std::clamp(left*master_,-32768.f,32767.f));
            dest[2*i+1]=std::int16_t(std::clamp(right*master_,-32768.f,32767.f));
        }
    }
public:
    SdlAudio(){
        SDL_AudioSpec format{};
        format.freq=outputRate;format.format=AUDIO_S16SYS;format.channels=2;
        format.samples=1024;format.callback=callback;format.userdata=this;
        device_=SDL_OpenAudioDevice(nullptr,0,&format,nullptr,0);
        if(!device_)throw std::runtime_error(SDL_GetError());
        pause(false);
    }
    ~SdlAudio()override{SDL_CloseAudioDevice(device_);}
    void play(unsigned channel,std::shared_ptr<const AudioClip> clip,bool loop)override{
        if(!clip||!clip->frames()||!clip->rate||(clip->channels!=1&&clip->channels!=2))
            throw std::runtime_error("Unsupported PCM format for SDL audio");
        if(clip->loop&&(!clip->loop->length||std::uint64_t(clip->loop->start)+clip->loop->length>clip->frames()))
            throw std::runtime_error("Music loop exceeds its decoded samples");
        // Open the decoder before taking the device lock.
        AudioStreamCursor cursor(clip);
        Lock lock(device_);
        auto& voice=voices_.at(channel);
        voice.clip=std::move(clip);voice.cursor.emplace(std::move(cursor));voice.samplePosition=voice.played=0;voice.loop=loop;
    }
    void stop(unsigned channel)override{Lock lock(device_);voices_.at(channel).clip.reset();voices_.at(channel).cursor.reset();}
    void gain(unsigned channel,float value)override{Lock lock(device_);voices_.at(channel).gain=value;}
    bool playing(unsigned channel)const override{Lock lock(device_);return bool(voices_.at(channel).clip);}
    std::uint64_t framesPlayed(unsigned channel)const override{Lock lock(device_);return voices_.at(channel).played/outputRate;}
    void pause(bool value)override{SDL_PauseAudioDevice(device_,value);}
    void master(float value)override{Lock lock(device_);master_=value;}
};
}
std::unique_ptr<AudioOutput> createLinuxAudioOutput(){return std::make_unique<SdlAudio>();}
}
