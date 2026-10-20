#include "audio_assets.h"

namespace seraph {
namespace {
std::vector<bool> flags(const Bytes& b) {
    const auto count=b.be16(0);b.require(2,count);std::vector<bool> out;
    for(unsigned i=0;i<count;++i)out.push_back(b.u8(2+i)!=0);return out;
}
}
AudioCatalog::AudioCatalog(std::filesystem::path root):root_(std::move(root)),
    musicLoops_(flags(Bytes::load(root_/"bgm_loop.dat"))),effectLoops_(flags(Bytes::load(root_/"se_setting.dat"))) {}
bool AudioCatalog::loops(int kind,int id) const {
    if(kind==1)return false;
    const auto& table=kind==0?musicLoops_:effectLoops_;
    // Original music defaults to loop; effects default to one-shot outside their table.
    return id>=0 && std::size_t(id)<table.size()?table[std::size_t(id)]:kind==0;
}
std::filesystem::path AudioCatalog::path(int kind,int id,Soundtrack soundtrack) const {
    if(kind<0 || kind>2 || id<=0)throw Unsupported("Audio clip requires original sound bank and positive ID");
    if(soundtrack==Soundtrack::chiptune && kind!=2) {
        const auto alternate=root_/("sndc"+std::to_string(kind)+"_"+std::to_string(id)+".ogg");
        if(std::filesystem::exists(alternate))return alternate;
    }
    return root_/("snd"+std::to_string(kind)+"_"+std::to_string(id)+".ogg");
}
std::shared_ptr<const AudioClip> AudioCatalog::load(int kind,int id) {
    if(kind==2) {const auto found=effects_.find(id);if(found!=effects_.end())return found->second;}
    auto clip=std::make_shared<AudioClip>(decodeVorbis(Bytes::load(path(kind,id))));
    if(kind==2)effects_[id]=clip;return clip;
}
}
