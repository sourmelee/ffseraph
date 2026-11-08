#include "battle_appearance.h"
#include "battle_actors.h"
#include "battle_magic_factors.h"
#include <iostream>
#include <random>
using namespace seraph;
namespace {
void require(bool ok,const char* why) {if(!ok) throw std::runtime_error(why);}
template<class F> void unsupported(F call) {try {call();}catch(const Unsupported&) {return;}throw std::runtime_error("Expected explicit appearance boundary");}
FieldEffects effects() {return FieldEffects([](int,int)->std::shared_ptr<const EffectData>{return {};},[](int,int){return std::vector<std::array<int,2>>{};});}
void actor(BattleState& b,FieldEffects& e,unsigned slot) {
    auto a=b.actor(slot);initBattleActor(a);a.put8(0,1);a.put32(4,slot);a.put32(0x14,slot<5?0:1);
    a.put64(0x648,std::uint64_t(e.objectPool.allocate())+1);a.put32(0x640,80);a.put32(0x638,3);a.put8(0x628,1);
}
void stacks() {
    std::mt19937 random(68);
    for(int depth:{-1,0,2}) for(bool queued:{false,true}) {
        BattleState b;for(auto& word:b.words) word=random();auto a=b.actor(3);
        a.put32(0x608,depth);a.put8(0x506,queued);b.view().put32(0x6ce8,0);
        auto expected=b;auto x=expected.actor(3);for(unsigned i=0;i<32;++i) x.put8(std::size_t(0x508+depth*32)+i,0);
        x.put32(0x608,std::uint32_t(depth)-1);
        // At depth-1 the cleared cell aliases504..506; the queue byte must
        // be read after the clear, as in the original inline pop.
        if(depth<1) {x.put8(0x504,0);if(x.u8(0x506)) {x.put8(0x506,0);expected.view().put32(0x6ce8,UINT32_MAX);}}
        popBattleAppearanceStack(b,a);require(b.words==expected.words,"Complete BC stack cell/depth/queued alias or wrapping decrement differs");
    }
    BattleState b;b.actor(0).put32(0x608,100);auto before=b.words;unsupported([&]{popBattleAppearanceStack(b,b.actor(0));});require(b.words==before,"Invalid native stack guard mutates actor");
}
void party() {
    struct Case {int edition,side,row;unsigned flags,status,state;int home,current,flip,sequence;bool move;};
    const Case cases[]={
        {0,0,0,0,0,0,424,696,0,13,true}, {0,0,1,0,0,0,436,708,0,13,true},
        {1,0,0,2,0,0,456,456,1,0,false}, {1,0,1,2,0,0,476,476,1,0,false},
        {2,0,0,128,0,0,123,123,3,0,false}, {0,1,0,1,0,0,123,123,3,0,false},
        {0,0,0,0,0x400,0,400,696,0,13,true}, // confusion home uses slot*12+376; BC home remains424
        {0,0,0,0,0,0x400,424,696,3,0,false}, {0,0,0,0,64,0,424,424,3,0,false},
        {0,0,0,0,128,0,424,424,3,0,false}, {0,0,0,128,0,0,424,424,3,0,false},
        {0,0,0,6,0,0,424,424,1,0,false}
    };
    for(const auto& c:cases) {
        auto e=effects();BattleState b;actor(b,e,2);auto a=b.actor(2);a.put32(0xa0,c.row);a.put32(0x14,c.side);
        a.put32(0x63c,123);a.put32(0xb4,c.status);a.put32(0xb8,c.state);a.put32(0xbc,0x8000);
        b.view().put32(0x7de8,c.flags);BattlePlayerModel m;m.placement.flip=3;m.clock.rate=2;m.clock.enabled=false;
        const auto before=b;auto expected=b;if(c.side!=1 && c.edition<2) expected.actor(2).put32(0x63c,c.edition? (c.row?476:456):(c.row?436:424));
        if(!(c.status&0xc0) && !(c.flags&128) && !(c.flags&7) && c.side==0)
            expected.actor(2).put32(0xbc,c.status&0x400?0x8000:0);
        placeBattleParty(b,a,c.edition,m,e);
        require(b.words==expected.words && m.placement.home==std::array<float,3>{float(c.home),80,0}
            && m.placement.current==std::array<float,3>{float(c.current),80,0} && m.placement.flip==unsigned(c.flip)
            && m.placement.moving==c.move && m.clock.sequence==c.sequence && m.clock.phase==0 && m.clock.rate==2 && !m.clock.enabled,"Party home/current/confusion/facing/movement/clock or full BC image differs");
        if(c.move) require(m.placement.from==m.placement.current && m.placement.to==m.placement.home && m.placement.duration==12 && m.placement.elapsed==0 && m.placement.interpolation==0,"Original SetMove work must not Exec early");
        const auto& o=e.objects[std::size_t(a.u64(0x648)-1)];require(o.x==c.current && o.y==80,"Shared object current position disagrees with movement owner");
    }
}
void enemies() {
    for(unsigned animated:{0U,1U}) for(unsigned status:{0U,64U,128U}) for(unsigned state:{0U,0x10000U}) {
        auto e=effects();BattleState b;actor(b,e,8);auto a=b.actor(8);a.put32(0x63c,156);a.put32(0x640,140);
        a.put32(0xb4,status);a.put32(0xb8,state);a.put8(0x628,animated);b.view().put32(0x7de8,1);
        const auto before=b.words;BattlePlayerModel m;m.placement.flip=2;
        placeBattleEnemy(b,a,m,e);require(b.words==before && m.placement.home==std::array<float,3>{156,140,0} && m.placement.current==m.placement.home
            && m.placement.flip==(!animated && !status && !state?1U:2U) && !m.placement.moving,"Static/animated/reserve/stopped enemy facing or BC preservation differs");
    }
}
void waits() {
    auto e=effects();BattleState b;actor(b,e,0);auto a=b.actor(0);PaletteControllers palettes;BattlePlayerModel m;
    a.put8(0x504,0);a.put32(0x638,0);m.clock.phase=4;m.clock.rate=2;m.clock.enabled=false;
    setBattleWaitAnimation(b,a,m,palettes);require(m.clock.sequence==0 && m.clock.phase==0 && m.clock.rate==2 && !m.clock.enabled && !a.u8(0x83c) && a.u8(0x505)==1 && !a.u8(0x834),"Original normal wait animation/display");
    hideBattleStatusDisplay(a);require(!a.u8(0x505) && !a.u8(0x834),"Original NoDisp clears flags only");
    a.put32(0xbc,0x8000);setBattleWaitAnimation(b,a,m,palettes);require(a.u8(0x83c)==1 && m.placement.reverse && (m.placement.flip&1),"Wait facing must use actor result bit15");
    a.put8(0x629,1);const auto before=b.words;const auto calls=m.calls;setBattleWaitAnimation(b,a,m,palettes);require(b.words==before && m.calls==calls,"Wait animation suppression byte must return before facing/selection");
    a.put8(0x629,0);a.put64(0x188,1);unsupported([&]{hideBattleStatusDisplay(a);});a.put64(0x188,0);
    a.put32(0xbc,0);b.view().put32(0x7dec,1);setBattleWaitAnimation(b,a,m,palettes);
    require(a.u8(0x62b)==1 && m.clock.sequence==13 && (m.placement.flip&1) && !m.placement.invisible,"Original idle walk wait branch");
}
void ordered() {
    auto e=effects();BattleState b;actor(b,e,0);actor(b,e,5);b.view().put32(0x7de8,4);b.view().put32(0x7df4,0x100);
    b.view().put32(0x7df8,7);b.actor(0).put32(0xa0,3);b.actor(5).put32(0x63c,156);b.actor(5).put32(0x640,140);
    b.actor(5).put32(0x9c,2);BattleAppearanceWork work;std::array<BattlePlayerModel,13> m;PaletteControllers p;
    unsupported([&]{appearBattleCharacters(work,b,5,0,m,e,p);});const auto retained=b.words;const auto calls=m[0].calls;
    require(work.party==5 && work.enemy==13 && work.status==5 && work.statusBit==1 && !work.completed
        && b.actor(0).i32(0xa0)==0 && b.actor(0).i32(0x608)==-1 && b.actor(5).i32(0x608)==-1 && b.view().u32(0x7df4)==0x100,"Order/back-row flip/pop/status boundary or premature final wait");
    unsupported([&]{appearBattleCharacters(work,b,5,0,m,e,p);});require(b.words==retained && m[0].calls==calls,"Retained timed-status retry repeats earlier stack/row/pose work");
    b.actor(5).put32(0x9c,0);appearBattleCharacters(work,b,5,0,m,e,p);
    require(work.completed && b.view().i32(0x7df8)==7 && b.view().u32(0x7df4)==0x106,"Wait minimum must preserve larger wait and unrelated bits");
    const auto complete=b.words;appearBattleCharacters(work,b,5,0,m,e,p);require(b.words==complete && m[0].calls==calls,"Completed appearance must run once only");
    BattleState empty;BattleAppearanceWork none;appearBattleCharacters(none,empty,0,0,m,e,p);
    require(none.completed && empty.view().i32(0x7df8)==5 && empty.view().u32(0x7df4)==6,"Empty roster still gets original minimum wait");
    BattleState missing;initBattleActor(missing.actor(0));missing.actor(0).put8(0,1);
    BattleAppearanceWork pending;unsupported([&]{appearBattleCharacters(pending,missing,1,0,m,e,p);});
    const auto stopped=missing.words;require(pending.partyPhase==1 && missing.actor(0).i32(0x608)==-1,"Missing object must retain before wait animation dereference");
    unsupported([&]{appearBattleCharacters(pending,missing,1,0,m,e,p);});require(missing.words==stopped,"Missing object retry must not repeat stack pop");
}
void startupStatuses() {
    auto e=effects();BattleState b;actor(b,e,0);actor(b,e,5);
    auto party=b.actor(0),enemy=b.actor(5);
    b.view().put32(0x7de0,124);
    party.put32(0x9c,(1U<<0)|(1U<<1)|(1U<<8));
    party.put32(0x98,1U<<8);
    b.actor(1).put32(0x9c,1U<<1); // Empty slot must be skipped.
    enemy.put32(0x9c,1U<<1);
    BattleAppearanceWork work;std::array<BattlePlayerModel,13> models;PaletteControllers palettes;
    std::vector<std::array<unsigned,2>> order;
    bool ready=false;
    const auto timedStatus=[&](unsigned slot,unsigned type,int duration){
        require(duration==10 && work.party==5 && work.enemy==13,"Timed statuses must follow placement with original duration");
        order.push_back({slot,type});
        if(slot==0 && type==1)require(party.u32(0xb4)&0x2000U,"Float must precede Haste on the same actor");
        if(slot==0 && type==8 && !ready)return false;
        setBattleFactorMagicStatus(b,slot,type,duration);
        return true;
    };
    unsupported([&]{appearBattleCharacters(work,b,5,0,models,e,palettes,timedStatus);});
    require(!work.completed && work.status==0 && work.statusBit==8 && party.i32(0x138)==24 && party.i32(0x1b4)==1240,
        "Haste must apply before the next status boundary");
    require(!b.view().u32(0x7df4) && !enemy.i32(0x1b4),"Final wait and later actors must follow the retained status");
    ready=true;
    appearBattleCharacters(work,b,5,0,models,e,palettes,timedStatus);
    require(work.completed && order==std::vector<std::array<unsigned,2>>{{0,1},{0,8},{0,8},{5,1}},
        "Resume only the retained status and preserve actor and bit order");
    require(!party.i32(0x1bc) && enemy.i32(0x138)==24 && enemy.i32(0x1b4)==1240,
        "Immunity must leave the timer alone and a later actor must receive Haste");
    appearBattleCharacters(work,b,5,0,models,e,palettes,timedStatus);
    require(order.size()==4,"A completed appearance must not apply statuses again");
}
}
int main() {
    try {stacks();party();enemies();waits();ordered();startupStatuses();std::cout<<"6 grouped appearance contracts, 0 failures\n";return 0;}
    catch(const std::exception& e) {std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
