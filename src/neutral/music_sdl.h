#pragma once
// The device the songs of a module are heard through, by SDL. It asks music.h
// for samples and knows nothing of songs. Without a device the game is silent.
#include "music.h"
#include <SDL.h>
#include <iostream>

namespace seraph::neutral {
class MusicDevice {
public:
    static constexpr unsigned rate=48000;
    // The music must outlive the device.
    explicit MusicDevice(Music& music):music_(music){
        if(SDL_InitSubSystem(SDL_INIT_AUDIO)!=0){say();return;}
        started_=true;
        SDL_AudioSpec want{};
        want.freq=int(rate);want.format=AUDIO_S16SYS;want.channels=2;want.samples=1024;want.callback=fill;want.userdata=&music_;
        device_=SDL_OpenAudioDevice(nullptr,0,&want,nullptr,0);
        if(!device_){say();return;}
        SDL_PauseAudioDevice(device_,0);
    }
    ~MusicDevice(){
        if(device_)SDL_CloseAudioDevice(device_);
        if(started_)SDL_QuitSubSystem(SDL_INIT_AUDIO);
    }
    MusicDevice(const MusicDevice&)=delete;
    MusicDevice& operator=(const MusicDevice&)=delete;
    void pause(bool on){if(device_)SDL_PauseAudioDevice(device_,on?1:0);}
private:
    static void fill(void* music,Uint8* bytes,int length){static_cast<Music*>(music)->mix(reinterpret_cast<std::int16_t*>(bytes),std::size_t(length)/4);}
    static void say(){std::cerr<<"FFSeraph: the songs cannot be heard: "<<SDL_GetError()<<'\n';}
    Music& music_;
    bool started_=false;
    SDL_AudioDeviceID device_=0;
};
}
