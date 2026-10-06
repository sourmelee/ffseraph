#include "battle_initiative.h"
#include "battle_state_replay.h"
#include <iostream>
#include <random>
using namespace seraph;
using battle_test::require;
namespace {
void arm(const std::filesystem::path& path) {
    unsigned count=0;const auto package=oracle::load(path);
    for(const auto& c:package.at("document").at("vectors").array) {
        if(!c.object.count("driver") || c.at("driver").string()!="init") continue;
        auto s=battle_test::decode(c.at("state"));const auto& expect=c.at("expect");
        s.battle.view().put32(0x7e88,c.at("state").at("aux").at("bcx2").at("escape_frames").number());
        auto expected=s.battle;expected.view().put32(0x7e88,expect.at("aux").at("bcx2").at("escape_frames").number());
        if(expect.at("bcx").object.count("start_flags")) expected.view().put32(0x7de8,expect.at("bcx").at("start_flags").number());
        initBattleStatus(s.battle,unsigned(s.partyCount),s.game.random,[&](unsigned slot)->const MemberStatusImage* {
            const auto it=s.actorMembers.find(int(slot));return it==s.actorMembers.end()?nullptr:&it->second;
        });
        require(s.battle.words==expected.words,"ARM init scalar result or unrelated BC/actor byte differs");
        require(s.game.random.used()==std::size_t(expect.at("rand_used").number()),"ARM init RNG count differs");
        for(const auto& [slot,actor]:expect.at("actors").object) {
            // ARM result_state carries changes, not a new sparse full image.
            BattleImage<0x840> want,got;battle_test::unruns(want.view(),c.at("state").at("actors").at(slot).at("b"));
            battle_test::unruns(want.view(),actor.at("b"));got.view().copy(0,s.battle.actor(unsigned(std::stoi(slot))).bytes());
            for(const auto off:{8,0x4f0,0x648}) got.view().put64(unsigned(off),0);
            require(got.words==want.words,"ARM complete actor image differs");
            if(c.at("state").at("actors").at(slot).at("member").type!='n') {
                MemberStatusImage member;battle_test::unruns(member.view(),c.at("state").at("actors").at(slot).at("member"));
                if(actor.at("member").type!='n') battle_test::unruns(member.view(),actor.at("member"));
                require(s.actorMembers.at(std::stoi(slot)).words==member.words,"ARM complete member image differs");
            } else require(!s.actorMembers.count(std::stoi(slot)) && actor.at("member").type=='n',"ARM absent member ownership differs");
        }
        ++count;
    }
    require(count==9,"Frozen init driver inventory changed");
    std::cout<<count<<" isolated ARM InitBtlStatus scalar/RNG/complete actor/member comparisons, 0 failures; whole actions remain pending\n";
}
void branches() {
    std::array<MemberStatusImage,5> members;
    const auto lookup=[&](unsigned slot)->const MemberStatusImage* {return &members.at(slot);};
    auto base=[] {
        BattleState b;b.actor(0).put8(0,1);b.actor(0).put32(0x28,10);b.actor(5).put8(0,1);b.actor(5).put32(0x28,10);b.view().put32(0x7de0,90);return b;
    };
    for(const auto roll:{223,224,238,239}) {
        auto b=base();BattleRandom random;random.inject({unsigned(roll),190});initBattleStatus(b,5,random,lookup);
        require(b.view().u32(0x7de8)==unsigned(roll<224?0:roll<239?1:2) && random.used()==std::size_t(roll<239?1:2),"Initiative threshold/preemptive boundary");
    }
    {auto b=base();BattleRandom random;random.inject({239,191});initBattleStatus(b,5,random,lookup);require(b.view().u32(0x7de8)==4 && random.used()==2,"Back versus sneak roll boundary");}
    for(const auto flags:{1U,2U,4U,8U,26U}) {
        auto b=base();b.view().put32(0x7de8,flags);BattleRandom random;random.inject({255,255});initBattleStatus(b,5,random,{});
        require(b.view().u32(0x7de8)==flags && random.used()==0 && b.view().i32(0x7e88)==90,"Forced low-four bits must suppress all rolls/member lookup");
    }
    {auto b=base();b.actor(5).put32(0xa4,1);BattleRandom random;random.inject({255,255});initBattleStatus(b,5,random,{});require(!random.used() && !b.view().u32(0x7de8),"Boss roll suppression");}
    {auto b=base();b.view().put32(0x7de8,16);BattleRandom random;random.inject({224});initBattleStatus(b,5,random,lookup);require(b.view().u32(0x7de8)==17 && random.used()==1,"Escape-forbidden bit does not suppress roll");}
    // Indexed cancellation: hole1, nonpositive slot0, failure2, success3,
    // slot4 must not roll. Status bits do not exclude level/cancellation scans.
    for(const auto back:{false,true}) {
        auto b=base();b.actor(0).put32(0xb4,0x30);
        for(unsigned slot:{2U,3U,4U}) {b.actor(slot).put8(0,1);b.actor(slot).put32(0x28,10);}
        members={};const auto off=back?0x15c:0x158;members[0].view().put32(off,-1);members[2].view().put32(off,50);members[3].view().put32(off,50);members[4].view().put32(off,100);
        BattleRandom random;random.inject({239,back?191U:190U,50,49,0});initBattleStatus(b,5,random,lookup);
        require(!b.view().u32(0x7de8) && random.used()==4 && b.view().i32(0x7e88)==90,"Cancellation order/strict modifier/status handling");
    }
    {auto b=base();BattleRandom random;random.inject({239,190});bool stopped=false;try {initBattleStatus(b,5,random,{});}catch(const Unsupported&) {stopped=true;}
        require(stopped && random.used()==2 && b.view().u32(0x7de8)==2 && !b.view().u32(0x7e88),"Missing persistent member must retain explicit partial boundary");}
    {auto b=base();b.actor(5).put8(0,2);const auto before=b.words;BattleRandom random;random.inject({0});bool stopped=false;try {initBattleStatus(b,5,random,lookup);}catch(const Unsupported&) {stopped=true;}require(stopped && b.words==before && !random.used(),"Nonbinary presence guard");}
}
void arithmeticAndOwnership() {
    std::mt19937 rng(66);BattleState b;for(auto& word:b.words) word=rng();
    for(unsigned slot=0;slot<13;++slot) b.actor(slot).put8(0,0);
    b.actor(3).put8(0,1);b.actor(3).put32(0x28,3);b.actor(3).put32(0xb4,0x30);
    b.actor(5).put8(0,1);b.actor(5).put32(0x28,2);b.view().put32(0x7de8,26);b.view().put32(0x7de0,90);
    auto expected=b;expected.view().put32(0x7e88,59);BattleRandom random;random.inject({255});initBattleStatus(b,5,random,{});
    require(b.words==expected.words && !random.used(),"Whole image preservation / level ratio / KO-Stone counting / party holes");
    b.view().put32(0x7e00,1);expected=b;expected.view().put32(0x7e80,1);initBattleAmbushDebt(b);require(b.words==expected.words,"Caller debt changed phase/unrelated words");
    b.view().put32(0x7de8,1);expected=b;initBattleAmbushDebt(b);require(b.words==expected.words,"Nonambush caller must preserve old debt");
    struct Case {int party,enemy,unit,frames;};
    for(const auto c:std::array<Case,7>{{{100,1,90,22},{1,100,90,180},{3,2,-90,-59},{3,2,0,0},{1,0x800000,90,22},{1,2,INT32_MAX,-2},{-3,-2,90,90}}}) {
        BattleState t;t.actor(0).put8(0,1);t.actor(0).put32(0x28,c.party);t.actor(5).put8(0,1);t.actor(5).put32(0x28,c.enemy);t.view().put32(0x7de0,c.unit);t.view().put32(0x7de8,8);
        initBattleStatus(t,5,random,{});require(t.view().i32(0x7e88)==c.frames,"Signed ratio/product/truncation/clamp contract");
    }
    {BattleState t;t.view().put32(0x7de0,90);t.view().put32(0x7de8,8);initBattleStatus(t,0,random,{});require(t.view().i32(0x7e88)==90,"Empty party/enemy averages floor to one");}
    {BattleState t;t.actor(0).put8(0,1);t.actor(0).put32(0x28,100);t.actor(1).put8(0,1);t.actor(1).put32(0x28,INT32_MAX);t.actor(2).put8(0,1);t.actor(2).put32(0x28,INT32_MAX);t.actor(5).put8(0,1);t.actor(5).put32(0x28,2);t.view().put32(0x7de0,90);t.view().put32(0x7de8,8);initBattleStatus(t,3,random,{});require(t.view().i32(0x7e88)==22,"Level sum wraps signed32 before averaging");}
    std::cout<<"2 grouped initiative branch/arithmetic/ownership contracts, 0 failures; not new ARM vectors\n";
}
}
int main(int argc,char** argv) {
    try {require(argc==2,"Expected frozen action transport");arm(argv[1]);branches();arithmeticAndOwnership();return 0;}
    catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
