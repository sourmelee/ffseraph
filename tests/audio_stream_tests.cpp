// Streamed music must produce exactly the samples of a full decode,
// including after loop seeks (milestone G3).
//   seraph_audio_stream_tests <fixtures-dir>                synthetic clips
//   seraph_audio_stream_tests --retail <game-data-dir>      every music clip
#include "audio_assets.h"
#include <atomic>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace seraph;
namespace fs=std::filesystem;
namespace {
void check(bool condition,const std::string& reason){if(!condition)throw std::runtime_error(reason);}
bool same(const AudioClip& full,AudioStreamCursor& cursor,std::uint64_t frame){
    return std::memcmp(full.samples.data()+frame*full.channels,cursor.frame(frame),full.channels*sizeof(std::int16_t))==0;
}
// Compares one file; returns the frames compared.
std::uint64_t compare(const fs::path& file,bool exhaustive){
    const std::atomic<bool> cancelled{false};
    const auto full=decodeVorbisFile(file,cancelled);
    const auto stream=openVorbisStreamFile(file,cancelled);
    const auto name=file.filename().string();
    check(stream->streamed()&&stream->samples.empty(),name+": stream holds PCM");
    check(stream->rate==full->rate&&stream->channels==full->channels,name+": format differs");
    check(stream->frames()==full->frames(),name+": length "+std::to_string(stream->frames())+" vs "+std::to_string(full->frames()));
    check(bool(stream->loop)==bool(full->loop),name+": loop presence differs");
    if(full->loop)check(stream->loop->start==full->loop->start&&stream->loop->length==full->loop->length,name+": loop differs");
    check(stream->bytes()==fs::file_size(file),name+": stream memory is not the compressed size");
    const auto frames=full->frames();std::uint64_t compared=0;
    // 1. Sequential playback.
    AudioStreamCursor sequential(stream);
    for(std::uint64_t i=0;i<frames;i+=exhaustive?1:7,++compared)check(same(*full,sequential,i),name+": sequential frame "+std::to_string(i));
    // 2. Looping as an output plays it: to the loop end, back to the start, twice.
    AudioStreamCursor looping(stream);
    const std::uint64_t start=full->loop?full->loop->start:0,end=full->loop?start+full->loop->length:frames;
    for(int pass=0;pass<3;++pass)
        for(std::uint64_t i=pass?start:0;i<end;i+=pass?3:11,++compared)check(same(*full,looping,i),name+": loop pass "+std::to_string(pass)+" frame "+std::to_string(i));
    // 3. Scattered jumps (deterministic).
    AudioStreamCursor jumping(stream);std::uint64_t x=0x9e3779b97f4a7c15ULL^frames;
    for(int i=0;i<64;++i,++compared){x=x*6364136223846793005ULL+1442695040888963407ULL;const auto at=(x>>17)%frames;
        check(same(*full,jumping,at),name+": jump to frame "+std::to_string(at));}
    return compared;
}
}

int main(int argc,char** argv){
    try{
        if(argc==3&&std::string(argv[1])=="--retail"){
            unsigned files=0;std::uint64_t frames=0;
            for(const auto& e:fs::directory_iterator(argv[2])){
                const auto name=e.path().filename().string();
                if(e.path().extension()!=".ogg"||(name.rfind("snd0_",0)!=0&&name.rfind("sndc0_",0)!=0))continue;
                frames+=compare(e.path(),false);++files;
            }
            check(files>=80,"Fewer music clips than the retail extract holds");
            std::cout<<files<<" retail music clips stream identically ("<<frames<<" frames compared)\n";
            return 0;
        }
        check(argc==2,"usage: seraph_audio_stream_tests <fixtures-dir> | --retail <game-data-dir>");
        std::uint64_t frames=0;
        for(const char* name:{"audio_stream_synthetic.ogg","audio_stream_mono.ogg"})frames+=compare(fs::path(argv[1])/name,true);
        std::cout<<"synthetic streams match full decodes ("<<frames<<" frames compared)\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
