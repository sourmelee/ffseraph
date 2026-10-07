#include "battle_screen_replay.h"
#include <iostream>
#include <random>

using namespace seraph;
using battle_test::require;
namespace {
template<class F> void unsupported(F call) {
    try {call();}catch(const Unsupported&) {return;}
    throw std::runtime_error("Expected explicit screen word-image boundary");
}
BattleState image() {
    BattleState b;std::mt19937 random(72);for(auto& word:b.words) word=random();return b;
}
void arm(const std::filesystem::path& path) {
    const auto doc=oracle::load(path);std::map<std::string,unsigned> counts;
    for(const auto& c:doc.at("document").at("cases").array) if(screen_test::supports(c.at("case").string())) {
        try {screen_test::replay(c);}catch(const std::exception& e) {throw std::runtime_error(c.at("case").string()+": "+e.what());}
        ++counts[c.at("case").string()];
    }
    require(counts==std::map<std::string,unsigned>{{"bgexec",12},{"scrfx",16},{"shake",12}},"Frozen screen ARM inventory changed");
    std::cout<<"40 complete ARM screen BattleClass/actor/ownership/RNG/hook comparisons, 0 failures; whole actions remain pending\n";
}
void shakes() {
    struct Case {unsigned flags;int x,y,ax,ay,counter,period;unsigned flagsAfter;int xAfter,yAfter,counterAfter;unsigned draws;};
    const Case cases[]={
        {2,0,5,4,8,1,2,2,0,5,1,0},
        {1,0,5,4,8,0,2,1,0,5,1,0},
        {1,0,5,4,8,1,2,3,4,7,0,2},
        {3,0,0,4,8,1,2,1,-4,-8,0,2},
        {1,8,-3,0,-1,0,1,3,8,-3,0,0},
        {1,0,0,4,8,INT32_MAX,0,1,0,0,INT32_MIN,0},
        {1,0,0,4,8,INT32_MAX,INT32_MIN,3,4,8,0,2},
        {0x80000003U,1,2,4,0,-1,0,0x80000001U,-3,2,0,1}
    };
    for(unsigned base:{0xe4U,0x100U}) for(const auto& c:cases) {
        auto b=image();auto v=b.view();v.put32(base,c.flags);v.put32(base+4,c.x);v.put32(base+8,c.y);
        v.put32(base+12,c.ax);v.put32(base+16,c.ay);v.put32(base+20,c.counter);v.put32(base+24,c.period);
        auto expected=b;auto e=expected.view();e.put32(base,c.flagsAfter);e.put32(base+4,c.xAfter);
        e.put32(base+8,c.yAfter);e.put32(base+20,c.counterAfter);
        BattleRandom random;random.inject({3,7});battleShakeExec(b,base,random);
        require(b.words==expected.words && random.used()==c.draws,"Shake counter/sign/zero-offset/amplitude/wrap or full-image preservation differs");
    }
}
void layers() {
    struct Case {unsigned mode;int fade,flash,repeats;unsigned after;int fadeAfter,flashAfter,repeatsAfter;};
    const Case cases[]={
        {0,7,2,3,0,7,2,3},{3,1,2,3,3,0,2,3},{3,0,2,3,2,0,2,3},
        {7,0,2,3,15,5,2,3},{15,0,2,3,6,5,2,3},{7,INT32_MIN,2,3,15,5,2,3},
        {49,0,2,2,49,0,1,2},{49,0,0,0,1,0,0,0},{49,0,0,2,49,0,3,1},
        {49,0,0,1,1,0,3,0},{49,0,0,-1,33,0,3,-2},
        {49,0,0,INT32_MIN,33,0,3,INT32_MAX},
        {55,0,0,1,15,5,3,0},{51,0,0,-1,34,0,3,-2},
        {0x8000000fU,0,2,3,0x80000006U,5,2,3}
    };
    for(unsigned base:{0x50U,0x7cU,0xa8U}) for(const auto& c:cases) {
        auto b=image();auto v=b.view();v.put32(base,c.mode);v.put32(base+0x14,c.fade);v.put32(base+0x18,5);
        v.put32(base+0x20,c.flash);v.put32(base+0x24,3);v.put32(base+0x28,c.repeats);
        auto expected=b;auto e=expected.view();e.put32(base,c.after);e.put32(base+0x14,c.fadeAfter);
        e.put32(base+0x20,c.flashAfter);e.put32(base+0x28,c.repeatsAfter);
        battleScreenEffectExec(b,base);
        require(b.words==expected.words,"Layer flash/fade sequencing, negative repeats, signed wrap or complete-image preservation differs");
    }
}
void screenOrder() {
    auto b=image();auto v=b.view();
    for(unsigned base:{0x50U,0x7cU,0xa8U}) for(unsigned i=0;i<11;++i) v.put32(base+i*4,0);
    for(unsigned base:{0xe4U,0x100U}) for(unsigned i=0;i<7;++i) v.put32(base+i*4,0);
    const auto neutral=b.words;BattleRandom noSource;battleMainScreen(b,noSource);
    require(b.words==neutral && noSource.used()==0,"Neutral reached screen tail must preserve every word without requiring RNG");
    for(unsigned base:{0xe4U,0x100U}) {v.put32(base,1);v.put32(base+12,10);v.put32(base+16,10);v.put32(base+24,1);}
    v.put32(0x50,3);v.put32(0x64,1);
    v.put32(0x7c,49);v.put32(0xa0,3);v.put32(0xa4,1);
    v.put32(0xa8,15);v.put32(0xc0,5);
    auto expected=b;auto e=expected.view();
    e.put32(0x100,3);e.put32(0x104,2);e.put32(0x108,3);
    e.put32(0xe4,3);e.put32(0xe8,4);e.put32(0xec,5);
    e.put32(0x64,0);e.put32(0x7c,1);e.put32(0x9c,3);e.put32(0xa4,0);
    e.put32(0xa8,6);e.put32(0xbc,5);
    BattleRandom random;random.inject({1,2,3,4});battleMainScreen(b,random);
    require(b.words==expected.words && random.used()==4,"Main tail must draw actor x/y before background x/y and update A/C/B without touching actor/frame ownership");
    const auto before=b.words;const auto draws=random.used();
    unsupported([&] {battleShakeExec(b,UINT32_MAX,random);});
    unsupported([&] {battleScreenEffectExec(b,BattleState::size-4);});
    require(b.words==before && random.used()==draws,"Invalid native screen image guard partially mutated BC or RNG");
}
}
int main(int argc,char** argv) {
    try {
        require(argc==2,"Expected frozen battle routines transport");arm(argv[1]);shakes();layers();screenOrder();
        std::cout<<"3 grouped source/shake/layer/order/wrap contracts, 0 failures; no new ARM vectors\n";
        return 0;
    }catch(const std::exception& e) {std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
