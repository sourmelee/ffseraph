#define NOMINMAX
#include <windows.h>
#include <xaudio2.h>
#include <wrl/client.h>
#include "audio_runtime.h"
#include <cmath>

namespace seraph {
namespace {
void checked(HRESULT result,const char* message) {if(FAILED(result))throw std::runtime_error(std::string(message)+" ("+std::to_string(unsigned(result))+")");}
class WindowsAudio final:public AudioOutput {
    Microsoft::WRL::ComPtr<IXAudio2> engine_;
    IXAudio2MasteringVoice* master_=nullptr;
    std::array<IXAudio2SourceVoice*,3> voices_{};
    std::array<std::shared_ptr<const AudioClip>,3> clips_{};
    bool com_=false;
public:
    WindowsAudio() {
        const auto result=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
        if(FAILED(result) && result!=RPC_E_CHANGED_MODE)checked(result,"Audio COM initialization failed");com_=SUCCEEDED(result);
        try {checked(XAudio2Create(engine_.GetAddressOf(),0,XAUDIO2_DEFAULT_PROCESSOR),"Windows audio engine unavailable");
            checked(engine_->CreateMasteringVoice(&master_),"Windows audio output unavailable");}
        catch(...) {engine_.Reset();if(com_)CoUninitialize();throw;}
    }
    ~WindowsAudio() override {
        for(unsigned i=0;i<3;++i)stop(i);
        if(master_)master_->DestroyVoice();engine_.Reset();if(com_)CoUninitialize();
    }
    void play(unsigned n,std::shared_ptr<const AudioClip> clip,bool loop) override {
        if(n>=3 || !clip || !clip->frames() || clip->samples.size()>UINT32_MAX/2)throw Unsupported("Invalid Windows audio clip");
        if(clip->streamed())throw Unsupported("Windows audio plays decoded PCM; use the decoding music loader");
        WAVEFORMATEX format{};format.wFormatTag=WAVE_FORMAT_PCM;format.nChannels=WORD(clip->channels);format.nSamplesPerSec=clip->rate;
        format.wBitsPerSample=16;format.nBlockAlign=WORD(2*clip->channels);format.nAvgBytesPerSec=format.nSamplesPerSec*format.nBlockAlign;
        XAUDIO2_BUFFER buffer{};buffer.AudioBytes=UINT32(clip->samples.size()*2);buffer.pAudioData=reinterpret_cast<const BYTE*>(clip->samples.data());
        buffer.Flags=XAUDIO2_END_OF_STREAM;buffer.LoopCount=loop?XAUDIO2_LOOP_INFINITE:0;
        if(clip->loop) {
            const auto [start,length]=*clip->loop;
            if(!length || start>=clip->frames() || length>clip->frames()-start)
                throw Unsupported("Invalid Windows audio loop interval");
            // Play the intro once and skip the tail beyond the original loop end.
            buffer.PlayLength=start+length;
            if(loop){buffer.LoopBegin=start;buffer.LoopLength=length;}
        }
        IXAudio2SourceVoice* fresh=nullptr;checked(engine_->CreateSourceVoice(&fresh,&format),"Audio voice creation failed");
        try {checked(fresh->SubmitSourceBuffer(&buffer),"Audio buffer submission failed");stop(n);checked(fresh->Start(),"Audio voice start failed");}
        catch(...) {fresh->DestroyVoice();throw;}
        voices_[n]=fresh;clips_[n]=std::move(clip);
    }
    void stop(unsigned n) override {auto& voice=voices_.at(n);if(voice){voice->DestroyVoice();voice=nullptr;}clips_.at(n).reset();}
    void gain(unsigned n,float value) override {
        if(!std::isfinite(value) || value<0 || value>XAUDIO2_MAX_VOLUME_LEVEL)throw Unsupported("Audio gain outside Windows voice range");
        if(voices_.at(n))checked(voices_[n]->SetVolume(value),"Audio volume update failed");
    }
    bool playing(unsigned n) const override {XAUDIO2_VOICE_STATE state{};if(voices_.at(n))voices_[n]->GetState(&state,XAUDIO2_VOICE_NOSAMPLESPLAYED);return state.BuffersQueued!=0;}
    std::uint64_t framesPlayed(unsigned n) const override {XAUDIO2_VOICE_STATE state{};if(voices_.at(n))voices_[n]->GetState(&state);return state.SamplesPlayed;}
    void pause(bool value) override {if(value)engine_->StopEngine();else checked(engine_->StartEngine(),"Audio engine resume failed");}
    void master(float value) override {checked(master_->SetVolume(value),"Audio master volume update failed");}
};
}
std::unique_ptr<AudioOutput> createWindowsAudioOutput(){return std::make_unique<WindowsAudio>();}
}
