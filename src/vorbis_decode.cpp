#include "audio_assets.h"
#include <cstdlib>
#include <limits>
#define STB_VORBIS_NO_STDIO
#define STB_VORBIS_NO_PUSHDATA_API
#include "../third_party/stb/stb_vorbis.c"

namespace seraph {
AudioClip decodeVorbis(const Bytes& b) {
    if(b.data.size()>std::size_t(INT_MAX))throw Unsupported("Compressed audio exceeds decoder input limit");
    short* pcm=nullptr;int channels=0,rate=0;
    const int frames=stb_vorbis_decode_memory(b.data.data(),int(b.data.size()),&channels,&rate,&pcm);
    std::unique_ptr<short,decltype(&std::free)> owned(pcm,&std::free);
    if(frames<=0 || !pcm || (channels!=1 && channels!=2) || rate<8000 || rate>192000)
        throw Unsupported("Original Ogg audio could not be decoded");
    AudioClip result;result.rate=unsigned(rate);result.channels=unsigned(channels);
    result.samples.assign(pcm,pcm+std::size_t(frames)*unsigned(channels));return result;
}
std::shared_ptr<const AudioClip> decodeVorbisCancellable(const Bytes& b,const std::atomic<bool>& cancelled) {
    if(cancelled.load())return {};
    if(b.data.size()>std::size_t(INT_MAX))throw Unsupported("Compressed audio exceeds decoder input limit");
    int error=0;std::unique_ptr<stb_vorbis,decltype(&stb_vorbis_close)> decoder(
        stb_vorbis_open_memory(b.data.data(),int(b.data.size()),&error,nullptr),&stb_vorbis_close);
    if(!decoder)throw Unsupported("Original Ogg audio could not be opened");
    const auto info=stb_vorbis_get_info(decoder.get());
    if((info.channels!=1 && info.channels!=2) || info.sample_rate<8000 || info.sample_rate>192000)throw Unsupported("Unsupported Ogg channel/rate");
    auto clip=std::make_shared<AudioClip>();clip->rate=info.sample_rate;clip->channels=unsigned(info.channels);
    std::array<short,8192> block{};
    while(!cancelled.load()) {
        const auto count=stb_vorbis_get_samples_short_interleaved(decoder.get(),info.channels,block.data(),int(block.size()));
        if(!count) {
            if(stb_vorbis_get_error(decoder.get()) || clip->samples.empty())throw Unsupported("Original Ogg audio decode failed");
            return clip;
        }
        if(clip->samples.size()+std::size_t(count)*clip->channels>128U*1024*1024)throw Unsupported("Decoded music exceeds PCM ownership limit");
        clip->samples.insert(clip->samples.end(),block.begin(),block.begin()+std::size_t(count)*clip->channels);
    }
    return {};
}
}
