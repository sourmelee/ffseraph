#pragma once
#include "story_boosts.h"
#include "seraph.h"
#include <map>

namespace seraph {
// Dimensions partitions its actor table into five player slots followed by enemies.
inline constexpr unsigned battlePartySlotCount=5;
// Explicit little-endian access keeps ARM byte/word aliases independent of host
// alignment and signed-conversion rules. Views never own or clear their image.
class ConstBattleImageView {
protected:
    const std::uint32_t* words_;
    std::size_t begin_, size_;
    void require(std::size_t offset, std::size_t count) const;
public:
    ConstBattleImageView(const std::uint32_t* words, std::size_t begin, std::size_t size)
        :words_(words),begin_(begin),size_(size) {}
    std::size_t size() const {return size_;}
    std::uint8_t u8(std::size_t) const;
    std::uint16_t u16(std::size_t) const;
    std::uint32_t u32(std::size_t) const;
    std::uint64_t u64(std::size_t) const;
    std::int8_t i8(std::size_t) const;
    std::int16_t i16(std::size_t) const;
    int i32(std::size_t) const;
    Bytes bytes() const;
};
class BattleImageView : public ConstBattleImageView {
    std::uint32_t* writable_;
public:
    BattleImageView(std::uint32_t* words, std::size_t begin, std::size_t size)
        :ConstBattleImageView(words,begin,size),writable_(words) {}
    void put8(std::size_t, std::uint64_t);
    void put16(std::size_t, std::uint64_t);
    void put32(std::size_t, std::uint64_t);
    void put64(std::size_t, std::uint64_t);
    void copy(std::size_t, const Bytes&);
};
template<std::size_t Size> struct BattleImage {
    static_assert(Size%4==0);
    static constexpr std::size_t size=Size;
    std::array<std::uint32_t,Size/4> words{};
    BattleImageView view() {return {words.data(),0,Size};}
    ConstBattleImageView view() const {return {words.data(),0,Size};}
    std::uint32_t& at(unsigned offset) {
        if(offset%4) throw std::out_of_range("Unaligned battle word");
        return words.at(offset/4);
    }
    std::uint32_t at(unsigned offset) const {
        if(offset%4) throw std::out_of_range("Unaligned battle word");
        return words.at(offset/4);
    }
};
using MemberStatusImage=BattleImage<0x4c4>;
using BattleItemImage=BattleImage<0x60>;
using BattleMagicImage=BattleImage<0x58>;
using BattleMonsterImage=BattleImage<0x50>;
using BattleCommandImage=BattleImage<0x30>;

struct NativeSaveAccess;
// A shared GetRand source. Fixture mode reproduces FFOracle's explicit zero
// extension; production must supply its source and never inherits that fallback.
class BattleRandom {
    friend struct NativeSaveAccess;
    std::function<std::uint32_t()> source_;
    std::vector<std::uint32_t> injected_;
    std::size_t used_=0;
    bool fixture_=false;
public:
    void source(std::function<std::uint32_t()>);
    void inject(std::vector<std::uint32_t>);
    std::uint32_t word(); // One shared raw GetRand draw, including its high bit.
    std::int32_t rand(std::int32_t n);
    std::size_t used() const {return used_;}
    const std::vector<std::uint32_t>& injected() const {return injected_;}
};

// Portable actor handles are slot+1 (zero is null); pseudo targets -6..-2
// retain their signed encoding. These are handles, never host/ARM addresses.
std::uint64_t battleActorHandle(std::optional<int> slot);
std::optional<int> battleActorSlot(std::uint64_t handle);

struct BattleState : BattleImage<0x8bc8> {
    static constexpr unsigned actorBase=0x1a8,actorSize=0x840,actorCount=13;
    BattleImageView actor(unsigned slot);
    ConstBattleImageView actor(unsigned slot) const;
    std::uint8_t autoOn() const {return view().u8(0x6e35);}
    void setAutoOn(std::uint8_t n) {view().put8(0x6e35,n);}
};
// Persistent records/tables have an independent GameClass lifetime. A record's
// allocation is not New Game initialization or actor derivation. Those routines
// must populate and bind this state before BattleSceneInit can run.
struct BattlePersistentState {
    // Replay-only compatibility. Native game files always reconstruct current weapon semantics.
    bool legacyWeaponPriceFlags=false;
    mutable bool legacyWeaponPriceFlagsEncountered=false;
    std::map<int,MemberStatusImage> members;
    std::map<int,BattleItemImage> items;
    std::map<int,BattleMagicImage> magic;
    std::map<int,BattleMonsterImage> monsters;
    std::map<int,BattleCommandImage> commands;
    unsigned itemCount=0,magicCount=0,monsterCount=0; // Declared boot records, including skipped monster slots.
    std::uint32_t learnedJobs=0; // GameClass +0x21524, persistent learned-job mask.
    std::uint32_t entryMembers=0; // GameClass +0x2172c..e: op 0x14's entry list, bit = character id 0..23.
    std::int32_t configActive=0; // GameClass +0x1a14c
    std::int32_t configBattleSpeed=2,configMessageSpeed=2; // +0x1a150/+0x1a154, original New Game defaults.
    std::int32_t configCommandMemory=0; // +0x1a158; New Game default0, setting1 preserves last command.
    std::int32_t configBgmVolume=100,configSeVolume=100; // +0x1a138/+0x1a13c.
    std::int32_t configMovement=0,configCursor=1,configFixScreen=0; // Original mobile preferences.
    std::int32_t configSoundtrack=-1; // Desktop: -1 inherits the existing host preference; 0/1 is an explicit choice.
    std::array<std::array<std::uint8_t,16>,3> sharedAbilities{}; // +0x214f4, indexed by current item bag.
    std::array<std::array<std::uint8_t,32>,3> sharedMagic{};
    unsigned bagSide=0;
    std::array<int,5> recollect{10,10,10,10,10};
    int selectAbilityCount=0; // +0x21528; rebuilt scratch list, not persistent equipped abilities.
    int learnedEntryCount=0; // +0x17654, cleared unconditionally by LevelUp.
    std::vector<std::pair<int,int>> learnedEntries; // AddAp's ordered (kind, id) result.
    std::array<int,128> selectAbilities{}; // +0x2152c, includes Memorandom's -1 consumed cells.
    StoryBoosts boosts; // FFSeraph player boosts; original play keeps the defaults.
    std::int32_t experienceRate=0,gilRate=0,apRate=0; // +0x169d4/+0x169d8/+0x169dc
    BattleRandom random;
};
}
