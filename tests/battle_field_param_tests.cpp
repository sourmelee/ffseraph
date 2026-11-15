#include "battle_field_param.h"
#include "battle_physical.h"
#include "battle_poison.h"
#include "battle_spells.h"
#include "battle_tables.h"
#include <iostream>
#include <random>

using namespace seraph;
namespace {
void require(bool ok,const char* why) {if(!ok) throw std::runtime_error(why);}
template<class F> void unsupported(F call) {
    try {call();}catch(const Unsupported&) {return;}
    throw std::runtime_error("Expected explicit CalcBattleFieldParam ownership boundary");
}
BattleState image() {
    BattleState b;std::mt19937 random(75);
    for(auto& word:b.words) word=random();
    for(unsigned slot=0;slot<13;++slot) b.actor(slot).put8(0,0);
    b.view().put32(0x7de0,90);return b;
}
BattleMagicImage song(int amount,int regen,int mask,int negate=0,int opposite=0,unsigned flags=0) {
    BattleMagicImage m;std::mt19937 random(750);
    for(auto& word:m.words) word=random();
    auto v=m.view();v.put16(0x2a,std::uint16_t(amount));v.put16(0x2c,std::uint16_t(regen));
    v.put16(0x2e,std::uint16_t(mask));v.put16(0x24,std::uint16_t(negate));
    v.put16(0x26,std::uint16_t(opposite));v.put16(0x42,flags);return m;
}
void sing(BattleState& b,unsigned slot,std::uint32_t side,int id) {
    auto a=b.actor(slot);a.put8(0,1);a.put32(0xb8,0x81200081);
    a.put32(0x14,side);a.put32(0x500,std::uint32_t(id));
}
using Table=std::array<std::int32_t,12>;
void tables(BattleState& b,const Table& combined={},const Table& second={}) {
    for(unsigned k=0;k<12;++k) {
        b.view().put32(0x11c+4*k,std::uint32_t(combined[k]));
        b.view().put32(0x160+4*k,std::uint32_t(second[k]));
    }
}
void resetTimers(BattleState& b) {
    const auto period=b.view().u32(0x7de0)<<2;
    b.view().put32(0x14c,period);b.view().put32(0x150,period);
}
void same(const BattleState& actual,const BattleState& expected,const char* why) {
    require(actual.words==expected.words,why);
}
void persistentSame(const BattlePersistentState& actual,const BattlePersistentState& expected) {
    require(actual.magic.size()==expected.magic.size() && actual.members.size()==expected.members.size()
        && actual.items.size()==expected.items.size() && actual.monsters.size()==expected.monsters.size()
        && actual.commands.size()==expected.commands.size(),"Persistent battle record ownership changed");
    for(const auto& entry:expected.magic) require(actual.magic.at(entry.first).words==entry.second.words,"Song magic record changed");
    for(const auto& entry:expected.members) require(actual.members.at(entry.first).words==entry.second.words,"Persistent member changed");
    for(const auto& entry:expected.items) require(actual.items.at(entry.first).words==entry.second.words,"Persistent item changed");
    for(const auto& entry:expected.monsters) require(actual.monsters.at(entry.first).words==entry.second.words,"Persistent monster changed");
    for(const auto& entry:expected.commands) require(actual.commands.at(entry.first).words==entry.second.words,"Persistent command changed");
    require(actual.random.used()==expected.random.used() && actual.random.injected()==expected.random.injected()
        && actual.magicCount==expected.magicCount && actual.monsterCount==expected.monsterCount
        && actual.itemCount==expected.itemCount,"CalcBattleFieldParam consumed RNG or changed declared tables");
}
void noSongAndWrappingTimers() {
    BattlePersistentState persistent; persistent.random.inject({71,93});persistent.random.rand(10);
    persistent.members[2].words.fill(0x13572468);persistent.items[3].words.fill(0xfefdfcfb);
    persistent.monsters[5].words.fill(0x01020304);persistent.commands[7].words.fill(0x98765432);
    persistent.magic[9]=song(4,8,63);const auto original=persistent;
    struct Case {std::uint32_t unit,period;};
    const Case cases[]={{90,360},{0,0},{UINT32_MAX,0xfffffffc},{0x80000000,0},
        {0x7fffffff,0xfffffffc},{0x40000001,4}};
    for(const auto& test:cases) {
        auto b=image();b.view().put32(0x7de0,test.unit);
        // Absent singing slots and a present nonsinger must not fetch magic.
        for(unsigned slot=0;slot<13;++slot) b.actor(slot).put32(0xb8,0x200000);
        b.actor(6).put8(0,1);b.actor(6).put32(0xb8,0xffdfffff);
        auto expected=b;tables(expected);
        expected.view().put32(0x14c,test.period);expected.view().put32(0x150,test.period);
        calcBattleFieldParam(b,persistent);
        same(b,expected,"No-song table clears, timer wrapping or unrelated BC/actor bytes differ");
        persistentSame(persistent,original);
    }
}
void masksAndOverride() {
    auto b=image();BattlePersistentState p;p.magic[17]=song(17,29,63,7,9,0x77ff);
    sing(b,0,0,17);Table combined{17,29,29,17,17,17};auto expected=b;tables(expected,combined);
    const auto original=p;calcBattleFieldParam(b,p);
    same(b,expected,"All six modifier slots, HP/MP override, own side or nonmatching flags differ");persistentSame(p,original);
    b=image();p.magic[18]=song(23,-9,0x28,0,2,0x800);sing(b,12,0,18);
    Table opposite{};opposite[9]=23;opposite[11]=23;expected=b;tables(expected,opposite,opposite);resetTimers(expected);
    calcBattleFieldParam(b,p);
    same(b,expected,"Last actor, opposite side, second table or selected mask was skipped");
}
void strictStrengthAndIndexedTies() {
    for(unsigned negativeFirst:{0U,1U}) {
        auto b=image();BattlePersistentState p;p.magic[0]=song(17,0,1,int(negativeFirst));
        p.magic[1]=song(17,0,1,int(!negativeFirst));sing(b,0,0,0);sing(b,1,0,1);
        Table combined{};combined[0]=negativeFirst?-17:17;auto expected=b;tables(expected,combined);resetTimers(expected);
        calcBattleFieldParam(b,p);same(b,expected,"Equal absolute strength must keep first indexed actor, including sign");
        // A strictly stronger last slot replaces earlier entries; songs do not add within a table.
        sing(b,12,0,2);p.magic[2]=song(23,0,1,1);combined[0]=-23;
        expected=b;tables(expected,combined);resetTimers(expected);calcBattleFieldParam(b,p);
        same(b,expected,"Stronger last-slot song did not replace, or same-table songs were accumulated");
    }
}
void independentTablesAndTimerCancellation() {
    auto b=image();BattlePersistentState p;
    p.magic[0]=song(7,19,7);p.magic[1]=song(7,19,3,1,2,0x800);
    sing(b,0,0,0);sing(b,5,1,1);
    Table combined{};combined[2]=19;Table second{};second[0]=-7;second[1]=-19;
    auto expected=b;tables(expected,combined,second);expected.view().put32(0x14c,360);
    calcBattleFieldParam(b,p);
    same(b,expected,"Two-table cancellation must reset only HP timer and preserve the independent second table");
    b=image();p.magic[2]=song(32767,0,63);p.magic[3]=song(32767,0,63,0,0,0x800);
    sing(b,0,1,2);sing(b,12,1,3);combined={};second={};
    for(unsigned k=6;k<12;++k) {combined[k]=65534;second[k]=32767;}
    expected=b;tables(expected,combined,second);calcBattleFieldParam(b,p);
    same(b,expected,"Independent full-strength tables did not combine into signed32 words for side1");
}
void signedAmountsAndMasks() {
    for(int amount:{-32768,-1,0}) {
        auto b=image();BattlePersistentState p;p.magic[0]=song(amount,0,-1,1);
        sing(b,0,0,0);auto expected=b;tables(expected);resetTimers(expected);calcBattleFieldParam(b,p);
        same(b,expected,"Signed incoming amount must be compared directly; negative/zero strengths cannot populate a cleared table");
    }
    auto b=image();BattlePersistentState p;p.magic[0]=song(-32768,31,-1,1);sing(b,0,0,0);
    Table combined{};combined[1]=-31;combined[2]=-31;auto expected=b;tables(expected,combined);calcBattleFieldParam(b,p);
    same(b,expected,"Signed all-bits mask or positive HP/MP override with negative base differs");
    b=image();p.magic[1]=song(13,-1,0x40);sing(b,0,0,1);
    expected=b;tables(expected);resetTimers(expected);calcBattleFieldParam(b,p);
    same(b,expected,"Bits above the six physical field parameters must not index another word");
    b=image();p.magic[2]=song(9,-1,6);sing(b,0,1,2);combined={};combined[7]=9;combined[8]=9;
    expected=b;tables(expected,combined);calcBattleFieldParam(b,p);
    same(b,expected,"Nonpositive regen override must fall back to the base amount for HP and MP");
}
void nativeOwnerBoundaries() {
    auto b=image();BattlePersistentState p;sing(b,0,0,-1);
    auto expected=b;tables(expected);unsupported([&] {calcBattleFieldParam(b,p);});
    same(b,expected,"Missing actual magic owner must retain initial table clears without inventing a zero magic or resetting timers");
    b=image();p.magic[0]=song(17,0,1);sing(b,0,0,0);sing(b,12,1,99);
    Table early{};early[0]=17;expected=b;tables(expected,early);
    unsupported([&] {calcBattleFieldParam(b,p);});
    same(b,expected,"A later missing magic owner must retain preceding actor contribution and defer table merge/timer reset");
    for(auto side:{2U,UINT32_MAX}) {
        b=image();sing(b,0,side,0);expected=b;tables(expected);
        unsupported([&] {calcBattleFieldParam(b,p);});
        same(b,expected,"Selected own-side outside the physical tables must retain at the index boundary");
    }
    b=image();p.magic[1]=song(9,0,0);sing(b,0,UINT32_MAX,1);
    expected=b;tables(expected);resetTimers(expected);calcBattleFieldParam(b,p);
    same(b,expected,"No selected mask bit must not fabricate an unused original table index");
    b=image();p.magic[2]=song(9,0,1,0,2);sing(b,0,3,2);
    Table opposite{};opposite[0]=9;expected=b;tables(expected,opposite);resetTimers(expected);calcBattleFieldParam(b,p);
    same(b,expected,"Opposite side is the original low-bit complement, not an own-side validation");
}
void fieldElementLifecycle() {
    BattleState b;BattlePersistentState p;auto v=b.view();
    auto m=p.magic[1].view();
    m.put16(0x2a,125);m.put16(0x2c,5);m.put8(0x3d,1);
    v.put32(0x7db8,1);v.put32(0x7de0,7);
    std::vector<std::pair<unsigned,bool>> events;
    const BattleFieldElementPalette palette=[&](unsigned mask,bool expires){events.emplace_back(mask,expires);};
    activateBattleFieldElement(b,p,false,palette);
    require(v.u32(0x154)==1&&v.i32(0x158)==125&&v.i32(0x15c)==560&&
        !v.i32(0x7db8)&&!v.i32(0x7df8)&&v.u8(0x20),"ARM activation without a scheduler wait");
    for(bool physical:{false,true}) {
        require(calcBattleElementPoint(b,0,1,physical)==20&&calcBattleElementPoint(b,0,2,physical)==16,
            "Only matching magic and weapon elements receive the field factor");
    }
    m.put8(0x3d,2);v.put32(0x7db8,1);v.put32(0x7df8,12);v.put32(0x7df4,4);
    activateBattleFieldElement(b,p,true,palette);
    require(v.u32(0x154)==2&&v.i32(0x15c)==560&&v.i32(0x7df8)==12&&v.u32(0x7df4)==6,
        "The new cast replaces the old element and preserves a longer wait");
    v.put32(0x15c,32);v.put32(0x14c,64);
    require(!advanceBattlePoisonInterval(b,{}, {},nullptr,palette)&&v.i32(0x15c)==16&&v.i32(0x14c)==48,
        "Normal interval advances the field and side timers by sixteen");
    v.put32(0x7df8,0);v.put8(0x20,0);
    require(advanceBattlePoisonInterval(b,{}, {},nullptr,palette)&&!v.i32(0x15c)&&v.i32(0x14c)==48&&
        v.i32(0x7df8)==8&&v.u32(0x7df4)==6&&v.u8(0x20)&&v.u32(0x154)==2&&v.i32(0x158)==125&&
        calcBattleElementPoint(b,0,2,false)==16&&p.random.used()==0&&
        events==std::vector<std::pair<unsigned,bool>>{{1,false},{2,false},{2,true}},
        "ARM expiry reverses the active tint, yields before side work, and restores neutral damage");
}
void retailBattlefieldCasts(const std::filesystem::path& assets) {
    BattlePersistentState p;
    loadBattleTables(p,Bytes::load(assets/"boot_data.dat"));
    constexpr unsigned caster=5;
    for(const int id:{265,266,267,394,484,508}) {
        const bool enemy=id>=394;
        const unsigned element=id==265||id==394?1:id==266||id==484?2:4;
        const int effect=element==1?127:element==2?132:133;
        // Synthetic roster and RNG, with the original spell record.
        BattleState b;
        auto v=b.view(),a=b.actor(caster);
        v.put32(0x81c0,UINT32_MAX);
        v.put32(0x7de0,7);
        for(unsigned i=0;i<13;++i)v.put32(0x8138+4*i,UINT32_MAX);
        for(unsigned i:{0U,1U,caster}) {
            auto actor=b.actor(i);
            actor.put8(0,1);
            actor.put32(4,i);
            actor.put32(0x14,i==caster);
            actor.put32(0x30,100);
            actor.put32(0x38,50);
        }
        b.actor(1).put32(0xb4,0x80);
        a.put8(0x628,1);
        a.put32(0x468,1);
        a.put32(0x46c,id);
        a.put32(0x434,8);
        p.random.inject({0});
        unsigned messages=0,effects=0,tints=0;
        BattleActionServices action;
        action.hideStatus=[](unsigned){};
        action.setAnimation=[](unsigned,int){};
        action.waitAnimation=[](unsigned){};
        BattleSpellServices spell;
        spell.message=[&](const std::string&,int index,int){require(index==-2,"Original spell name");++messages;};
        spell.effect=[&](int bank,int index,int base,int target,int,int priority,int,bool) {
            require(bank==4&&index==effect&&base==int(caster)&&target==0&&priority==7,"Original all-actor shared effect");
            ++effects;
        };
        spell.activateParameters=[&](bool wait){
            require(!wait&&v.i32(0x7db8)==id&&(v.u32(0x7df0)&2U),"Hit queues the original battlefield change");
            require(v.u32(0x7f08)==2&&v.u64(0x7f10)==battleActorHandle(0)&&v.u64(0x7f18)==battleActorHandle(caster),
                "All living targets in slot order");
            activateBattleFieldElement(b,p,wait,[&](unsigned mask,bool expire){require(mask==element&&!expire,"Original tint activation");++tints;});
        };
        setBattleStartAction(b,p,caster,2,action);
        const auto before=b.words;
        spell.retainHPFamilyBoundary=true;
        unsupported([&]{execBattleSpellAction(b,p,5,caster,action,spell);});
        require(b.words==before&&!p.random.used(),"Historical failure retains its pre-cast state");
        spell.retainHPFamilyBoundary=false;
        for(unsigned step=0;step<16&&a.u8(0x504);++step)
            execBattleSpellAction(b,p,5,caster,action,spell);
        require(!a.u8(0x504)&&messages==1&&tints==1&&effects==1,"Battlefield action retires after one tint and effect");
        require(v.u32(0x154)==element&&v.i32(0x158)==(enemy?150:125)&&v.i32(0x15c)==(enemy?1120:560)&&!v.i32(0x7db8),
            "Retail enemy or internal factor and duration");
        require(a.i32(0x38)==50&&b.actor(0).i32(0x30)==100&&!b.actor(0).i32(0xc8)&&p.random.used()==unsigned(!enemy),
            "Preserve HP and MP, and consume only the original opposite-side hit roll");
    }
}
}
int main(int argc,char** argv) {
    try {
        noSongAndWrappingTimers();masksAndOverride();strictStrengthAndIndexedTies();
        independentTablesAndTimerCancellation();signedAmountsAndMasks();nativeOwnerBoundaries();
        fieldElementLifecycle();
        require(argc==2,"Expected retail asset root");
        retailBattlefieldCasts(argv[1]);
        std::cout<<"7 grouped battle field contracts and 6 retail casts passed\n";
        return 0;
    }catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
