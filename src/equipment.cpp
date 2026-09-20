#include "seraph.h"
#include <algorithm>

namespace seraph {
std::vector<EquipmentRecord> equipmentRecords(const Bytes& b) {
    // LoadItemData c:133423; body[36..40] sign-extended into item +0x30..+0x38.
    const std::size_t begin=b.le32(0x14),end=b.le32(0x18);
    if(end<begin) throw std::runtime_error("Invalid item section");
    b.require(begin,end-begin);
    auto require=[&](std::size_t p,std::size_t n) {
        if(p>end || n>end-p) throw std::runtime_error("Truncated item record");
    };
    require(begin,2); auto count=b.sbe16(begin);
    if(count<0 || count>640) throw Unsupported("Item count exceeds original item table");
    std::size_t p=begin+2;
    std::vector<EquipmentRecord> result;
    for(int id=0;id<count;++id) {
        for(int text=0;text<2;++text) {
            require(p,1); auto length=b.u8(p++); require(p,length); p+=length;
        }
        require(p,54); EquipmentRecord item{};
        for(std::size_t i=0;i<54;++i) item.body[i]=b.u8(p+i);
        for(std::size_t i=0;i<5;++i) {
            auto value=item.body[36+i]; item.attributeBonuses[i]=value<128 ? value : int(value)-256;
        }
        result.push_back(item); p+=54;
    }
    return result;
}
std::array<std::int32_t,7> directEquipmentStats(std::array<std::int32_t,7> stats,
    const std::array<std::uint16_t,5>& slots,const std::vector<EquipmentRecord>& items) {
    // SetMemberEquipStatus c:138990: right hand, left hand, head, body, accessory.
    // This is the direct attribute subpass only, not the complete equipment routine.
    for(auto id:slots) {
        if(id==0) continue;
        if(id>=items.size()) throw Unsupported("Equipped item is outside decoded table");
        for(std::size_t i=0;i<5;++i) {
            auto bits=std::uint32_t(stats[i+2])+std::uint32_t(items[id].attributeBonuses[i]);
            auto sum=bits<=0x7fffffffU ? std::int32_t(bits) : std::int32_t(std::int64_t(bits)-0x100000000LL);
            stats[i+2]=std::clamp<std::int32_t>(sum,1,255);
        }
    }
    return stats;
}
}
