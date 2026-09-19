#include "seraph.h"
#include <fstream>
#include <iterator>
#include <limits>

namespace seraph {
Bytes Bytes::load(const std::filesystem::path& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) throw std::runtime_error("Cannot open " + path.string());
    Bytes bytes;
    bytes.data.assign(std::istreambuf_iterator<char>(in), {});
    if (in.bad()) throw std::runtime_error("Read failed: " + path.string());
    return bytes;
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
    // Field offsets independently documented by Toolkit formats/form_bin.py.
    auto count = b.le32(0);
    if (bank >= count) throw std::runtime_error("Formation bank out of range");
    b.require(4, std::size_t(count)*4);
    std::size_t base = b.le32(4 + std::size_t(bank)*4);
    if (base < 4 + std::size_t(count)*4 || base >= b.data.size())
        throw std::runtime_error("Invalid formation section");
    std::size_t end = b.data.size();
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
    auto relative = b.be16(base + std::size_t(id)*2);
    if (relative < first || relative >= end-base)
        throw std::runtime_error("Missing/invalid formation");
    pos = base + relative;
    if (end-pos < 4) throw std::runtime_error("Truncated formation header");
    int raw = b.be16(pos+1);
    Formation f{raw >= 32768 ? raw-65536 : raw, b.u8(pos)!=0, {}, {}};
    auto enemies = b.u8(pos+3); pos += 4;
    if (enemies > 8 || std::size_t(enemies)*7 > end-pos)
        throw std::runtime_error("Invalid formation enemies");
    for (unsigned i=0; i<enemies; ++i, pos+=7) {
        f.enemyIds.push_back(b.sbe16(pos));
        f.enemyFlags.push_back(b.u8(pos+6));
    }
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
        result.push_back(Monster{boot.u8(pos),std::int32_t(hp),boot.be32(pos+42)});
        pos+=64;
    }
    return result;
}
}
