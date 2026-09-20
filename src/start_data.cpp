#include "seraph.h"

namespace seraph {
std::vector<StartingKnowledge> startingKnowledge(const StartingData& data) {
    const auto& bytes=data.abilitySection;
    const auto listCount=bytes.u8(0);
    std::size_t at=1;
    std::vector<StartingKnowledge> result(data.characters.size());
    // ReadStartData advances the outer counter by TWO, always consumes a pair.
    // Thus an odd nonzero count still asks for the final pair, not half a member.
    for(std::size_t member=0; member<result.size() && 2*member<listCount; ++member) {
        auto read=[&](auto& ids,auto& bits) {
            const auto count=bytes.u8(at++);
            for(unsigned i=0;i<count;++i) {
                const auto id=bytes.sbe16(at); at+=2;
                if(id<0) throw Unsupported("Negative learned ID would address outside its original bitset");
                ids.push_back(id);
                if(static_cast<std::size_t>(id)<bits.size()*8)
                    bits[id/8] |= static_cast<std::uint8_t>(1U<<(id&7));
            }
        };
        read(result[member].abilityIds,result[member].abilityBits);
        read(result[member].magicIds,result[member].magicBits);
    }
    return result;
}
StartingData startingData(const Bytes& bytes) {
    // GameClass::ReadStartData c:135141. Android header, then BE record fields.
    bytes.require(0,16);
    if(bytes.le32(0)!=2) throw Unsupported("Unsupported chara_set version");
    const std::size_t begin=bytes.le32(4), end=bytes.le32(8), size=bytes.le32(12);
    if(begin<16 || end<begin || size!=bytes.data.size() || end>=size)
        throw std::runtime_error("Invalid chara_set section bounds");
    auto require=[&](std::size_t at,std::size_t n) {
        if(at>end || n>end-at) throw std::runtime_error("Truncated starting character record");
    };
    require(begin,2);
    const auto count=bytes.sbe16(begin);
    if(count<0) throw std::runtime_error("Negative starting character count");
    std::size_t at=begin+2;
    StartingData result;
    for(int id=0;id<count;++id) {
        require(at,1); const auto nameSize=bytes.u8(at++);
        // Source char is signed; reject backward name skips rather than misparse.
        if(nameSize>127) throw Unsupported("Signed negative starting name length");
        require(at,nameSize); StartingCharacter c{};
        c.sourceName.assign(bytes.data.begin()+at,bytes.data.begin()+at+nameSize);
        at+=nameSize; require(at,41);
        c.rawIdentity={bytes.u8(at),bytes.u8(at+1)};
        c.job=bytes.u8(at+2); c.level=bytes.u8(at+3);
        for(std::size_t i=0;i<7;++i) c.attributes[i]=bytes.u8(at+4+i);
        c.rawEquipmentFlag=bytes.u8(at+11);
        for(std::size_t i=0;i<5;++i) c.equipment[i]=bytes.be16(at+12+2*i);
        c.rawAbilityFlag=bytes.u8(at+22);
        for(std::size_t i=0;i<6;++i) c.abilities[i]=bytes.sbe16(at+23+2*i);
        for(std::size_t i=0;i<6;++i) c.rawAppearance[i]=bytes.u8(at+35+i);
        at+=41; result.characters.push_back(c);
    }
    // Section padding is permitted; the original seeks the next header pointer.
    result.abilitySection.data.assign(bytes.data.begin()+end,bytes.data.end());
    return result;
}
}
