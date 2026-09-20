#include "seraph.h"
#include <algorithm>

namespace seraph {
namespace {
std::int32_t word(std::uint32_t n) {
    return n<=0x7fffffffU ? static_cast<std::int32_t>(n)
        : static_cast<std::int32_t>(static_cast<std::int64_t>(n)-0x100000000LL);
}
}
std::vector<LevelRow> levelRows(const Bytes& b) {
    // ReadLevelData c:133397, SetJobStatus c:135877. Two-byte count then 9-byte rows.
    const std::size_t begin=b.le32(0x20), end=b.le32(0x24);
    if(end<begin) throw std::runtime_error("Invalid level section");
    b.require(begin,end-begin);
    if(end-begin<2) throw std::runtime_error("Missing level count");
    const auto count=b.sbe16(begin);
    if(count!=99) throw Unsupported("Original level scan requires 99 rows");
    if(end-begin<2+99*9) throw std::runtime_error("Truncated level rows");
    std::vector<LevelRow> result;
    for(int i=0;i<count;++i) {
        auto p=begin+2+9*i;
        result.push_back({b.sbe16(p),b.sbe16(p+2),b.u8(p+4),word(b.be32(p+5))});
    }
    return result;
}
std::vector<JobDefinition> jobDefinitions(const Bytes& b) {
    // LoadJobData c:133868: name + description +126-byte body; growth body 9..15.
    const std::size_t begin=b.le32(0x18),end=b.le32(0x1c);
    if(end<begin) throw std::runtime_error("Invalid job section");
    b.require(begin,end-begin);
    auto require=[&](std::size_t p,std::size_t n) {
        if(p>end || n>end-p) throw std::runtime_error("Truncated job record");
    };
    require(begin,2); const auto count=b.sbe16(begin);
    if(count<0) throw std::runtime_error("Negative job count");
    std::size_t p=begin+2;
    std::vector<JobDefinition> result;
    for(int id=0;id<count;++id) {
        for(int text=0;text<2;++text) {
            require(p,1); auto length=b.u8(p++); require(p,length); p+=length;
        }
        require(p,126); JobDefinition row{};
        for(std::size_t i=0;i<7;++i) row.growth[i]=b.u8(p+9+i);
        row.flags=b.be32(p+5); row.baseSlotCount=b.u8(p+17);
        for(std::size_t i=0;i<6;++i) row.innateAbilities[i]=b.u8(p+18+i);
        result.push_back(row); p+=126;
    }
    return result;
}
std::vector<std::array<std::uint8_t,7>> jobGrowth(const Bytes& b) {
    std::vector<std::array<std::uint8_t,7>> result;
    for(const auto& job:jobDefinitions(b)) result.push_back(job.growth);
    return result;
}
std::array<std::int32_t,7> initialBaseStats(const LevelRow& row,
    const std::array<std::uint8_t,7>& growth,const std::array<std::uint8_t,7>& additions) {
    // SetJobStatus: preserve fractional bits until AFTER character additions.
    std::array<std::int32_t,7> result{};
    for(std::size_t i=0;i<7;++i) {
        const auto base=i==0 ? row.hp : (i==1 ? row.mp : row.stat);
        auto fixed=std::max<std::int32_t>(1,word(std::uint32_t(base)*256U*growth[i])/100);
        fixed=word(std::uint32_t(fixed)+std::uint32_t(additions[i])*256U);
        // Explicit arithmetic right shift (C++17 negative >> is implementation-defined).
        auto integer=fixed>=0 ? fixed/256 : static_cast<std::int32_t>((std::int64_t(fixed)-255)/256);
        result[i]=std::clamp<std::int32_t>(integer,1,i==0 ? 9999 : (i==1 ? 999 : 255));
    }
    return result;
}
}
