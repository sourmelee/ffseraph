#pragma once
#include "audio_runtime.h"
#include <stdexcept>
struct TestAudioOutput:seraph::AudioOutput {
    struct Voice {std::shared_ptr<const seraph::AudioClip> clip;bool loop=false;float volume=1;};
    std::array<Voice,3> voices{};unsigned plays=0,stops=0;bool paused=false;float masterVolume=1;
    std::vector<std::pair<unsigned,std::size_t>> submissions;
    void play(unsigned n,std::shared_ptr<const seraph::AudioClip> clip,bool loop) override {
        if(!clip || !clip->frames())throw std::runtime_error("Empty PCM submitted");
        submissions.push_back({n,clip->frames()});voices.at(n)={std::move(clip),loop,1};++plays;
    }
    void stop(unsigned n) override{voices.at(n).clip.reset();++stops;}
    void gain(unsigned n,float value) override{voices.at(n).volume=value;}
    bool playing(unsigned n) const override{return bool(voices.at(n).clip);}
    std::uint64_t framesPlayed(unsigned) const override{return 0;}
    void pause(bool value) override{paused=value;}
    void master(float value) override{masterVolume=value;}
};
