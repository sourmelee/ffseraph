#include "seraph.h"
#include <fstream>
#include <limits>
#include <cstring>
#include <cstdlib>
#include <map>
#include <memory>
#include <mutex>

namespace seraph {
namespace {
std::mutex assetReadMutex;
std::function<void(const std::filesystem::path&)> assetReadObserver;
}
void setAssetReadObserver(std::function<void(const std::filesystem::path&)> observer) {
    std::lock_guard<std::mutex> lock(assetReadMutex);assetReadObserver=std::move(observer);
}
Bytes Bytes::load(const std::filesystem::path& path) {
    {
        // Audit aid: list every game-data file the engine reads (see
        // docs/NATIVE_SAVE_IDENTITY.md). Costs nothing unless enabled.
        static const char* const log=std::getenv("SERAPH_ASSET_READ_LOG");
        std::lock_guard<std::mutex> lock(assetReadMutex);
        if(assetReadObserver)assetReadObserver(path);
        if(log)std::ofstream(log,std::ios::app)<<path.string()<<'\n';
    }
    std::ifstream in(path, std::ios::binary);
    if (!in) throw std::runtime_error("Cannot open " + path.string());
    Bytes bytes;
    // Read a file of known size with one request: console SD cards and
    // memory cards pay for each request. Anything past that size follows.
    in.seekg(0,std::ios::end);
    const auto size=in.tellg();
    in.seekg(0,std::ios::beg);
    if(size>0 && in && std::uintmax_t(size)<=std::numeric_limits<std::size_t>::max()) {
        bytes.data.resize(std::size_t(size));
        in.read(reinterpret_cast<char*>(bytes.data.data()),std::streamsize(size));
        bytes.data.resize(std::size_t(in.gcount()));
        if(!in && !in.eof()) throw std::runtime_error("Read failed: " + path.string());
    } else in.clear();
    std::array<std::uint8_t,16384> block;
    while(in) {
        in.read(reinterpret_cast<char*>(block.data()),std::streamsize(block.size()));
        bytes.data.insert(bytes.data.end(),block.begin(),block.begin()+in.gcount());
    }
    if (in.bad() || !in.eof()) throw std::runtime_error("Read failed: " + path.string());
    return bytes;
}
std::shared_ptr<const Bytes> Bytes::shared(const std::filesystem::path& path) {
    struct Entry {std::uintmax_t size=0;std::filesystem::file_time_type modified{};std::shared_ptr<const Bytes> bytes;};
    static std::mutex mutex;
    static std::map<std::filesystem::path,Entry> files;
#if defined(__3DS__) || defined(__SWITCH__) || defined(__vita__)
    // Installed game tables stay fixed until restart. A pair of SD-card
    // metadata calls for every nested animation can stall an entire turn.
    // Keep observer notifications on hits, just like the desktop cache.
    {
        std::lock_guard<std::mutex> lock(mutex);
        const auto found=files.find(path);
        if(found!=files.end()){
            std::lock_guard<std::mutex> reads(assetReadMutex);
            if(assetReadObserver)assetReadObserver(path);
            return found->second.bytes;
        }
    }
    auto bytes=std::make_shared<const Bytes>(load(path));
    std::lock_guard<std::mutex> lock(mutex);
    files[path].bytes=bytes;
    return bytes;
#else
    std::error_code sizeError,timeError;
    const auto size=std::filesystem::file_size(path,sizeError);
    const auto modified=std::filesystem::last_write_time(path,timeError);
    if(!sizeError) {
        std::lock_guard<std::mutex> lock(mutex);
        const auto found=files.find(path);
        if(found!=files.end() && found->second.size==size && (timeError || found->second.modified==modified)) {
            std::lock_guard<std::mutex> reads(assetReadMutex);
            if(assetReadObserver)assetReadObserver(path);
            return found->second.bytes;
        }
    }
    auto bytes=std::make_shared<const Bytes>(load(path));
    if(!sizeError && bytes->data.size()==size) {
        std::lock_guard<std::mutex> lock(mutex);
        files[path]=Entry{size,timeError?std::filesystem::file_time_type{}:modified,bytes};
    }
    return bytes;
#endif
}
void Bytes::require(std::size_t at, std::size_t count) const {
    if (at > data.size() || count > data.size() - at)
        throw std::runtime_error("Truncated/out-of-range data at " + std::to_string(at));
}
std::uint8_t Bytes::u8(std::size_t at) const { require(at, 1); return data[at]; }
std::uint16_t Bytes::be16(std::size_t at) const {
    require(at, 2); return (std::uint16_t(data[at]) << 8) | data[at+1];
}
std::int32_t Bytes::sbe16(std::size_t at) const {
    auto raw=be16(at); return raw<0x8000 ? raw : std::int32_t(raw)-0x10000;
}
std::uint32_t Bytes::be32(std::size_t at) const {
    require(at, 4);
    return (std::uint32_t(data[at]) << 24) | (std::uint32_t(data[at+1]) << 16)
         | (std::uint32_t(data[at+2]) << 8) | data[at+3];
}
std::uint32_t Bytes::le32(std::size_t at) const {
    require(at, 4);
    return std::uint32_t(data[at]) | (std::uint32_t(data[at+1]) << 8)
         | (std::uint32_t(data[at+2]) << 16) | (std::uint32_t(data[at+3]) << 24);
}
ScriptEntry mainEntry(const Bytes& b, std::uint32_t bank, std::uint32_t script) {
    auto count = b.le32(0);
    if (bank >= count) throw std::runtime_error("BSC bank out of range");
    b.require(4, (std::size_t(count)+1)*4);
    std::size_t start = b.le32(4 + std::size_t(bank)*4);
    std::size_t end = b.le32(8 + std::size_t(bank)*4);
    if (start < 4 + (std::size_t(count)+1)*4 || end <= start || end > b.data.size())
        throw std::runtime_error("Invalid BSC section bounds");
    b.require(start, 4);
    // Observed archive convention: first record offset is the table byte size.
    // This is container validation, not a claim that the original bounds-checked.
    std::size_t tableSize = b.be32(start);
    if (!tableSize || tableSize % 4 || tableSize > end-start || script >= tableSize/4)
        throw std::runtime_error("Invalid BSC table/script index");
    std::size_t relative = b.be32(start + std::size_t(script)*4);
    if (relative < tableSize || relative >= end-start || end-start-relative < 9)
        throw std::runtime_error("Invalid BSC record");
    auto record = start + relative;
    return {start, record, record+8, end};
}
Formation formation(const Bytes& b, std::uint32_t bank, std::uint32_t id) {
    // LoadFormation addresses the bank pointer directly, including synthetic
    // archives whose unused count header is zero.
    auto count = b.le32(0);
    b.require(4 + std::size_t(bank)*4,4);
    std::size_t base = b.le32(4 + std::size_t(bank)*4);
    if (base < 4 + std::size_t(count)*4 || base >= b.data.size())
        throw std::runtime_error("Invalid formation section");
    std::size_t end = b.data.size();
    b.require(4,std::size_t(count)*4);
    for (std::uint32_t i=0; i<count; ++i) {
        auto offset = b.le32(4 + std::size_t(i)*4);
        if (offset > base && offset < end) end = offset;
    }
    std::size_t first = end-base, pos=0;
    while (pos+2 <= first) {
        auto off = b.be16(base+pos);
        if (off && off < first) first = off;
        pos += 2;
    }
    if (first % 2 || std::size_t(id)*2 >= first)
        throw std::runtime_error("Formation id outside offset table");
    const auto relative = b.sbe16(base + std::size_t(id)*2);
    if(!relative) return {};
    if (relative < 0 || std::size_t(relative) < first || std::size_t(relative) >= end-base)
        throw std::runtime_error("Missing/invalid formation");
    for(std::size_t i=0;i<first;i+=2) {
        auto off=b.be16(base+i);
        if(off>unsigned(relative) && base+off<end) end=base+off;
    }
    pos = base + relative;
    if (end-pos < 4) throw std::runtime_error("Truncated formation header");
    int raw = b.be16(pos+1);
    Formation f{raw >= 32768 ? raw-65536 : raw, b.u8(pos)!=0, {}, {}, {}};
    f.found=true;
    auto enemies = b.u8(pos+3); pos += 4;
    if (std::size_t(enemies)*7 > end-pos)
        throw std::runtime_error("Invalid formation enemies");
    for (unsigned i=0; i<enemies; ++i, pos+=7) {
        if(i>=8) continue; // Consume every entry, retain the first eight.
        f.enemyIds.push_back(b.sbe16(pos));
        f.enemyFlags.push_back(b.u8(pos+6));
        f.enemyPositions.push_back({b.sbe16(pos+2),b.sbe16(pos+4)});
    }
    if(pos>=end) throw std::runtime_error("Truncated formation party count");
    const auto party=b.u8(pos++);
    if(std::size_t(party)*4>end-pos) throw std::runtime_error("Truncated formation party entries");
    for(unsigned i=0;i<party;++i,pos+=4) f.partyEntries.push_back({b.u8(pos),b.u8(pos+1),b.sbe16(pos+2)});
    return f;
}
std::vector<std::optional<Monster>> monsters(const Bytes& boot) {
    // LoadMonsterData, Functions export c:134724. A name + 64-byte body per ID.
    std::size_t begin=boot.le32(0x24), end=boot.le32(0x28);
    if(begin<0x2c || begin>=end || end>boot.data.size() || end-begin<2)
        throw std::runtime_error("Invalid monster section bounds");
    auto count=boot.be16(begin); std::size_t pos=begin+2;
    if(count> end-pos) throw std::runtime_error("Monster count exceeds section");
    std::vector<std::optional<Monster>> result; result.reserve(count);
    for(unsigned i=0;i<count;++i) {
        if(pos>=end) throw std::runtime_error("Truncated monster name");
        auto size=boot.u8(pos++);
        if(size==0xff) { result.push_back(std::nullopt); continue; }
        if(std::size_t(size)+64>end-pos) throw std::runtime_error("Truncated monster record");
        pos+=size; auto hp=boot.be32(pos+2);
        // The original stores signed int HP; abnormal high-bit data is not guessed.
        if(hp>0x7fffffffU) throw Unsupported("Negative/high-bit monster HP");
        auto signedByte=[](unsigned v) { return v<128 ? int(v) : int(v)-256; };
        result.push_back(Monster{boot.u8(pos),std::int32_t(hp),boot.be32(pos+42),
            boot.sbe16(pos+56),signedByte(boot.u8(pos+58)),signedByte(boot.u8(pos+59))});
        pos+=64;
    }
    return result;
}
namespace {
std::array<std::size_t,2> animationRange(const Bytes& b,std::size_t start,std::size_t end,unsigned id) {
        if(end-start<4) throw std::runtime_error("Missing animation table");
        auto count=b.le32(start);
        if(count>(end-start-4)/4 || id>=count) throw std::runtime_error("Animation index outside table");
        auto lo=b.le32(start+4+4*id);
        auto hi=id+1<count ? b.le32(start+8+4*id) : end-start;
        // MtxAnmCtrl::SetAnimeData (libjniproxy.so_new.c:36640) takes table base + offset and
        // no size: an empty entry (53 in btlanm bank 4) reads the record stored at its offset,
        // which is the next non-empty entry's.
        for(auto next=id+2;hi==lo&&next<=count;++next) hi=next<count ? b.le32(start+4+4*next) : end-start;
        if(lo<4+4*std::size_t(count) || hi<lo || hi>end-start) throw std::runtime_error("Invalid animation range");
        return std::array<std::size_t,2>{start+lo,start+hi};
}
}
namespace {
std::vector<SpriteRect> spriteFrames(const Bytes& b,const std::array<std::size_t,2>& record) {
    auto base=record[0],end=record[1];
    if(end-base<24) throw std::runtime_error("Truncated animation entry");
    auto header=b.le32(base),frames=b.le32(base+4),animations=b.le32(base+8);
    if(header<24 || frames<header || frames-header<6 || animations<frames || animations>end-base)
        throw std::runtime_error("Invalid animation subsections");
    auto le16=[&](std::size_t p) { return unsigned(b.u8(p)) | (unsigned(b.u8(p+1))<<8); };
    auto count=le16(base+header+4);
    if(count>(animations-frames)/10) throw std::runtime_error("Truncated sprite frame table");
    std::vector<SpriteRect> result;
    for(unsigned i=0;i<count;++i) {
        auto p=base+frames+10*i;
        // DrawImageEx receives +2 as source X and +4 as source Y (ARM64 verified).
        result.push_back({le16(p),le16(p+2),le16(p+4),le16(p+6),le16(p+8)});
    }
    return result;
}
BattleAnimation animationRecord(const Bytes& b,const std::array<std::size_t,2>& record) {
    BattleAnimation result;
    result.frames=spriteFrames(b,record);
    const auto base=record[0],length=record[1]-base;
    std::array<std::size_t,7> s{};
    for(unsigned i=0;i<6;++i) {
        s[i]=b.le32(base+4*i);
        if(s[i]<24 || s[i]>length || (i && s[i]<s[i-1]))
            throw std::runtime_error("Invalid animation subsection order");
    }
    s[6]=length;
    auto u16=[&](std::size_t p) { return unsigned(b.u8(p)) | (unsigned(b.u8(p+1))<<8); };
    auto i16=[&](std::size_t p) { auto v=u16(p); return v<32768 ? int(v) : int(v)-65536; };
    if(s[1]-s[0]<8) throw std::runtime_error("Truncated animation header");
    const auto count=b.le32(base+s[0]);
    const auto images=u16(base+s[0]+6);
    if(count>(s[3]-s[2])/16 || images>(s[1]-s[0]-8)/4)
        throw std::runtime_error("Animation header exceeds subsections");
    for(unsigned i=0;i<images;++i) {
        result.imageSlots.push_back(u16(base+s[0]+8+4*i));
        result.imageReferences.push_back({i16(base+s[0]+8+4*i),i16(base+s[0]+10+4*i)});
    }
    auto span=[](std::size_t first,std::size_t count,std::size_t capacity) {
        if(first>capacity || count>capacity-first) throw std::runtime_error("Animation record span exceeds subsection");
    };
    for(unsigned a=0;a<count;++a) {
        auto p=base+s[2]+16*a;
        auto nk=b.le32(p),ki=b.le32(p+4),nl=b.le32(p+8),li=b.le32(p+12);
        if(!nk) throw Unsupported("Animation without keyframes");
        // Loops are read from the loop table base + 6 * index with no bound (SetAnimeData keeps
        // only the base). btlanm 4/97 sequence 5 has one loop over an empty table: it reads the
        // first six bytes of the key table, so only the record bounds the read.
        span(ki,nk,(s[5]-s[4])/8); span(li,nl,(length-s[3])/6);
        AnimationSequence seq;
        for(unsigned j=0;j<nl;++j) {
            auto q=base+s[3]+6*(std::size_t(li)+j);
            seq.loops.push_back({i16(q),i16(q+2),i16(q+4)});
        }
        for(unsigned k=0;k<nk;++k) {
            auto q=base+s[4]+8*(std::size_t(ki)+k);
            AnimationKey key{i16(q),{}};
            auto np=i16(q+2); auto pi=b.le32(q+4);
            if(np<0) throw Unsupported("Negative animation part count");
            span(pi,unsigned(np),(s[6]-s[5])/20);
            for(int j=0;j<np;++j) {
                auto r=base+s[5]+20*(std::size_t(pi)+j);
                auto bits=b.le32(r+16); float rotation;
                static_assert(sizeof(rotation)==sizeof(bits));
                std::memcpy(&rotation,&bits,sizeof(rotation));
                key.parts.push_back({i16(r),i16(r+2),i16(r+4),i16(r+10),b.le32(r+12),rotation});
            }
            seq.keys.push_back(std::move(key));
        }
        result.sequences.push_back(std::move(seq));
    }
    return result;
}
}
std::vector<SpriteRect> battleSpriteFrames(const Bytes& b,unsigned bank,unsigned entry) {
    const auto section=animationRange(b,0,b.data.size(),bank);
    return spriteFrames(b,animationRange(b,section[0],section[1],entry));
}
BattleAnimation battleAnimation(const Bytes& b,unsigned bank,unsigned entry) {
    const auto section=animationRange(b,0,b.data.size(),bank);
    return animationRecord(b,animationRange(b,section[0],section[1],entry));
}
BattleAnimation fieldAnimation(const Bytes& b,unsigned entry) {
    // SetCharaAnimeControl: a single absolute-offset table, same MtxAnm records.
    return animationRecord(b,animationRange(b,0,b.data.size(),entry));
}
std::size_t animationKeyAt(const AnimationSequence& sequence,std::int32_t tick) {
    if(sequence.keys.empty() || tick<0) throw Unsupported("Animation sampling requires keys and nonnegative time");
    // MtxAnmData::Draw: loop limits compare with current time, then duration scan.
    std::int64_t time=tick;
    for(const auto& loop:sequence.loops) {
        if(time<loop.start) break;
        auto span=std::int64_t(loop.end)-loop.start;
        if(span>0 && (loop.limit<1 || time<=loop.limit)) time=(time-loop.start)%span+loop.start;
    }
    for(std::size_t k=0;k+1<sequence.keys.size();++k) {
        time-=sequence.keys[k].duration;
        if(time<0) return k;
    }
    return sequence.keys.size()-1;
}
}
