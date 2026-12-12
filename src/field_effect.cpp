#include "field_effect.h"
#include <algorithm>
#include <limits>

namespace seraph {
namespace {
int s16(const Bytes& b,std::size_t p) {const auto n=b.u8(p)|(unsigned(b.u8(p+1))<<8);return n<32768 ? int(n) : int(n)-65536;}
std::int32_t s32(const Bytes& b,std::size_t p) {const auto n=b.le32(p);return n<0x80000000U ? std::int32_t(n) : std::int32_t(std::int64_t(n)-0x100000000LL);}
std::array<std::size_t,2> range(const Bytes& b,std::size_t lo,std::size_t hi,unsigned id) {
    if(hi<lo || hi-lo<4) throw std::runtime_error("Missing effect archive table");
    const auto count=b.le32(lo);
    if(count>(hi-lo-4)/4 || id>=count) throw std::runtime_error("Effect index outside archive table");
    const auto start=b.le32(lo+4+std::size_t(id)*4);
    const auto end=id+1<count ? b.le32(lo+8+std::size_t(id)*4) : hi-lo;
    if(start<4+std::size_t(count)*4 || end<start || end>hi-lo) throw std::runtime_error("Invalid effect archive range");
    return {lo+start,lo+end};
}
void span(int first,int count,std::size_t capacity,const char* message) {
    if(count<0 || (count>0 && (first<0 || std::size_t(first)>capacity || std::size_t(count)>capacity-std::size_t(first))))
        throw std::runtime_error(message);
}
}
FieldEffectCommand fieldEffectCommand(const Bytes& b) {
    if(b.data.size()!=17 || b.u8(0)!=0x25) throw std::runtime_error("Invalid field effect packet");
    FieldEffectCommand c{b.u8(1),b.u8(2),b.u8(3),b.u8(4),b.u8(5),b.u8(6),b.sbe16(7),b.sbe16(9),b.u8(11),b.sbe16(12),b.sbe16(14),0};
    // ARM uses 32-bit variable shifts (the count is masked to five bits).
    c.flags=(0x10U<<((unsigned(c.sourceMode&7)*4)&31)) |
        (0x20U<<((unsigned(c.targetMode&7)*4)&31)) | b.u8(16);
    // AddEffect normalizes flags before converting coordinates/creating actors.
    if(!(c.flags&12)) c.flags=1;
    if(c.flags&2) c.observe=0;
    return c;
}
bool fieldScreenLogoReveal(int bank,int entry) {
    // Map 9's two logo variants share the affine animation and colour-fan layout.
    return bank==7&&(entry==2||entry==74);
}
bool fieldScreenLogoAnimation(int bank,int entry) {
    // Map 2901's two logo fades share the Map 9 affine animation path.
    return bank==7&&(entry==69||entry==73||fieldScreenLogoReveal(bank,entry));
}
std::string fieldEffectBindingBoundary(const FieldEffectCommand& c) {
    return "Opening effect binding unavailable for "+std::to_string(c.bank)+"/"+std::to_string(c.entry)+" variant "+std::to_string(c.variant);
}
int effectVariantIndex(int requested,std::size_t count) {
    // EffectPlay selects a one-based entry only when it exists in the table.
    return requested>0&&std::size_t(requested)<=count?requested-1:-1;
}
namespace {
constexpr int titleCardRows[13][6]={
    {5,8,9,6,7,145},{10,13,14,11,12,146},{15,18,19,16,17,147},
    {20,23,24,21,22,148},{25,28,29,26,27,149},{89,92,93,90,91,150},
    {94,97,98,95,96,151},{99,102,103,100,101,152},{104,107,108,105,106,153},
    {109,112,113,110,111,154},{114,117,118,115,116,155},
    {119,122,123,120,121,156},{124,127,128,125,126,157}};
}
bool fieldTitleCardEffect(int bank,int entry) {
    if(bank!=7)return false;
    for(const auto& row:titleCardRows)if(std::find(std::begin(row),std::end(row),entry)!=std::end(row))return true;
    return false;
}
bool fieldTitleCardLegacyBoundary(const std::string& reason) {
    if(reason.rfind("Opening effect binding unavailable for 7/",0)!=0)return false;
    FieldEffectCommand c;c.bank=7;
    for(const auto& row:titleCardRows)for(int entry:row){if(entry==8)continue;c.entry=entry;if(reason==fieldEffectBindingBoundary(c))return true;}
    return false;
}
bool fieldScreenRectEffect(const EffectData& d) {
    bool drawn=false;
    for(const auto& l:d.layers) {
        // Draw emits no geometry for an unbound type-0 layer.
        if(l.category!=0 || (l.type==0 && l.bank<0 && l.entry<0)) continue;
        if(l.type!=5 || l.bank>=0 || l.entry>=0) return false;
        drawn=true;
    }
    return drawn;
}
bool fieldScreenRectLegacyBoundary(const std::string& reason) {
    static const std::string prefix="Opening effect binding unavailable for ";
    return reason.rfind(prefix,0)==0 && reason.compare(prefix.size(),2,"7/")!=0 &&
        reason.size()>10 && reason.compare(reason.size()-10,10," variant 0")==0;
}
bool fieldScreenLogoLegacyBoundary(const std::string& reason) {
    if(reason.empty())return false;
    FieldEffectCommand c;c.bank=7;
    for(int entry:{2,69,73,74}){c.entry=entry;if(reason==fieldEffectBindingBoundary(c))return true;}
    return false;
}
bool fieldCoordinateAnimationLegacyBoundary(const std::string& reason) {
    FieldEffectCommand command;command.bank=7;command.entry=45;
    return reason==fieldEffectBindingBoundary(command);
}
int localizedFieldEffect(int bank,int entry,int language) {
    if(bank!=7) return entry;
    if(language<0 || language>=6) throw Unsupported("Field effect language outside original six-language table");
    // FieldClass::SetEffect, DAT_00419024 / ELF VA 0x319024: thirteen rows.
    static constexpr int rows[13][6]={
        {5,8,9,6,7,145},{10,13,14,11,12,146},{15,18,19,16,17,147},
        {20,23,24,21,22,148},{25,28,29,26,27,149},{89,92,93,90,91,150},
        {94,97,98,95,96,151},{99,102,103,100,101,152},{104,107,108,105,106,153},
        {109,112,113,110,111,154},{114,117,118,115,116,155},
        {119,122,123,120,121,156},{124,127,128,125,126,157}};
    for(const auto& row:rows) if(std::find(std::begin(row),std::end(row),entry)!=std::end(row)) return row[language];
    return entry;
}
EffectData effectData(const Bytes& b,unsigned bank,unsigned entry) {
    const auto outer=range(b,0,b.data.size(),bank),record=range(b,outer[0],outer[1],entry);
    const auto base=record[0],length=record[1]-base;
    if(length<96) throw std::runtime_error("Truncated effect section table");
    std::array<std::size_t,25> offsets{};offsets[24]=length;
    for(unsigned i=0;i<24;++i) {
        offsets[i]=b.le32(base+4*i);
        if(offsets[i]<96 || offsets[i]>length || (i && offsets[i]<offsets[i-1])) throw std::runtime_error("Invalid effect section order");
    }
    EffectData out;out.sourceOffset=base;out.record.data.assign(b.data.begin()+base,b.data.begin()+record[1]);
    for(unsigned i=0;i<24;++i) out.sections[i].data.assign(b.data.begin()+base+offsets[i],b.data.begin()+base+offsets[i+1]);
    const auto& header=out.sections[0];const auto& layers=out.sections[1];const auto& tracks=out.sections[2];
    const auto& keys=out.sections[3];const auto& loops=out.sections[4];
    out.duration=s32(header,0);const auto count=s32(header,4);
    span(0,count,layers.data.size()/16,"Effect layers exceed section");
    for(int i=0;i<count;++i) {
        const auto p=std::size_t(i)*16;
        EffectLayer layer{s16(layers,p),s16(layers,p+2),s16(layers,p+4),s16(layers,p+6),s16(layers,p+12),s16(layers,p+14),{}};
        const int n=s16(layers,p+8),first=s16(layers,p+10);
        span(first,n,tracks.data.size()/10,"Effect tracks exceed section");
        for(int t=0;t<n;++t) {
            const auto q=std::size_t(first+t)*10;
            EffectTrack track;track.kind=s16(tracks,q);
            const auto nk=s16(tracks,q+2),ki=s16(tracks,q+4),nl=s16(tracks,q+6),li=s16(tracks,q+8);
            span(ki,nk,keys.data.size()/6,"Effect keys exceed section");span(li,nl,loops.data.size()/6,"Effect loops exceed section");
            for(int k=0;k<nk;++k) {
                const auto r=std::size_t(ki+k)*6;
                EffectKey key{s16(keys,r),s16(keys,r+2),s16(keys,r+4)};
                if(!track.keys.empty() && key.frame<track.keys.back().frame) throw std::runtime_error("Unsorted effect keys");
                track.keys.push_back(key);
            }
            for(int k=0;k<nl;++k) {const auto r=std::size_t(li+k)*6;track.loops.push_back({s16(loops,r),s16(loops,r+2),s16(loops,r+4)});}
            layer.tracks.push_back(std::move(track));
        }
        out.layers.push_back(std::move(layer));
    }
    const auto& variants=out.sections[23];const auto n=s32(variants,0);
    span(0,n,(variants.data.size()-4)/4,"Effect variants exceed section");
    for(int i=0;i<n;++i) out.variants.push_back(s32(variants,4+std::size_t(i)*4));
    return out;
}
int effectTrackFrame(const EffectTrack& track,int frame) {
    std::int64_t time=frame;
    for(const auto& loop:track.loops) {
        if(time<loop.start) break;
        const auto length=std::int64_t(loop.end)-loop.start;
        if(length>0 && (loop.limit<1 || time<=loop.limit)) time=(time-loop.start)%length+loop.start;
    }
    return int(time);
}
std::optional<std::size_t> effectTrackKey(const EffectTrack& track,int frame) {
    // Keep original exact-match binary search, including duplicate-frame keys.
    const int time=effectTrackFrame(track,frame);std::size_t lo=0,hi=track.keys.size();
    while(lo<hi) {
        const auto mid=lo+(hi-lo)/2;const auto at=track.keys[mid].frame;
        if(at==time) return mid;
        if(at<time) lo=mid+1;else hi=mid;
    }
    return lo ? std::optional<std::size_t>(lo-1) : std::nullopt;
}
int fieldEffectState(std::optional<EffectActorClock> source,std::optional<EffectActorClock> target) {
    auto state=[](const std::optional<EffectActorClock>& a){return !a ? 3 : (a->elapsed<float(a->duration) ? 2 : 1);};
    const int a=state(source),b=state(target);return a==1 || b==1 ? 1 : a==2 || b==2 ? 2 : 3;
}
FieldImage loadEffectImage(const std::filesystem::path& root,const EffectImageKey& key,std::array<unsigned,2> minimumCanvas) {
    if(key.bank<0 || key.entry<0 || key.variant<0) throw Unsupported("Negative effect image key");
    const auto stem="efcimg"+std::to_string(key.bank)+"_"+std::to_string(key.entry)+"_"+std::to_string(key.variant);
    const auto packed=root/(stem+".dat"),loose=root/(stem+".png");
    const auto read=[](const std::filesystem::path& path) {
        auto asset=decodeFieldImage(Bytes::load(path));asset.source=path;
        return asset;
    };
    const auto fits=[&](const FieldImage& asset) {
        return unsigned(asset.pixels.width)>=minimumCanvas[0]&&unsigned(asset.pixels.height)>=minimumCanvas[1];
    };
    if(std::filesystem::is_regular_file(packed)) {
        auto asset=read(packed);
        if(!fits(asset)&&std::filesystem::is_regular_file(loose)) {
            auto companion=read(loose);
            if(fits(companion))return companion;
        }
        return asset;
    }
    if(std::filesystem::is_regular_file(loose))return read(loose);
    throw std::runtime_error("Missing effect image: "+stem); // No guessed alternate variant.
}
PreparedFieldEffect prepareFieldEffect(const FieldEffectCommand& command,int language,
    const Bytes& effects,const Bytes& animations,const EffectImageLoader& loader) {
    if(command.bank<0 || command.entry<0) throw Unsupported("Negative effect archive key");
    PreparedFieldEffect out;out.command=command;out.resolvedEntry=localizedFieldEffect(command.bank,command.entry,language);
    out.data=effectData(effects,unsigned(command.bank),unsigned(out.resolvedEntry));
    auto image=[&](int bank,int entry) {
        for(std::size_t i=0;i<out.images.size();++i) if(out.images[i].key.bank==bank && out.images[i].key.entry==entry) return i;
        const EffectImageKey key{bank,entry,0};auto asset=loader(key);const auto index=out.images.size();
        out.images.push_back({key,std::move(asset)});return index;
    };
    for(const auto& layer:out.data.layers) {
        EffectLayerBinding binding;
        // EffectPlay only binds category0 and nonnegative bank/entry pairs.
        if(layer.category==0 && layer.bank>=0 && layer.entry>=0) {
            if(layer.type==1) binding.image=image(layer.bank,layer.entry);
            else if(layer.type==2 || layer.type==3) {
                // Banks 0 / 1 bind the base / target object itself (BattleClass::EffectPlay c:77002); the
                // field's effect objects carry no animation, so there is no resource to prepare.
                if(layer.bank<2){out.bindings.push_back(binding);continue;}
                if(layer.bank==2 || (layer.bank==6 && layer.entry==0))
                    throw Unsupported("Effect animation requires actor/weapon/special image ownership");
                std::size_t index=0;
                for(;index<out.animations.size();++index) if(out.animations[index].bank==layer.bank && out.animations[index].entry==layer.entry) break;
                if(index==out.animations.size()) {
                    PreparedEffectAnimation a{layer.bank,layer.entry,battleAnimation(animations,unsigned(layer.bank),unsigned(layer.entry)),{}};
                    for(const auto& ref:a.data.imageReferences) {
                        if(layer.bank!=5)a.images.push_back(image(ref[0],ref[1]));
                        else if(ref[1]>=0)a.images.push_back(image(EffectImageKey::characterBank,ref[1]));
                        else a.images.push_back(std::nullopt);
                    }
                    out.animations.push_back(std::move(a));
                }
                binding.animation=index;
            } else if(layer.type==4) {} // Plays bank / entry as a nested controller; FieldEffectPlayer prepares it.
            else throw Unsupported("Effect layer resource type is not implemented");
        }
        out.bindings.push_back(binding);
    }
    return out;
}
}
