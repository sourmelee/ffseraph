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
}
