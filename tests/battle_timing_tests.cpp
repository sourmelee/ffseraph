#include "battle_timing_replay.h"
#include <iostream>
#include <random>
using namespace seraph;
using battle_test::require;
namespace {
void arm(const std::filesystem::path& path) {
    const auto doc=oracle::load(path);std::map<std::string,unsigned> counts;
    for(const auto& c:doc.at("document").at("cases").array) if(timing_test::supports(c.at("case").string())) {
        try {timing_test::replay(c);} catch(const std::exception& e) {throw std::runtime_error(c.at("case").string()+": "+e.what());}
        ++counts[c.at("case").string()];
    }
    require(counts==std::map<std::string,unsigned>{{"atbwait",12},{"basetimer",6},{"startatb",12},{"timer",8}},"Frozen timing ARM inventory changed");
    std::cout<<"38 complete ARM timing actor/BC/ownership/RNG/hook comparisons, 0 failures; whole actions remain pending\n";
}
BattleState pair() {
    BattleState b;b.view().put32(0x7de0,90);
    for(unsigned slot:{0U,5U}) {auto a=b.actor(slot);initBattleActor(a);a.put8(0,1);a.put32(0x14,slot?1:0);a.put32(0x68,slot?20:10);}
    return b;
}
void rows() {
    struct C {int x,y,ox,oy;float w,h,ow,oh;int row,other;};
    for(const auto c:std::array<C,8>{{
        {0,0,1,0,32,48,32,48,1,0},{0,0,1,0,34,48,32,48,0,0},
        {0,0,1,47,32,48,32,48,0,0},{0,0,1,46,32,48,32,48,1,0},
        {0,0,1,0,32,1.5f,32,1.5f,0,0},{0,0,1,0,32,10,32,100,0,0},
        {0,0,1,0,32,100,32,10,1,0},{0,-10,1,-9,31.5f,48.5f,30,48.5f,1,0}}}) {
        BattleState b;std::mt19937 rng(69);for(auto& word:b.words) word=rng();
        for(unsigned i=0;i<13;++i) b.actor(i).put8(0,0);
        for(unsigned i:{5U,7U}) {auto a=b.actor(i);a.put8(0,1);a.put32(0xb4,0);}
        b.actor(5).put32(0x63c,c.x);b.actor(5).put32(0x640,c.y);
        b.actor(7).put32(0x63c,c.ox);b.actor(7).put32(0x640,c.oy);
        auto expected=b;expected.actor(5).put32(0xa0,c.row);expected.actor(7).put32(0xa0,c.other);
        checkBattleEnemyPosition(b,[&](unsigned slot) {return slot==5?std::array<float,2>{c.w,c.h}:std::array<float,2>{c.ow,c.oh};});
        require(b.words==expected.words,"Row overlap/tie/truncation/asymmetric height or complete-image preservation differs");
    }
    for(unsigned status:{64U,128U,192U}) {
        auto b=pair();b.actor(6).put8(0,1);b.actor(6).put32(0xb4,status);b.actor(6).put32(0xa0,7);
        auto expected=b;expected.actor(5).put32(0xa0,0);
        checkBattleEnemyPosition(b,[](unsigned slot) {require(slot==5,"Dead/Stone model read");return std::array<float,2>{32,48};});
        require(b.words==expected.words,"Absent/dead/Stone/party row preservation differs");
    }
    auto b=pair();b.actor(5).put32(0xa0,9);const auto before=b.words;
    bool stopped=false;try {checkBattleEnemyPosition(b,{});}catch(const Unsupported&) {stopped=true;}
    require(stopped && b.words==before,"Missing model ownership synthesized a row");
}
void initiative() {
    for(unsigned flags:{0U,1U,2U,3U,4U,26U}) {
        auto b=pair();b.view().put32(0x7de8,flags);BattleRandom random;random.inject({7,3});BattleStartATBWork work;
        setBattleStartATB(work,b,5,random,{});
        const auto p=b.actor(0),e=b.actor(5);
        require(work.completed && work.nextActor==13 && b.view().i32(0x7e8c)==10,"ATB startup completion/base differs");
        require(p.i32(0x40c)==1440 && e.i32(0x40c)==((flags&1)?1440:720),"Start threshold or preemptive enemy debt differs");
        require(p.i32(0x408)==((flags&1)?1440:(flags&2)?0:420) && e.i32(0x408)==((flags&1)?0:(flags&2)?720:90),"Start gauge / flag precedence differs");
        require(random.used()==((flags&3)?0:2),"Random draw count/order for present living actors differs");
        const auto before=b.words;setBattleStartATB(work,b,5,random,{});require(b.words==before && random.used()==((flags&3)?0:2),"Completed start replayed RNG or reset");
    }
    auto b=pair();b.actor(0).put32(0xb4,128);b.actor(0).put32(0x13c,50);
    b.actor(2).put8(0,1);b.actor(2).put32(0x68,30);b.actor(2).put32(0xb4,64);b.actor(2).put32(0x13c,100);
    BattleRandom random;random.inject({6});BattleStartATBWork work;setBattleStartATB(work,b,3,random,{});
    require(b.view().i32(0x7e8c)==20 && !b.actor(0).i32(0x408) && !b.actor(2).i32(0x408) && b.actor(0).i32(0x40c)==1440 && random.used()==1,"SPD counts KO/Stone with holes; dead actors reset but do not roll");
    b.actor(0).put32(0x68,INT32_MAX);b.actor(2).put32(0x68,INT32_MAX);initBattleBaseTimer(b,3);require(b.view().i32(0x7e8c)==1,"SPD sum signed32 wrap differs");
    initBattleBaseTimer(b,0);require(b.view().i32(0x7e8c)==1,"Empty party base must be one");
}
void expiryAndResume() {
    auto b=pair();b.view().put32(0x7e8c,10);auto a=b.actor(0);
    a.put32(0xc0,28);a.put32(0x204,1);a.put32(0x208,200);a.put32(0x20c,1);a.put32(0x210,150);a.put32(0x214,1);a.put32(0x218,150);
    a.put32(0xb4,0x600);a.put32(0x238,1);a.put32(0x23c,1);a.put8(0x504,0);a.put32(0xbc,0x380000);
    BattleATBWaitWork work;bool stopped=false;
    try {initBattleATBWait(work,b,0,{});}catch(const Unsupported& e) {stopped=std::string(e.what()).find("ClsWaitEffect")!=std::string::npos;}
    require(stopped && work.phase==BattleATBWaitWork::clearWait && !a.u64(0x204) && a.u32(0xc0)==24 && a.i32(0x238)==1,"Boost expiry must retain before ownership service");
    const auto before=b.words;try {initBattleATBWait(work,b,0,{});}catch(const Unsupported&) {}
    require(b.words==before,"Blocked effect retry repeated a decrement");
    unsigned clears=0,actions=0;BattleATBServices services;services.clearWaitEffect=[&](unsigned slot) {require(slot==0,"Expiry effect actor differs");++clears;};
    stopped=false;try {initBattleATBWait(work,b,0,services);}catch(const Unsupported& e) {stopped=std::string(e.what()).find("SetStartAction")!=std::string::npos;}
    require(stopped && clears==1 && work.phase==BattleATBWaitWork::startWaitAction && a.u32(0xb4)==0x200 && !a.u32(0xc0) && a.i32(0x23c)==1 && !a.u32(0xbc) && a.i32(0x40c)==1440,"Expiry ordering before walk-back differs");
    services.startAction=[&](unsigned slot,int action,bool pushed) {require(slot==0 && action==16 && pushed,"Walk-back operands");++actions;a.put32(0xb4,a.u32(0xb4)|0x800);};
    initBattleATBWait(work,b,0,services);
    require(work.phase==BattleATBWaitWork::done && actions==1 && clears==1 && a.u32(0xb4)==0x800 && !a.i32(0x23c),"Callback mutation re-read / berserk expiry differs");
    const auto done=b.words;initBattleATBWait(work,b,0,services);require(b.words==done && clears==1 && actions==1,"Completed reset replayed callees");
    a.put32(0xbc,0x1000000);b.view().put32(0x7df0,0x200);const auto skipped=b.words;work={};initBattleATBWait(work,b,0,{});require(b.words==skipped && work.phase==BattleATBWaitWork::done,"Counterattack skip changed state");
    b.view().put32(0x7df0,0);a.put32(0xc0,4);a.put32(0x204,INT32_MIN);a.put32(0x208,100);work={};initBattleATBWait(work,b,0,services);require(!a.u64(0x204) && clears==2,"Signed turn expiry at INT32_MIN differs");
}
void startResume() {
    auto b=pair();b.view().put32(0x7de8,2);b.actor(5).put32(0xb4,0x400);b.actor(5).put32(0x238,1);b.actor(5).put8(0x504,0);
    BattleRandom random;random.inject({7});BattleStartATBWork work;bool stopped=false;
    try {setBattleStartATB(work,b,5,random,{});}catch(const Unsupported&) {stopped=true;}
    require(stopped && work.baseInitialized && work.nextActor==5 && work.wait.phase==BattleATBWaitWork::startWaitAction && !random.used(),"Start failed to retain exact actor/callee stage");
    const auto before=b.words;try {setBattleStartATB(work,b,5,random,{});}catch(const Unsupported&) {}require(b.words==before,"Start retry reset a prior actor");
    BattleATBServices services;unsigned actions=0;services.startAction=[&](unsigned slot,int,bool) {require(slot==5,"Resumed wrong actor");++actions;};
    setBattleStartATB(work,b,5,random,services);require(work.completed && actions==1 && b.actor(5).i32(0x408)==720 && !random.used(),"Start did not finish from retained callee");
}
}
int main(int argc,char** argv) {
    try {require(argc==2,"Expected frozen battle transport");arm(argv[1]);rows();initiative();expiryAndResume();startResume();
        std::cout<<"4 grouped row/initiative/expiry/resume contracts, 0 failures; no new ARM vectors\n";return 0;
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
