#include "battle_fusion.h"
#include "battle_menu.h"
#include <set>

namespace seraph {
namespace {
const MemberStatusImage& member(const BattlePersistentState& game,std::uint64_t handle) {
    if(!handle || handle>std::uint64_t(INT32_MAX)+1U)
        throw Unsupported("CheckInvokeFusion requires a normalized persistent member owner");
    const auto found=game.members.find(int(handle-1));
    if(found==game.members.end()) throw Unsupported("CheckInvokeFusion persistent member is not bound");
    return found->second;
}
ConstBattleImageView magic(const BattlePersistentState& game,int id) {
    const auto found=game.magic.find(id);
    if(found==game.magic.end()) throw Unsupported("CheckInvokeFusion requires the original magic record");
    return found->second.view();
}
bool learned(const BattlePersistentState& game,ConstBattleImageView owner,int id,
    const std::vector<MagicLink>& links,std::set<int>& visiting) {
    if(id>=256) return false;
    // The original negative index reads preceding shared-bank bytes, which
    // the native shared bitset does not own. Never substitute a zero bit.
    if(id<0) throw Unsupported("CheckInvokeFusion learned spell addresses outside its shared bitset owner");
    if(game.bagSide>=game.sharedMagic.size()) throw Unsupported("CheckInvokeFusion shared magic bank is not bound");
    const auto byte=unsigned(id)/8,bit=1U<<(unsigned(id)&7U);
    if((game.sharedMagic[game.bagSide][byte]|owner.u8(0x5c+byte))&bit) return true;
    const int category=magic(game,id).u8(0x10);
    if(category<1 || category>13) return false;
    if(!visiting.insert(id).second) throw Unsupported("CheckInvokeFusion learned-spell link cycle");
    for(const auto& link:links) if(int(link.spell)==id && learned(game,owner,link.prerequisite,links,visiting)) {
        visiting.erase(id);return true;
    }
    visiting.erase(id);return false;
}
bool blocked(ConstBattleImageView actor,ConstBattleImageView spell) {
    const auto status=actor.u32(0xb4);const auto flags=spell.u8(0x20);
    return !((spell.u8(0x10)>16 && !(status&0x20U)) ||
        ((!(status&8U) || !(flags&0x20U)) && (!(status&0x20U) || (flags&0x40U))));
}
bool castable(ConstBattleImageView member,int spell) {
    // IsUseMagic uses signed division by eight, including its in-owner aliases.
    const auto offset=std::int64_t(0x2b4)+spell/8;
    if(offset<0 || offset>=std::int64_t(member.size()))
        throw Unsupported("CheckInvokeFusion castable spell addresses outside its member owner");
    return (member.u8(std::size_t(offset))&(1U<<(unsigned(spell)&7U)))!=0;
}
}
BattleFusionTable decodeBattleFusions(const Bytes& boot) {
    const auto begin=std::size_t(boot.le32(0x1c)),end=std::size_t(boot.le32(0x20));
    if(begin<0x24 || end<begin) throw std::runtime_error("Invalid Fusion table section");
    boot.require(begin,end-begin);
    if(end-begin<2) throw std::runtime_error("Missing Fusion table count");
    const int count=boot.sbe16(begin);
    if(count<0) throw Unsupported("Negative Fusion table count exceeds the validated allocation contract");
    if(std::size_t(count)*9>end-begin-2) throw std::runtime_error("Truncated Fusion recipe");
    BattleFusionTable out;
    for(int i=0;i<count;++i) {
        const auto at=begin+2+9*std::size_t(i);
        BattleFusionRecipe row;row.spell=std::int16_t(boot.sbe16(at));row.chance=boot.u8(at+2);
        row.components[0]={std::int16_t(boot.u8(at+3)),std::int16_t(boot.sbe16(at+4))};
        row.components[1]={std::int16_t(boot.u8(at+6)),std::int16_t(boot.sbe16(at+7))};
        out.recipes.push_back(row);
    }
    out.loaded=true;return out;
}
std::optional<BattleFusionMatch> checkBattleInvokeFusion(BattlePersistentState& game,
    ConstBattleImageView actor,const BattleFusionTable& table,const std::vector<MagicLink>& links,
    int kind,int identity) {
    // No presence or status/phase gate here: those belong to the caller, and
    // the original helper only excludes side1, null member and member bit1.
    if(actor.i32(0x14)==1 || !actor.u64(8)) return {};
    const auto m=member(game,actor.u64(8)).view();
    if(m.u8(0xbc)&2U) return {};
    if(!table.loaded) throw Unsupported("CheckInvokeFusion requires the original Fusion table");
    if(table.recipes.empty()) return {};
    const int chara=m.i8(0x30);
    if(chara<0) throw Unsupported("CheckInvokeFusion learned-spell character is outside persistent ownership");
    const auto owner=member(game,std::uint64_t(chara)+1U).view();
    for(std::size_t i=0;i<table.recipes.size();++i) {
        const auto& recipe=table.recipes[i];std::set<int> visiting;
        if(learned(game,owner,recipe.spell,links,visiting)) continue;
        // Do not filter zero chance, irrelevant components or unusable partners
        // before drawing: each such unlearned record advances the shared RNG.
        if(game.random.rand(256)>=recipe.chance) continue;
        for(unsigned side=0;side<2;++side) {
            const auto& used=recipe.components[side];
            if(used.kind!=kind || used.identity!=identity) continue;
            const auto& other=recipe.components[side^1U];bool usable=false;
            if(other.kind==2) usable=castable(m,other.identity) && !blocked(actor,magic(game,other.identity));
            else if(other.kind==1) {
                const auto offset=std::int64_t(0x3b4)+other.identity;
                if(offset<0 || offset>=std::int64_t(actor.size()))
                    throw Unsupported("CheckInvokeFusion command enable addresses outside its actor owner");
                usable=actor.u8(std::size_t(offset)) && battleAbilityUsable(game,actor,other.identity);
            }
            if(usable && !blocked(actor,magic(game,recipe.spell))) return BattleFusionMatch{i,recipe};
        }
    }
    return {};
}
}
