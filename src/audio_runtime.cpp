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
AudioRuntime::AudioRuntime(std::filesystem::path root,std::unique_ptr<AudioOutput> output,std::unique_ptr<MusicLoader> music)
    :catalog_(std::move(root)),output_(std::move(output)),music_(music?std::move(music):createBackgroundMusicLoader()) {
    if(!output_)throw Unsupported("Audio requires a playback output owner");output_->master(float(volume_)/100);
}
void AudioRuntime::request(unsigned channel,int kind,int id,bool restart) {
    auto& state=channels_.at(channel);
    if(id==0 || kind==-1) {output_->stop(channel);state.kind=-1;state.id=0;state.loop=false;state.file.clear();++state.stops;return;}
    if(channel==0 && kind==state.kind && id==state.id && !restart)return;
    // Decode before changing the live channel so a missing file cannot discard its owner.
    const auto clip=catalog_.load(kind,id);const bool loop=catalog_.loops(kind,id);
    output_->play(channel,clip,loop);const float gain=float(seVolume_)/100;output_->gain(channel,gain);
    state.kind=kind;state.id=id;state.loop=loop;state.gain=gain;++state.starts;
}
bool AudioRuntime::requestMusic(int kind,int id,bool restart) {
    warning_.clear();
    if(id==0 || kind==-1){pendingMusic_.reset();music_->cancel();request(0,kind,id,true);return false;}
    const auto file=catalog_.path(kind,id,soundtrack_);const auto& current=channels_[0];
    if(!restart && kind==current.kind && id==current.id && file==current.file){pendingMusic_.reset();music_->cancel();return false;}
    pendingMusic_=PendingMusic{kind,id,file};music_->request(file);return true;
}
bool AudioRuntime::pump(FieldSceneServices* playbackOwner) {
    if(!pendingMusic_ || fadeStop_)return false;
    const auto result=music_->poll(pendingMusic_->file);
    if(result.state==MusicLoadState::waiting)return false;
    if(result.state==MusicLoadState::failed){warning_=result.error;pendingMusic_.reset();return true;}
    const auto ready=*pendingMusic_;const bool loop=catalog_.loops(ready.kind,ready.id);
    const float gain=musicGain_*(float(bgmVolume_)/100);output_->play(0,result.clip,loop);output_->gain(0,gain);
    auto& state=channels_[0];state.kind=ready.kind;state.id=ready.id;state.file=ready.file;state.loop=loop;state.gain=gain;++state.starts;
    if(playbackOwner)playbackOwner->playingBgm=ready.kind==0?ready.id:0;
    pendingMusic_.reset();
    const auto other=catalog_.path(ready.kind,ready.id,soundtrack_==Soundtrack::original?Soundtrack::chiptune:Soundtrack::original);
    if(other!=ready.file)music_->prefetch(other);
    return true;
}
void AudioRuntime::setSoundtrack(Soundtrack value) {
    if(soundtrack_==value)return;soundtrack_=value;
    if(fadeStop_)return;
    if(pendingMusic_){const auto wanted=*pendingMusic_;requestMusic(wanted.kind,wanted.id,false);}
    else if(channels_[0].id>0 && output_->playing(0))requestMusic(channels_[0].kind,channels_[0].id,false);
}
void AudioRuntime::synchronize(FieldSceneServices& scene) {
    const bool newBgm=scene.soundReservation && scene.soundReservation->pending;
    if(newBgm) {
        auto& r=*scene.soundReservation;
        fadeStop_=false;
        if(requestMusic(r.mode,r.id,r.restart.value_or(false))) {
            musicGain_=1;
            if(scene.bgmFade)scene.bgmFade->mode=-1; // Accept the logical request once; decoder readiness cannot retick this state.
        }
        r.pending=false;
    } else if(fadeStop_) {requestMusic(-1,0,true);fadeStop_=false;}
    pump(&scene);
    for(unsigned channel=1;channel<3;++channel) {
        auto& r=channel==1?scene.soundEffectReservation:scene.secondarySoundEffectReservation;
        if(r && r->pending) {request(channel,r->kind,r->id,true);r->pending=false;}
    }
    scene.playingBgm=channels_[0].kind==0?channels_[0].id:0;
    if(scene.bgmFade) {
        const auto step=advanceAudioFade(*scene.bgmFade);
        if(step.gain) {musicGain_=*step.gain;const float gain=musicGain_*(float(bgmVolume_)/100);output_->gain(0,gain);channels_[0].gain=gain;}
        if(step.stop)fadeStop_=true; // Original fade reserves a stop for the next sound update.
    }
}
void AudioRuntime::battlePauseCue() {
    // BattleScene stops the secondary effect and reserves SE 10 on the primary channel.
    request(2,-1,0,true);
    request(1,2,10,true);
}
void AudioRuntime::setMuted(bool value){muted_=value;output_->master(muted_?0:float(volume_)/100);}
void AudioRuntime::setVolume(int value){volume_=std::clamp(value,0,100);output_->master(muted_?0:float(volume_)/100);}
void AudioRuntime::setCategoryVolumes(int bgm,int se){
    bgm=std::clamp(bgm,0,100);se=std::clamp(se,0,100);if(bgm==bgmVolume_&&se==seVolume_)return;
    bgmVolume_=bgm;seVolume_=se;channels_[0].gain=musicGain_*(float(bgm)/100);output_->gain(0,channels_[0].gain);
    for(unsigned i=1;i<3;++i){channels_[i].gain=float(se)/100;output_->gain(i,channels_[i].gain);}
}
}
