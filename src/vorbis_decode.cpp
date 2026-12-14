#include "audio_assets.h"
#include <algorithm>
#include <charconv>
#include <cctype>
#include <fstream>
#include <limits>
#include <string_view>
#include <array>
#define STB_VORBIS_NO_STDIO
#define STB_VORBIS_NO_PUSHDATA_API
#include "../third_party/stb/stb_vorbis.c"

namespace seraph {
namespace {
std::optional<AudioLoop> readLoop(stb_vorbis* decoder,std::size_t frames) {
    // The retail preview extracts carry the original mtxs sample interval as Vorbis tags.
    const auto comments=stb_vorbis_get_comment(decoder);
    std::optional<unsigned> start,length;
    constexpr std::string_view startTag="LOOPSTART=",lengthTag="LOOPLENGTH=";
    const auto matches=[](std::string_view comment,std::string_view tag) {
        return comment.size()>=tag.size() && std::equal(tag.begin(),tag.end(),comment.begin(),
            [](char a,unsigned char b){return a==std::toupper(b);});
    };
    for(int i=0;i<comments.comment_list_length;++i) {
        std::string_view comment=comments.comment_list[i];
        const bool isStart=matches(comment,startTag);
        if(!isStart && !matches(comment,lengthTag))continue;
        auto& entry=isStart?start:length;
        comment.remove_prefix(isStart?startTag.size():lengthTag.size());
        unsigned value=0;
        const auto end=comment.data()+comment.size();
        const auto result=std::from_chars(comment.data(),end,value);
        if(entry || result.ec!=std::errc{} || result.ptr!=end)throw Unsupported("Invalid Ogg loop tag");
        entry=value;
    }
    if(!start && !length)return {};
    if(!start || !length || *length==0 || *start>=frames)
        throw Unsupported("Ogg loop interval exceeds decoded audio");
    // The original reader trims the tail only when the tagged end precedes EOF.
    return AudioLoop{*start,unsigned(std::min<std::size_t>(*length,frames-*start))};
}
std::optional<AudioLoop> readImportedLoop(const std::filesystem::path& path,const Bytes& data,std::size_t frames) {
    std::ifstream metadata(path.parent_path().parent_path()/"ffseraph-music-loops.txt");
    std::string header,name;
    unsigned version=0;
    if(!(metadata>>header>>version)||header!="FFSERAPH_MUSIC_LOOPS"||version!=1||
        data.data.size()<27||data.le32(0)!=0x5367674fU)return {};
    const auto clip=path.filename().string();
    std::uint64_t size;
    std::uint32_t serial,checksum,start,end;
    while(metadata>>name>>size>>serial>>checksum>>start>>end) {
        if(name!=clip)continue;
        if(size!=data.data.size()||serial!=data.le32(14)||checksum!=data.le32(22)||
            start>=frames||start>=end)return {};
        return AudioLoop{start,unsigned(std::min<std::size_t>(end-start,frames-start))};
    }
    return {};
}
std::optional<AudioClip> decode(const Bytes& b,const std::atomic<bool>& cancelled) {
    if(cancelled.load())return {};
    if(b.data.size()>std::size_t(INT_MAX))throw Unsupported("Compressed audio exceeds decoder input limit");
    int error=0;std::unique_ptr<stb_vorbis,decltype(&stb_vorbis_close)> decoder(
        stb_vorbis_open_memory(b.data.data(),int(b.data.size()),&error,nullptr),&stb_vorbis_close);
    if(!decoder)throw Unsupported("Original Ogg audio could not be opened");
    const auto info=stb_vorbis_get_info(decoder.get());
    if((info.channels!=1 && info.channels!=2) || info.sample_rate<8000 || info.sample_rate>192000)throw Unsupported("Unsupported Ogg channel/rate");
    AudioClip clip;clip.rate=info.sample_rate;clip.channels=unsigned(info.channels);
    std::array<short,8192> block{};
    while(!cancelled.load()) {
        const auto count=stb_vorbis_get_samples_short_interleaved(decoder.get(),info.channels,block.data(),int(block.size()));
        if(!count) {
            if(stb_vorbis_get_error(decoder.get()) || clip.samples.empty())throw Unsupported("Original Ogg audio decode failed");
            clip.loop=readLoop(decoder.get(),clip.frames());
            return clip;
        }
        if(clip.samples.size()+std::size_t(count)*clip.channels>128U*1024*1024)throw Unsupported("Decoded music exceeds PCM ownership limit");
        clip.samples.insert(clip.samples.end(),block.begin(),block.begin()+std::size_t(count)*clip.channels);
    }
    return {};
}
}
AudioClip decodeVorbis(const Bytes& b) {
    const std::atomic<bool> cancelled{false};
    return std::move(*decode(b,cancelled));
}
std::shared_ptr<const AudioClip> openVorbisStreamFile(const std::filesystem::path& path,const std::atomic<bool>& cancelled) {
    if(cancelled.load())return {};
    auto bytes=Bytes::load(path);
    if(bytes.data.size()>std::size_t(INT_MAX))throw Unsupported("Compressed audio exceeds decoder input limit");
    int error=0;std::unique_ptr<stb_vorbis,decltype(&stb_vorbis_close)> decoder(
        stb_vorbis_open_memory(bytes.data.data(),int(bytes.data.size()),&error,nullptr),&stb_vorbis_close);
    if(!decoder)throw Unsupported("Original Ogg audio could not be opened");
    const auto info=stb_vorbis_get_info(decoder.get());
    if((info.channels!=1 && info.channels!=2) || info.sample_rate<8000 || info.sample_rate>192000)throw Unsupported("Unsupported Ogg channel/rate");
    const auto length=stb_vorbis_stream_length_in_samples(decoder.get());
    if(!length)throw Unsupported("Original Ogg audio has no length");
    AudioClip clip;clip.rate=info.sample_rate;clip.channels=unsigned(info.channels);clip.streamFrames=length;
    clip.loop=readLoop(decoder.get(),clip.streamFrames);
    if(!clip.loop)clip.loop=readImportedLoop(path,bytes,clip.streamFrames);
    clip.encoded=std::make_shared<const std::vector<std::uint8_t>>(std::move(bytes.data));
    return std::make_shared<AudioClip>(std::move(clip));
}
struct AudioStreamCursor::Decoder {
    std::unique_ptr<stb_vorbis,decltype(&stb_vorbis_close)> vorbis{nullptr,&stb_vorbis_close};
    std::vector<std::int16_t> block;
    std::uint64_t start=0,next=0; // block holds frames [start, next)
    std::array<std::int16_t,2> silence{};
};
AudioStreamCursor::AudioStreamCursor(std::shared_ptr<const AudioClip> clip):clip_(std::move(clip)) {
    if(!clip_ || !clip_->streamed())return;
    decoder_=std::make_unique<Decoder>();
    int error=0;
    decoder_->vorbis.reset(stb_vorbis_open_memory(clip_->encoded->data(),int(clip_->encoded->size()),&error,nullptr));
    if(!decoder_->vorbis)throw Unsupported("Original Ogg audio could not be opened");
    decoder_->block.resize(4096*std::size_t(clip_->channels));
}
AudioStreamCursor::~AudioStreamCursor()=default;
AudioStreamCursor::AudioStreamCursor(AudioStreamCursor&&) noexcept=default;
AudioStreamCursor& AudioStreamCursor::operator=(AudioStreamCursor&&) noexcept=default;
const std::int16_t* AudioStreamCursor::frame(std::uint64_t index) {
    const auto& clip=*clip_;
    if(!decoder_)return clip.samples.data()+index*clip.channels;
    auto& d=*decoder_;
    if(index>=d.start && index<d.next)return d.block.data()+(index-d.start)*clip.channels;
    // Within one block ahead: keep decoding in order. Otherwise seek.
    if(index<d.start || index>=d.next+d.block.size()/clip.channels) {
        if(!stb_vorbis_seek(d.vorbis.get(),unsigned(index)))return d.silence.data();
        d.start=d.next=index;
    }
    while(index>=d.next) {
        const int count=stb_vorbis_get_samples_short_interleaved(d.vorbis.get(),int(clip.channels),d.block.data(),int(d.block.size()));
        if(count<=0){d.start=d.next;return d.silence.data();}
        d.start=d.next;d.next+=unsigned(count);
    }
    return d.block.data()+(index-d.start)*clip.channels;
}
std::shared_ptr<const AudioClip> decodeVorbisFile(const std::filesystem::path& path,const std::atomic<bool>& cancelled) {
    if(cancelled.load())return {};
    const auto bytes=Bytes::load(path);
    auto clip=decode(bytes,cancelled);
    if(!clip)return {};
    if(!clip->loop)clip->loop=readImportedLoop(path,bytes,clip->frames());
    return std::make_shared<AudioClip>(std::move(*clip));
}
}
