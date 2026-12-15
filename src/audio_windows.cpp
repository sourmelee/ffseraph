#define NOMINMAX
#include <windows.h>
#include <xaudio2.h>
#include <wrl/client.h>
#include "audio_mixer.h"
#include "audio_runtime.h"
#include <array>

namespace seraph {
namespace {
void checked(HRESULT result,const char* message) {if(FAILED(result))throw std::runtime_error(std::string(message)+" ("+std::to_string(unsigned(result))+")");}
// XAudio2 is only a sink: one 48 kHz stereo source voice that the shared
// AudioMixer refills whenever a block finishes (milestone G3, H5).
class WindowsAudio final:public AudioOutput,private IXAudio2VoiceCallback {
    static constexpr UINT32 blockFrames=1024;
    static constexpr unsigned blockCount=3;
    AudioMixer mixer_{48000};
    std::array<std::array<std::int16_t,2*blockFrames>,blockCount> blocks_{};
    unsigned nextBlock_=0;
    Microsoft::WRL::ComPtr<IXAudio2> engine_;
    IXAudio2MasteringVoice* master_=nullptr;
    IXAudio2SourceVoice* voice_=nullptr;
    bool com_=false;
    // Runs on the XAudio2 thread (or before Start()).
    void submit() {
        auto& block=blocks_[nextBlock_];nextBlock_=(nextBlock_+1)%blockCount;
        mixer_.mix(block.data(),blockFrames);
        XAUDIO2_BUFFER buffer{};buffer.AudioBytes=UINT32(sizeof(block));buffer.pAudioData=reinterpret_cast<const BYTE*>(block.data());
        voice_->SubmitSourceBuffer(&buffer);
    }
    void STDMETHODCALLTYPE OnBufferEnd(void*) noexcept override {submit();}
    void STDMETHODCALLTYPE OnVoiceProcessingPassStart(UINT32) noexcept override {}
    void STDMETHODCALLTYPE OnVoiceProcessingPassEnd() noexcept override {}
    void STDMETHODCALLTYPE OnStreamEnd() noexcept override {}
    void STDMETHODCALLTYPE OnBufferStart(void*) noexcept override {}
    void STDMETHODCALLTYPE OnLoopEnd(void*) noexcept override {}
    void STDMETHODCALLTYPE OnVoiceError(void*,HRESULT) noexcept override {}
    void release() {
        if(voice_){voice_->DestroyVoice();voice_=nullptr;} // Waits for a running callback.
        if(master_){master_->DestroyVoice();master_=nullptr;}
        engine_.Reset();if(com_)CoUninitialize();com_=false;
    }
public:
    WindowsAudio() {
        const auto result=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
        if(FAILED(result) && result!=RPC_E_CHANGED_MODE)checked(result,"Audio COM initialization failed");com_=SUCCEEDED(result);
        try {
            checked(XAudio2Create(engine_.GetAddressOf(),0,XAUDIO2_DEFAULT_PROCESSOR),"Windows audio engine unavailable");
            checked(engine_->CreateMasteringVoice(&master_),"Windows audio output unavailable");
            WAVEFORMATEX format{};format.wFormatTag=WAVE_FORMAT_PCM;format.nChannels=2;format.nSamplesPerSec=mixer_.outputRate();
            format.wBitsPerSample=16;format.nBlockAlign=4;format.nAvgBytesPerSec=format.nSamplesPerSec*format.nBlockAlign;
            checked(engine_->CreateSourceVoice(&voice_,&format,0,XAUDIO2_DEFAULT_FREQ_RATIO,this),"Audio voice creation failed");
            for(unsigned i=0;i<blockCount;++i)submit();
            checked(voice_->Start(),"Audio voice start failed");
        }
        catch(...) {release();throw;}
    }
    ~WindowsAudio() override {release();}
    void play(unsigned n,std::shared_ptr<const AudioClip> clip,bool loop) override {mixer_.play(n,std::move(clip),loop);}
    void stop(unsigned n) override {mixer_.stop(n);}
    void gain(unsigned n,float value) override {mixer_.gain(n,value);}
    bool playing(unsigned n) const override {return mixer_.playing(n);}
    std::uint64_t framesPlayed(unsigned n) const override {return mixer_.framesPlayed(n);}
    void pause(bool value) override {if(value)engine_->StopEngine();else checked(engine_->StartEngine(),"Audio engine resume failed");}
    void master(float value) override {mixer_.master(value);}
};
}
std::unique_ptr<AudioOutput> createWindowsAudioOutput(){return std::make_unique<WindowsAudio>();}
}
