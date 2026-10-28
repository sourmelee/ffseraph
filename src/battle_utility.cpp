#include "battle_utility.h"
#include "battle_action_request.h"
#include <algorithm>
namespace seraph {
namespace {
int word(std::int64_t n){const auto x=std::uint32_t(n);return x<=INT32_MAX?int(x):int(std::int64_t(x)-0x100000000LL);}
unsigned slot(std::uint64_t h){const auto k=battleActorSlot(h);if(!k||*k<0||*k>=13)throw Unsupported("Reflect requires its original actor owner");return unsigned(*k);}
void clear(BattleImageView v){v.put32(0x7e9c,0);for(unsigned p=0x7ea0;p<=0x7f00;p+=8)v.put64(p,0);}
void kind(unsigned type){if(type!=12&&type!=13)throw Unsupported("Utility status requires original Blink/Reflect kind");}
}
bool calcBattleUtilityMagicStatus(BattleState& b,unsigned k,unsigned type,int duration,unsigned targets){
    kind(type);auto a=b.actor(k);if(a.u32(0x98)&(1U<<type))return false;
    a.put32(0xe8,a.u32(0xe8)|(1U<<type));a.put32(0xec+4*type,targets>1?duration/2:duration);return true;
}
bool setBattleUtilityMagicStatus(BattleState& b,unsigned k,unsigned type,int duration){
    kind(type);auto a=b.actor(k);if(a.u32(0x98)&(1U<<type))return false;const auto old=a.u32(0xb8);
    if(type==12){a.put32(0xb8,old|4U);a.put32(0x1dc,std::min(2,duration));return (old&4U)!=0;}
    a.put32(0xb8,old|0x20U);const int time=word(std::int64_t(b.view().i32(0x7de0))*duration);
    if((old&0x20U)||a.i32(0x1e0)<time){a.put32(0x1e0,time);return (old&0x20U)!=0;}return false;
}
bool checkBattleUtilityMagicInterval(BattleState& b,unsigned k,unsigned type){
    kind(type);if(type==12)return false;auto a=b.actor(k);const int old=a.i32(0x1e0);
    if(old>0){const int next=word(std::int64_t(old)-1);a.put32(0x1e0,next);if(!next){a.put32(0xb8,a.u32(0xb8)&~0x20U);return true;}}return false;
}
void applyBattleDispel(BattleState& b,unsigned k){
    auto a=b.actor(k);for(unsigned p:{0x1c8U,0x1d0U,0x1e4U,0x1dcU,0x1b8U})a.put64(p,0);
    for(unsigned p:{0x1c0U,0x1b4U})a.put32(p,0);
    a.put32(0x138,16);a.put64(0x140,0x2000000020ULL);a.put32(0x14c,32);
    a.put64(0xb4,a.u64(0xb4)&0xffffff43fffffdffULL);a.put32(0xbc,a.u32(0xbc)|0x101U);
}
bool checkBattleMagicReflect(BattleState& b,BattlePersistentState& g,unsigned party,unsigned caster,unsigned target){
    const auto a=b.actor(caster);auto t=b.actor(target);const auto m=g.magic.at(a.i32(0x46c)).view();
    if((a.u32(0xb8)&0x1000U)||!(m.u16(0x42)&1U)||!(t.u32(0xb8)&0x20U)||(t.u32(0xb4)&0xc0U))return false;
    auto v=b.view();unsigned mask=v.u32(0x7e98);if(m.u8(0x3e)==2)mask|=(m.u16(0x40)>>5)&6U;
    if(t.i32(0x14)==0)setBattleRandomTarget(b,g,party,1,mask);else if(t.i32(0x14)==1)setBattleRandomTarget(b,g,party,0,mask);
    bool result=false;if(v.i32(0x7e9c)>0)for(unsigned i=0;i<v.u32(0x7f08);++i){auto x=b.actor(slot(v.u64(0x7f10+8*i)));if(x.i32(4)==t.i32(4)){v.put64(0x7f80+8*i,v.u64(0x7ea0));x.put32(0xbc,x.u32(0xbc)|4U);result=true;break;}}
    clear(v);return result;
}
void selectBattleReflectedTargets(BattleState& b){
    auto v=b.view();clear(v);for(unsigned i=0;i<v.u32(0x7f08);++i){const auto t=b.actor(slot(v.u64(0x7f10+8*i)));if(!(t.u32(0xbc)&4U))continue;
        bool skip=false;for(unsigned j=0;j<v.u32(0x7e9c);++j)if(v.u64(0x7f10+8*j)&&b.actor(slot(v.u64(0x7ea0+8*j))).i32(4)==t.i32(4)){skip=true;break;}
        if(!skip){const auto n=v.u32(0x7e9c);v.put64(0x7ea0+8*n,v.u64(0x7f80+8*i));v.put32(0x7e9c,n+1);}}
}
}
