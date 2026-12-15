#include "audio_mixer.h"
#include <algorithm>
#include <cmath>

namespace seraph {
AudioMixer::AudioMixer(unsigned outputRate):rate_(outputRate) {
    if(!rate_)throw Unsupported("Audio output rate must be positive");
}
// The interval a looping voice repeats; the whole clip without loop tags.
std::uint64_t AudioMixer::Voice::begin() const {return loop&&clip->loop?clip->loop->start:0;}
std::uint64_t AudioMixer::Voice::end() const {
    return clip->loop?std::uint64_t(clip->loop->start)+clip->loop->length:clip->frames();
}
void AudioMixer::Voice::fetch(std::uint64_t index,std::array<float,2>& out) {
    const auto* sample=cursor->frame(index);
    out[0]=sample[0];out[1]=sample[clip->channels==2];
}
// Brings `current` to `frame` and `next` to the frame after it. In steady
// playback each source frame is decoded once, in order; a loop costs one seek.
void AudioMixer::Voice::load() {
    if(held!=frame){
        if(held!=UINT64_MAX&&(held+1==frame||(loop&&frame==begin()&&held+1==end())))current=next;
        else fetch(frame,current);
        held=frame;
        const auto after=frame+1<end()?frame+1:(loop?begin():frame);
        fetch(after,next);
    }
}
void AudioMixer::play(unsigned voice,std::shared_ptr<const AudioClip> clip,bool loop) {
    if(voice>=voiceCount)throw Unsupported("Audio voice out of range");
    if(!clip||!clip->frames()||!clip->rate||(clip->channels!=1&&clip->channels!=2))
        throw Unsupported("Unsupported PCM format for the audio mixer");
    if(clip->loop&&(!clip->loop->length||std::uint64_t(clip->loop->start)+clip->loop->length>clip->frames()))
        throw Unsupported("Music loop exceeds its samples");
    Voice fresh;
    fresh.cursor.emplace(clip); // Opens the decoder outside the lock.
    fresh.clip=std::move(clip);fresh.loop=loop;
    {
        std::lock_guard lock(mutex_);
        fresh.gain=voices_[voice].gain;
        std::swap(voices_[voice],fresh);
    } // The replaced voice's decoder closes outside the lock.
}
void AudioMixer::stop(unsigned voice) {
    std::optional<AudioStreamCursor> released;
    std::shared_ptr<const AudioClip> clip;
    {
        std::lock_guard lock(mutex_);
        auto& v=voices_.at(voice);
        released=std::move(v.cursor);clip=std::move(v.clip);
        v.cursor.reset();v.clip.reset();
    } // The decoder closes outside the lock.
}
void AudioMixer::gain(unsigned voice,float value) {
    if(!std::isfinite(value)||value<0)throw Unsupported("Audio gain must be finite and non-negative");
    std::lock_guard lock(mutex_);voices_.at(voice).gain=value;
}
void AudioMixer::master(float value) {
    if(!std::isfinite(value)||value<0)throw Unsupported("Audio master gain must be finite and non-negative");
    std::lock_guard lock(mutex_);master_=value;
}
bool AudioMixer::playing(unsigned voice) const {std::lock_guard lock(mutex_);return bool(voices_.at(voice).clip);}
std::uint64_t AudioMixer::framesPlayed(unsigned voice) const {std::lock_guard lock(mutex_);return voices_.at(voice).played;}
void AudioMixer::mix(std::int16_t* stereo,std::size_t frames) {
    std::lock_guard lock(mutex_);
    std::fill(stereo,stereo+2*frames,std::int16_t(0));
    std::array<float,2> sum{};
    for(std::size_t i=0;i<frames;++i){
        sum={0,0};
        for(auto& v:voices_){
            if(!v.clip)continue;
            if(v.frame>=v.end()){ // A clip with no remaining frames.
                v.clip.reset();v.cursor.reset();continue;
            }
            v.load();
            const float t=float(v.phase)/float(rate_);
            sum[0]+=(v.current[0]+(v.next[0]-v.current[0])*t)*v.gain;
            sum[1]+=(v.current[1]+(v.next[1]-v.current[1])*t)*v.gain;
            v.phase+=v.clip->rate;
            while(v.phase>=rate_){
                v.phase-=rate_;++v.frame;++v.played;
                if(v.frame>=v.end()){
                    if(!v.loop){v.clip.reset();v.cursor.reset();break;}
                    v.frame=v.begin();
                }
            }
        }
        stereo[2*i]=std::int16_t(std::clamp(sum[0]*master_,-32768.f,32767.f));
        stereo[2*i+1]=std::int16_t(std::clamp(sum[1]*master_,-32768.f,32767.f));
    }
}
}
