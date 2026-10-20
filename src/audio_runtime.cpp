#include "audio_runtime.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace seraph {
AudioFadeStep advanceAudioFade(FieldBgmFade& fade,int volume) {
    AudioFadeStep result;if(fade.mode==-1)return result;
    fade.elapsed=fieldCalculate(fade.elapsed,1,1);int numerator=fade.elapsed;
    if(fade.mode==1) {
        if(fade.duration<=fade.elapsed){fade.mode=-1;result.complete=true;return result;}
    } else {
        numerator=fieldCalculate(fade.duration,2,fade.elapsed);
        if(numerator==0 || fade.duration<fade.elapsed) {
            result.stop=fade.mode==0;fade.mode=-1;result.complete=true;return result;
        }
    }
    float gain=((float(numerator)/float(fade.duration))*float(volume))/100.0f;
    // ARM's default invalid-operation NaN is positive; x86 uses a negative NaN.
    if(std::isnan(gain)){const std::uint32_t bits=0x7fc00000U;std::memcpy(&gain,&bits,4);}
    result.gain=gain;return result;
}
AudioRuntime::AudioRuntime(std::filesystem::path root,std::unique_ptr<AudioOutput> output)
    :catalog_(std::move(root)),output_(std::move(output)) {
    if(!output_)throw Unsupported("Audio requires a playback output owner");output_->master(float(volume_)/100);
}
void AudioRuntime::request(unsigned channel,int kind,int id,bool restart) {
    auto& state=channels_.at(channel);
    if(id==0 || kind==-1) {output_->stop(channel);state.kind=-1;state.id=0;state.loop=false;++state.stops;return;}
    if(channel==0 && kind==state.kind && id==state.id && !restart)return;
    // Decode before changing the live channel so a missing file cannot discard its owner.
    const auto clip=catalog_.load(kind,id);const bool loop=catalog_.loops(kind,id);
    output_->play(channel,clip,loop);output_->gain(channel,1);
    state.kind=kind;state.id=id;state.loop=loop;state.gain=1;++state.starts;
}
void AudioRuntime::synchronize(FieldSceneServices& scene) {
    const bool newBgm=scene.soundReservation && scene.soundReservation->pending;
    if(newBgm) {
        auto& r=*scene.soundReservation;
        const auto starts=channels_[0].starts;
        request(0,r.mode,r.id,r.restart.value_or(false));r.pending=false;fadeStop_=false;
        if(channels_[0].starts!=starts && scene.bgmFade)scene.bgmFade->mode=-1; // Original Play cancels a previous fade.
    } else if(fadeStop_) {request(0,-1,0,true);fadeStop_=false;}
    for(unsigned channel=1;channel<3;++channel) {
        auto& r=channel==1?scene.soundEffectReservation:scene.secondarySoundEffectReservation;
        if(r && r->pending) {request(channel,r->kind,r->id,true);r->pending=false;}
    }
    scene.playingBgm=channels_[0].kind==0?channels_[0].id:0;
    if(scene.bgmFade) {
        const auto step=advanceAudioFade(*scene.bgmFade);
        if(step.gain) {output_->gain(0,*step.gain);channels_[0].gain=*step.gain;}
        if(step.stop)fadeStop_=true; // Original fade reserves a stop for the next sound update.
    }
}
void AudioRuntime::setMuted(bool value){muted_=value;output_->master(muted_?0:float(volume_)/100);}
void AudioRuntime::setVolume(int value){volume_=std::clamp(value,0,100);output_->master(muted_?0:float(volume_)/100);}
}
