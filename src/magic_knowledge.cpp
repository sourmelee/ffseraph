#include "seraph.h"
#include <functional>

namespace seraph {
std::vector<MagicLink> magicLinks(const Bytes& b) {
    // Boot load c:132951; IsMagicLearn c:138681. BE count and pairs of BE16 IDs.
    const std::size_t begin=b.le32(0x28),end=b.le32(0x2c);
    if(end<begin) throw std::runtime_error("Invalid linked-spell section");
    b.require(begin,end-begin);
    if(end-begin<2) throw std::runtime_error("Missing linked-spell count");
    auto count=b.be16(begin);
    if(std::size_t(count)*4>end-begin-2) throw std::runtime_error("Truncated linked-spell pairs");
    std::vector<MagicLink> result;
    for(unsigned i=0;i<count;++i) result.push_back({b.be16(begin+2+4*i),b.be16(begin+4+4*i)});
    return result;
}
std::vector<bool> resolvedMagicKnowledge(const std::vector<std::uint8_t>& categories,
    const std::vector<MagicLink>& links,const std::array<std::uint8_t,32>& shared,
    const std::array<std::uint8_t,32>& personal) {
    // Preserve original recursion order and short-circuits; cycles stop explicitly.
    std::array<bool,256> visiting{};
    std::function<bool(unsigned)> known=[&](unsigned id) {
        if(id>=256) return false;
        if((shared[id/8]|personal[id/8])&(1U<<(id&7))) return true;
        if(id>=categories.size()) throw Unsupported("Linked spell category missing");
        if(categories[id]<1 || categories[id]>13) return false;
        if(visiting[id]) throw Unsupported("Cycle in linked-spell knowledge");
        visiting[id]=true;
        for(const auto& link:links) if(link.spell==id && known(link.prerequisite)) {
            visiting[id]=false; return true;
        }
        visiting[id]=false; return false;
    };
    std::vector<bool> result;
    for(std::size_t id=0;id<categories.size();++id) result.push_back(id<256 ? known(unsigned(id)) : false);
    return result;
}
}
