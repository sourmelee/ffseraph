#include "battle_death.h"
#include "battle_action_exec.h"
#include "battle_scheduler_main.h"
#include <algorithm>
namespace seraph {
namespace {
template<class F,class... A> auto call(const F& f,const char* name,A... args) {
    if(!f)throw Unsupported(std::string("Death requires native ")+name);return f(args...);
}
std::int32_t wrap(std::int64_t n) {const auto v=std::uint32_t(n);return v<=INT32_MAX?std::int32_t(v):std::int32_t(std::int64_t(v)-0x100000000LL);}
unsigned actor(std::uint64_t h) {const auto n=battleActorSlot(h);if(!n||*n<0||*n>=13)throw Unsupported("ClearCommand requires its original queued actor");return unsigned(*n);}
unsigned ring(int n){if(n<0||n>=13)throw Unsupported("ClearCommand ready-ring index outside original owner");return unsigned(n);}
}
void clearBattleGuard(BattleState& b,unsigned slot,const BattleDeathServices& s) {
    auto a=b.actor(slot);auto state=a.u32(0xb8);
    if(state&0x3140000U){if(state&0x2000000U)a.put32(0x638,0);if(state&0x40000U)a.put64(0x4d8,0);state&=0xfcebffffU;}
    auto current=state&0xfff7ffffU;a.put32(0x1fc,0);a.put32(0xb8,current);
    if(state&0x200000U){a.put32(0x638,0);a.put32(0x500,0);a.put32(0xb8,state&0xffd7ffffU);call(s.clearWaitEffect,"ClsWaitEffect",slot);current=state=a.u32(0xb8);}
    if(state&0x800000U){current&=0xff7fffffU;a.put32(0xb8,current);}
    auto act=a.u32(0xc0);if(act&0x100U){act&=0xfffffeffU;a.put32(0xc0,act);}
    if(current&0x10000000U)a.put32(0xb8,current&0xefffffffU);
    if(act&0x100000U)a.put32(0xc0,act&0xffefffffU);
}
void clearBattleDeadStatus(BattleState& b,unsigned slot,const BattleDeathServices& s) {
    auto a=b.actor(slot);a.put32(0x408,0);call(s.clearGuard,"ClsChrGuard",slot);auto act=a.u32(0xc0);
    if(act&4U){a.put64(0x204,0);a.put32(0xc0,act&~4U);call(s.clearWaitEffect,"ClsWaitEffect",slot);act=a.u32(0xc0);}
    auto current=act;if(act&8U){a.put64(0x20c,0);current=act&~8U;a.put32(0xc0,current);}
    if(act&16U){a.put64(0x214,0);a.put32(0xc0,current&~16U);}
    const auto status=a.u32(0xb4);a.put32(0x138,16);a.put64(0x140,0x2000000020ULL);a.put32(0x14c,32);
    a.put32(0xb4,status&(a.i32(0x14)==1?0xffff80c0U:0xffff80f0U));a.put32(0xb0,0);
    for(unsigned off=0x1b0;off<0x1f0;off+=8)a.put64(off,0);a.put64(0xa8,100);
    a.put32(0xb8,a.u32(0xb8)&0x430000U);a.put32(0xbc,a.u32(0xbc)&0x4008000U);
    for(unsigned off=0x1f0;off<0x260;off+=8)a.put64(off,0);
    for(unsigned k=0;k<18;++k)if(a.u32(0x9c)&(1U<<k))call(s.setMagicStatus,"SetMagicStatus",slot,k,10);
}
void clearBattleCommand(BattleState& b,unsigned slot) {
    auto a=b.actor(slot);auto v=b.view();a.put32(0xb0,0);a.put32(0x638,0);a.put32(0x420,0);a.put64(0xa8,100);
    a.put64(0xb8,a.u64(0xb8)&0xffc7ffff3fff0bffULL);a.put32(0xc0,a.u32(0xc0)&0x81f8071fU);
    a.put32(0x470,UINT32_MAX);a.put64(0x418,0);a.put64(0x468,0xffffffff00000000ULL);
    for(unsigned k=0;k<32;k+=8){a.put64(0x448+k,0);a.put64(0x424+k,0);}
    for(unsigned queue=0;queue<2;++queue){const unsigned head=queue?0x8058:0x7fe8,tail=head+4,base=queue?0x8060:0x7ff0;
        std::vector<unsigned> keep;const auto end=ring(v.i32(tail));auto at=ring(v.i32(head));
        for(unsigned n=0;n<13&&at!=end;++n){const auto h=v.u64(base+8*at);v.put64(base+8*at,0);at=(at+1)%13;v.put32(head,at);if(!h)break;
            const auto other=actor(h);if(b.actor(other).i32(4)!=a.i32(4)){v.put64(0x80c8+8*keep.size(),h);keep.push_back(other);}}
        for(unsigned other:keep)if(queue)battleAddCommandQueue(b,other);else battleAddMenuQueue(b,other);
    }
}
void addBattleDropItem(BattleState& b,int item) {
    if(item<1)return;auto v=b.view();const auto count=v.u32(0x7e2c);
    for(unsigned k=0;k<10;++k){if(count==k){v.put32(0x7e30+4*k,item);v.put32(0x7e58+4*k,v.u32(0x7e58+4*k)+1U);v.put32(0x7e2c,count+1U);return;}
        if(v.i32(0x7e30+4*k)==item){v.put32(0x7e58+4*k,v.u32(0x7e58+4*k)+1U);return;}}
}
void addBattleEnemyDropData(BattleState& b,BattlePersistentState& g,unsigned count,unsigned slot) {
    const auto a=b.actor(slot);if(a.i32(0x14)!=1)return;if(count>5)throw Unsupported("Enemy drops require the original five-party partition");
    const auto mon=g.monsters.find(a.i32(0x10));if(mon==g.monsters.end())throw Unsupported("Enemy drops require the actual monster definition");const auto m=mon->second.view();
    std::array<std::uint32_t,5> bonus{};constexpr unsigned fields[]{0x164,0x160,0x168,0x16c,0x170};
    for(unsigned i=0;i<count;++i){const auto p=b.actor(i);if(!p.u8(0)||p.i32(0x14)!=0||(p.u8(0xb4)&0xc0U))continue;
        const auto h=p.u64(8);if(!h||h>std::uint64_t(INT32_MAX)+1||!g.members.count(int(h-1)))throw Unsupported("Enemy drops require the actual member owner");
        const auto member=g.members.at(int(h-1)).view();for(unsigned k=0;k<5;++k)bonus[k]+=member.u32(fields[k]);}
    auto v=b.view();for(unsigned k=0;k<5;++k)v.put32(0x7e18+4*k,bonus[k]);
    const auto total=[&](unsigned off,int rate,int value,int cap){const auto next=wrap(std::int64_t(wrap(std::int64_t(rate)*value)/100)+v.i32(off));v.put32(off,std::min<int>(next,cap));};
    // A boosted rate multiplies in 64 bits; the original scale is untouched.
    const auto boosted=[&](StoryBoosts::Id id,int value){const int rate=g.boosts.rate(id);
        return rate==100?value:int(std::min<std::int64_t>(std::int64_t(value)*rate/100,9999999));};
    total(0x7e04,g.experienceRate,boosted(StoryBoosts::experience,m.i32(0x10)),9999999);
    total(0x7e08,g.gilRate,boosted(StoryBoosts::gil,m.i32(0x14)),9999999);
    total(0x7e0c,g.apRate,boosted(StoryBoosts::ability,m.u8(0x18)),999);
    const int rate=m.u8(0x3c);if(!rate)return;const int base=rate*256;
    if(g.random.rand(0xff00)>wrap(std::int64_t(wrap(std::int64_t(wrap(bonus[3]))*base)/100)+base))return;
    const int common=m.u8(0x3d),rare=m.u8(0x3e),rareBonus=wrap(bonus[4]);int weight=common+rare;
    if(rareBonus>0)weight=wrap(std::int64_t(wrap(std::int64_t(rareBonus)*rare)/100)+weight);
    int roll=wrap(std::int64_t(g.random.rand(wrap(std::int64_t(weight)+1)))-common);
    if(roll<1){addBattleDropItem(b,m.i16(0x40));return;}roll=wrap(std::int64_t(roll)-rare);
    if(rareBonus>0)roll=wrap(std::int64_t(roll)-wrap(std::int64_t(rareBonus)*rare)/100);
    if(roll<=0)addBattleDropItem(b,m.i16(0x42));
}
void deadBattleCharacter(BattleState& b,BattlePersistentState& g,unsigned count,unsigned slot,bool checkHook,const BattleDeathServices& s) {
    auto a=b.actor(slot);if(a.u8(0x62f))return;
    if(checkHook&&a.i32(0x18)!=-1&&call(s.hasDeathScript,"death script lookup",a.i32(0x18))&&!(a.u8(0xc1)&2U)){a.put32(0xbc,a.u32(0xbc)|0x10000000U);return;}
    if(a.i32(0x14)==1){if(!(a.u8(0xbe)&4U)&&!(a.u32(0xc0)&0x80000U)){if(!(a.u8(0xb4)&128U))addBattleEnemyDropData(b,g,count,slot);a.put32(0xc0,a.u32(0xc0)&0xfff7ffffU);}
        if(!call(s.objectVisible,"object draw owner",slot)){resetBattleAction(b,slot);a.put32(0xb4,a.u32(0xb4)|128U);if(!a.u8(0x628))call(s.setObjectVisible,"static visibility",slot,false);else call(s.setAnimation,"SetAnimeID",slot,9);}
        else{const auto result=a.u32(0xbc);const int action=a.u8(0x628)?24:result&0x10000U?27:result&0x20000U?23:(a.u8(0xa4)&4U)&&!(result&0x40000U)?25:24;call(s.startAction,"SetStartAction",slot,action,false);}
        auto v=b.view();v.put32(0x7e00,v.u32(0x7e00)-1U);v.put32(0x7dec,v.u32(0x7dec)|0x4000U);
    }
    a.put32(0x30,0);clearBattleDeadStatus(b,slot,s);a.put32(0xb4,a.u32(0xb4)|128U);
    if(a.i32(0x14)==0)call(s.setPlayerModel,"SetBtlPlayerModel",slot);clearBattleCommand(b,slot);call(s.initATBWait,"InitATBWait",slot);
}
}
