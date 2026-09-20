#include "seraph.h"
#include <algorithm>

namespace seraph {
namespace {
const PassiveRecord& get(const std::vector<PassiveRecord>& table,int id) {
    if(id<1 || std::size_t(id)>=table.size()) throw Unsupported("Passive ID outside decoded table");
    return table[id];
}
int rank(const PassiveRecord& p) {
    auto bits=unsigned(p.body[7])*256+p.body[8];
    return bits<32768 ? int(bits) : int(bits)-65536;
}
std::int32_t word(std::uint32_t n) {
    return n<=0x7fffffffU ? std::int32_t(n) : std::int32_t(std::int64_t(n)-0x100000000LL);
}
}
std::vector<PassiveRecord> passiveRecords(const Bytes& b) {
    // LoadPassiveAbility c:134215: section +0x0c, names/descriptions and 24-byte bodies.
    const std::size_t begin=b.le32(12),end=b.le32(16);
    if(end<begin) throw std::runtime_error("Invalid passive section");
    b.require(begin,end-begin);
    auto require=[&](std::size_t p,std::size_t n) {
        if(p>end || n>end-p) throw std::runtime_error("Truncated passive record");
    };
    require(begin,2); const auto count=b.sbe16(begin);
    if(count<0) throw std::runtime_error("Negative passive count");
    std::size_t p=begin+2; std::vector<PassiveRecord> result;
    for(int id=0;id<count;++id) {
        for(int field=0;field<2;++field) {
            require(p,1); auto length=b.u8(p++); require(p,length); p+=length;
        }
        require(p,24); PassiveRecord record;
        for(std::size_t i=0;i<24;++i) record.body[i]=b.u8(p+i);
        result.push_back(record); p+=24;
    }
    return result;
}
std::vector<int> innateJobAbilities(const JobDefinition& job,const std::vector<PassiveRecord>& table,
    const std::array<std::uint8_t,16>& shared,const std::array<std::uint8_t,16>& personal) {
    // InitMemberAbilitySlot c:138524: refresh job list, upgrade by learned category/priority.
    std::vector<int> result;
    for(auto id:job.innateAbilities) if(id) { get(table,id); result.push_back(id); }
    for(std::size_t id=0;id<table.size() && id<128;++id) {
        const auto& b=table[id].body;
        if(!((shared[id/8]|personal[id/8])&(1U<<(id&7))) || !(b[17]&4)) continue;
        for(auto& selected:result) {
            const auto& old=table[std::size_t(selected)].body;
            if(old[4]==b[4] && old[5]<b[5]) selected=int(id);
        }
    }
    return result;
}
bool selectPassive(std::vector<int>& selected,int incoming,const std::vector<PassiveRecord>& table) {
    // AddPassiveAbility c:140547..140594. This deliberately preserves source order.
    if(incoming<1) return false;
    const auto& next=get(table,incoming);
    if(selected.size()>128) throw Unsupported("Passive list exceeds original capacity");
    for(auto id:selected) get(table,id); // validate before any replacements
    if(next.body[6]!=0) {
        bool replaced=false;
        for(auto& id:selected) {
            if(id==incoming) return false;
            const auto& old=get(table,id);
            if(next.body[6]==old.body[6]) {
                if(rank(old)<rank(next)) id=incoming;
                return true; // original still applies incoming effects even without replacement
            }
            if(next.body[4]==old.body[4] && old.body[5]<next.body[5]) {
                id=incoming; replaced=true;
            }
        }
        if(replaced) return true;
    }
    if(selected.size()==128) return false;
    selected.push_back(incoming); return true;
}
std::vector<std::uint32_t> commandCategoryMasks(const Bytes& b) {
    // LoadCommandAbility c:134114; body BE32 +13 becomes runtime +0x20.
    const std::size_t begin=b.le32(16),end=b.le32(20);
    if(end<begin) throw std::runtime_error("Invalid command section");
    b.require(begin,end-begin);
    auto require=[&](std::size_t p,std::size_t n) {
        if(p>end || n>end-p) throw std::runtime_error("Truncated command record");
    };
    require(begin,2); const auto count=b.sbe16(begin);
    if(count<0) throw std::runtime_error("Negative command count");
    std::size_t p=begin+2; std::vector<std::uint32_t> result;
    for(int id=0;id<count;++id) {
        for(int field=0;field<2;++field) {
            require(p,1); auto length=b.u8(p++); require(p,length); p+=length;
        }
        require(p,25); result.push_back(b.be32(p+13)); p+=25;
    }
    return result;
}
std::array<std::int32_t,7> passiveStatBonuses(const std::array<std::int32_t,7>& base,
    const std::vector<int>& selected,const std::vector<PassiveRecord>& table) {
    // SetMemberEquipStatus c:138900: eight mask bits, but eighth field not recovered here.
    auto result=base;
    for(auto id:selected) {
        const auto& p=get(table,id);
        if(p.body[1]&128) throw Unsupported("Eighth passive stat field not reconstructed");
        for(std::size_t i=0;i<7;++i) if(p.body[1]&(1U<<i)) {
            result[i]=word(std::uint32_t(result[i])+p.body[2]);
            if(p.body[3]) {
                auto bonus=std::max<std::int32_t>(1,word(std::uint32_t(base[i])*p.body[3])/100);
                result[i]=word(std::uint32_t(result[i])+std::uint32_t(bonus));
            }
        }
    }
    return result; // original caps occur later, not in this subpass
}
void addPassive(PassiveEffects& state,int incoming,const std::vector<PassiveRecord>& table,
                const PassiveContext& context) {
    // AddPassiveAbility c:140517. Snapshot avoids partial writes on unknown dependencies.
    auto next=state;
    if(!selectPassive(next.selected,incoming,table)) {
        state=next; return; // earlier category replacements can precede a duplicate return
    }
    const auto& b=get(table,incoming).body;
    auto signed16=[&](std::size_t p) {
        auto bits=unsigned(b[p])*256+b[p+1];
        return bits<32768 ? std::int32_t(bits) : std::int32_t(bits)-65536;
    };
    next.flags124 |= std::uint32_t(signed16(13));
    next.flags128 |= (std::uint32_t(b[9])<<24)|(std::uint32_t(b[10])<<16)|(std::uint32_t(b[11])<<8)|b[12];
    next.flags12c |= std::uint32_t(signed16(15));
    next.flags130 |= b[17];
    // LoadPassiveAbility interleaves type/value pairs in source body bytes 18..21.
    for(std::size_t p:{18U,20U}) {
        const auto kind=b[p],amount=b[p+1];
        if(!kind) continue;
        if(kind>=next.modifiers.size()) throw Unsupported("Passive modifier outside recovered member block");
        auto& value=next.modifiers[kind];
        if(kind==26 || kind==27) value=std::max<std::int32_t>(value,amount);
        else value=word(std::uint32_t(value)+amount);
    }
    if(b[6]) {
        if(b[6]>=context.commandCategoryMasks.size()) throw Unsupported("Passive command category mask missing");
        const auto mask=context.commandCategoryMasks[b[6]];
        auto merge=[&](const PassiveRecord& record) {
            const auto bits=std::uint16_t(unsigned(record.body[7])*256+record.body[8]);
            for(std::size_t i=0;i<20;++i) if(mask&(1U<<i)) next.commandLevels[i]|=bits;
        };
        merge(table[incoming]);
        for(std::size_t id=3;id<table.size() && id<128;++id) {
            const auto& candidate=table[id];
            bool learned=((context.sharedLearned[id/8]|context.memberLearned[id/8])&(1U<<(id&7)))!=0;
            if(learned && id!=std::size_t(incoming) && !(candidate.body[17]&4) &&
               candidate.body[6]==b[6] && candidate.body[0]==b[0]) merge(candidate);
        }
    }
    state=next;
}
std::vector<std::uint8_t> magicCategories(const Bytes& b) {
    // LoadMagicData: body[0] becomes runtime +0x10, record stride 54 bytes.
    const std::size_t begin=b.le32(8),end=b.le32(12);
    if(end<begin) throw std::runtime_error("Invalid magic section");
    b.require(begin,end-begin);
    auto require=[&](std::size_t p,std::size_t n) {
        if(p>end || n>end-p) throw std::runtime_error("Truncated magic record");
    };
    require(begin,2); const auto count=b.sbe16(begin);
    if(count<0) throw std::runtime_error("Negative magic count");
    std::size_t p=begin+2; std::vector<std::uint8_t> result;
    for(int id=0;id<count;++id) {
        for(int field=0;field<2;++field) {
            require(p,1); auto length=b.u8(p++); require(p,length); p+=length;
        }
        require(p,54); result.push_back(b.u8(p)); p+=54;
    }
    return result;
}
PassiveEffects collectPassives(const PassiveSources& sources,const std::vector<PassiveRecord>& table,
    const std::vector<EquipmentRecord>& items,const std::vector<std::uint8_t>& magic,
    const PassiveContext& context) {
    // SetMemberPassiveAbility c:140397. Caller supplies actual job/slot state.
    PassiveEffects result; result.flags128=sources.jobFlags;
    addPassive(result,1,table,context);
    for(auto id:sources.jobAbilities) addPassive(result,id,table,context);
    for(auto id:sources.equippedAbilities) addPassive(result,id,table,context);
    for(auto id:sources.equipment) {
        if(!id) continue;
        if(id>=items.size()) throw Unsupported("Passive source item outside decoded table");
        addPassive(result,items[id].body[6],table,context);
    }
    for(std::size_t id=0;id<table.size();++id) {
        const auto& b=table[id].body;
        if(!(b[17]&1) || !b[6] || magic.empty()) continue;
        if(b[6]>=context.commandCategoryMasks.size()) throw Unsupported("Magic candidate command missing");
        if(!sources.learnedMagic || sources.learnedMagic->size()!=magic.size())
            throw Unsupported("Resolved IsMagicLearn results required for passive collection");
        auto mask=context.commandCategoryMasks[b[6]];
        for(std::size_t spell=0;spell<magic.size();++spell) {
            if((*sources.learnedMagic)[spell] && (mask&(1U<<(magic[spell]&31)))) {
                addPassive(result,int(id),table,context); break;
            }
        }
    }
    return result;
}
}
