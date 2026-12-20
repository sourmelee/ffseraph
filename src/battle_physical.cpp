#include "battle_physical.h"
#include <algorithm>

namespace seraph {
namespace {
// Frozen FFOracle 0.13.0 physical.py; signed ARM words are wrapped explicitly so
// host overflow/negative shifts cannot alter damage or random-call order.
std::int32_t s32(std::int64_t n) {
    const auto u=std::uint32_t(n);
    return std::int32_t(u<=INT32_MAX?std::int64_t(u):std::int64_t(u)-0x100000000LL);
}
std::int32_t product(std::int64_t a,std::int64_t b) {
    return s32(std::uint32_t(std::uint64_t(std::uint32_t(a))*std::uint32_t(b)));
}
std::int32_t divide(std::int64_t a,std::int64_t b) {
    if(!b) throw Unsupported("Physical resolution requires a nonzero original divisor");
    return s32(a/b);
}
std::int32_t asr(std::int64_t n,unsigned bits) {
    const auto x=s32(n);
    return x>=0?std::int32_t(std::uint32_t(x)>>bits):
        std::int32_t(-1-std::int64_t(std::uint32_t(-1-std::int64_t(x))>>bits));
}
std::int64_t magnitude(std::int32_t n) {return n<0?-std::int64_t(n):n;}
unsigned bit(std::uint32_t n,unsigned shift) {return (n>>shift)&1U;}
void addFlags(BattleImageView a,unsigned at,std::uint32_t flags) {a.put32(at,a.u32(at)|flags);}
const MemberStatusImage* member(const BattlePersistentState& g,ConstBattleImageView a) {
    const auto h=a.u64(8);
    if(!h) return nullptr;
    if(h>std::uint64_t(INT32_MAX)+1) throw Unsupported("Physical resolution has an invalid persistent member handle");
    const auto it=g.members.find(int(h-1));
    if(it==g.members.end()) throw Unsupported("Physical resolution requires its bound persistent member");
    return &it->second;
}
ConstBattleImageView requireMember(const BattlePersistentState& g,ConstBattleImageView a) {
    const auto m=member(g,a);
    if(!m) throw Unsupported("Physical resolution requires its actual persistent member owner");
    return m->view();
}
bool ranged(const BattlePersistentState& g,int id) {
    const auto it=g.items.find(id);
    return it!=g.items.end() && (it->second.view().u16(0x26)&0x20U);
}
std::int32_t boosted(std::int32_t stat,ConstBattleImageView a,unsigned passive) {
    const bool own=(a.u32(0xc0)&4U)!=0,other=(a.u32(0xb8)&0x4000000U)!=0;
    const auto bonus=(own?std::int64_t(a.i32(0x208)):0)+(other?std::int64_t(a.i32(passive)):0);
    const int count=int(own)+int(other);
    return bonus>0?divide(product((count<2?0:100-100*count)+bonus,stat),100):stat;
}
void clampHPPending(BattleImageView a) {
    if(a.i32(0xc8)<=-10000) a.put32(0xc8,-9999);
    else if(a.i32(0xc8)>=10000) a.put32(0xc8,9999);
}
bool statusEligible(ConstBattleImageView a,ConstBattleImageView t) {
    return !(t.u32(0xb4)&0xc0U) && !(t.u32(0xb8)&0xc00U) && !t.i32(0xa4) &&
        !(t.u32(0x94)&a.u32(0x8c)) && !(t.u32(0xb4)&a.u32(0x8c)&0xfffffeffU) && a.i32(0x90)>0;
}
}

std::int32_t calcBattleElementPoint(BattleState& b,unsigned target,std::uint32_t element,bool physical) {
    auto t=b.actor(target);const auto v=b.view();
    int e=v.i32(0x15c)<1 || !(v.u32(0x154)&element)?16:divide(product(v.i32(0x158),16),100);
    const int mode=t.i32(0x220);
    const bool shifted=physical && (t.u32(0xb8)&0x400000U) && (t.u32(0x224)&element);
    bool skipHalf=false;
    if(shifted && mode==1) {e=divide(product(e,24),16);addFlags(t,0xbc,0x1000);}
    else {
        if(t.u32(0x70)&element) e=divide(product(e,24),16);
        if(shifted && mode==2) {e=divide(e,2);addFlags(t,0xbc,0x1000);skipHalf=true;}
    }
    if(!skipHalf) {
        if(t.u32(0x74)&element) e=divide(e,2);
        if(shifted && mode==3) {addFlags(t,0xbc,0x1000);return 0;}
    }
    if(t.u32(0x78)&element) e=0;
    if(shifted && mode==4) {addFlags(t,0xbc,0x1000);return s32(-std::int64_t(e));}
    return t.u32(0x7c)&element?s32(-std::int64_t(e)):e;
}
std::int32_t calcBattleRacePoint(ConstBattleImageView t,std::uint32_t mask) {
    return ((t.u32(0x84)&mask)?24:16)>>((t.u32(0x88)&mask)?1:0);
}
std::int32_t calcBattleRevisionDamage(BattleState& b,const BattlePersistentState& g,unsigned attacker,std::int32_t damage,bool physical) {
    auto a=b.actor(attacker);const auto status=a.u32(0xb4);int v;
    if(physical) {
        v=asr((bit(status,9)?std::int64_t(asr(damage,1)):0)+damage,bit(status,14));
        if(status&0x30U) v=0;
    } else {
        v=asr(asr(damage,bit(status,3)),bit(status,14));
        if(status&0x20U) v=0;
    }
    if(a.u8(0) && a.i32(0x14)==0) {
        const auto m=requireMember(g,a);
        const auto rate=std::clamp(std::int64_t(m.i32(physical?0x184:0x188))+100,std::int64_t(0),std::int64_t(200));
        v=std::max<int>(0,divide(product(rate,v),100));
    }
    if(a.u32(0xb8)&0x80000U) {addFlags(a,0xc0,0x80000000);v=divide(product(a.i32(0x200),v),100);}
    return divide(product(a.i32(0xa8),v),100);
}
bool checkBattleEquipFlag(const BattlePersistentState& g,ConstBattleImageView a,std::uint32_t mask) {
    if(!a.u8(0) || a.i32(0x14)!=0) return false;
    const auto m=member(g,a);if(!m) return false;
    for(unsigned k=0;k<5;++k) {
        const int id=m->view().i16(0x4e +2*k);if(id<1) continue;
        const auto it=g.items.find(id&0xffff);
        if(it!=g.items.end() && (it->second.view().u16(0x26)&mask)) return true;
    }
    return false;
}
bool battleAttackRangeBack(const BattleState& b,const BattlePersistentState& g,unsigned attacker) {
    const auto a=b.actor(attacker);
    auto flags=[&]{return !(a.u32(0xbc)&0x2000U) && !(a.u32(0xb8)&0x8400U) && !checkBattleEquipFlag(g,a,0x2000);};
    if(a.i32(0x14)!=0) return flags();
    auto ability=[&]{return !(requireMember(g,a).u32(0x12c)&0x10U) && flags();};
    if(a.i32(0x174)==-1) {
        unsigned n=0;
        if(a.i32(0x164)>0 && a.i32(0x16c)>0) n=ranged(g,a.i32(0x164));
        if(a.i32(0x168)<1 || a.i32(0x170)<1) return a.u8(0x15c)?ability():(n?false:ability());
        n+=ranged(g,a.i32(0x168));
        if(!a.u8(0x15c) || n!=2) return a.u8(0x15c)?ability():(n?false:ability());
        return false;
    }
    return a.i32(0x17c)!=0 && ranged(g,a.i32(0x17c))?false:ability();
}
bool battlePhysicalAttackHit(BattleState& b,BattlePersistentState& g,unsigned attacker,unsigned target) {
    const auto a=b.actor(attacker),t=b.actor(target);const auto act=a.u32(0xc0);
    if(((act&0x2000U) && t.i32(0xa4)) || ((act&0x4000U) && (t.u32(0xb4)&0x2000U))) return false;
    if((a.u32(0xb8)&0x2000U) || (t.u32(0xb4)&0x2000030U)) return true;
    const auto evade=(t.u32(0xb4)&4U)?divide(t.i32(0x5c),2):t.i32(0x5c);
    const auto roll=g.random.rand(10000);
    const auto chance=divide(s32((std::int64_t(a.i32(0x54))-evade)*10000+1480000),255);
    return roll<=asr(chance,bit(a.u32(0xb4),2));
}
bool battleIsBothHand(const BattlePersistentState& g,unsigned hand,int memberIndex) {
    if(hand>=2) return false;
    const auto found=g.members.find(memberIndex);
    if(found==g.members.end()) throw Unsupported("IsBothHand requires its original indexed member");
    const auto m=found->second.view();const int id=m.i16(0x4e +2*hand);if(!id) return false;
    const auto item=g.items.find(id);if(item==g.items.end()) throw Unsupported("IsBothHand requires the original equipped item");
    const auto flags=item->second.view().u16(0x26);
    return (flags&1U) || ((m.u8(0x12c)&2U) && (flags&2U));
}
bool checkBattleCritical(BattleState& b,BattlePersistentState& g,unsigned attacker,const BattlePhysicalServices& services) {
    const auto a=b.actor(attacker);
    if((a.u32(0xb4)&0x30U) || !(a.u32(0xc0)&0x800U) || (a.u8(0xbf)&9U)) return false;
    int rate=500;
    if(a.i32(0x14)==0 && member(g,a)) {
        rate=300;
        // ARM guard differs from Ghidra: (h0 | h1) != 0 AND !dual.
        if((a.u32(0x170)|a.u32(0x16c)) && !a.u8(0x15c)) {
            if(!services.isBothHand) throw Unsupported("CheckClitical requires native IsBothHand for the armed party actor");
            rate=services.isBothHand(0,a.i32(4)) || services.isBothHand(1,a.i32(4))?800:500;
        }
    }
    return g.random.rand(10000)<rate;
}
std::int32_t calcBattlePhysicalAttackDamage(BattleState& b,BattlePersistentState& g,unsigned attacker,unsigned target,std::int32_t percent) {
    auto a=b.actor(attacker);const auto t=b.actor(target);const auto v=b.view();
    if(a.u8(0x631)) return s32(std::int64_t(t.i32(0x30))-1);
    if(a.u8(0x154)) return a.i32(0x158);
    std::int64_t weapon;int power;
    if(a.i32(0x14)==0) {
        const auto level=std::max(std::int64_t(0),std::int64_t(divide(product(v.i32(0x11c),a.i32(0x28)),100))+a.i32(0x28));
        const auto strength=boosted(a.i32(0x3c),a,0x240);
        const auto adjusted=std::max(std::int64_t(0),std::int64_t(divide(product(v.i32(0x128),strength),100))+strength);
        weapon=a.i32(0x4c);const auto m=requireMember(g,a);
        if(m.i32(0x1a0)>0) {
            const auto hp=a.i32(0x2c)?divide(product(a.i32(0x30),100),a.i32(0x2c)):0;
            weapon+=divide(product(hp,divide(product(m.i32(0x1a0),weapon),100)),100);
        }
        if(m.i32(0x1a4)>0) {
            const auto hp=a.i32(0x2c)?divide(product(a.i32(0x30),100),a.i32(0x2c)):0;
            weapon+=divide(product(100-std::int64_t(hp),divide(product(m.i32(0x1a4),weapon),100)),100);
        }
        power=std::max<int>(0x40,s32((adjusted*3+level)*4));
    } else {
        const int side=a.i32(0x14);
        if(side<0 || side>1) throw Unsupported("Physical resolution requires an original party/enemy side");
        weapon=std::max(std::int64_t(0),std::int64_t(divide(product(v.i32(0x128+24*unsigned(side)),a.i32(0x4c)),100))+a.i32(0x4c));
        power=product(a.i32(0x50),64);
    }
    if(percent>0) power=divide(product(power,percent),100);
    auto race=a.u32(0xb0);std::uint32_t element;
    if(!(a.u32(0xc0)&0x40000U) || a.i32(0x14)==1) {
        element=a.u32(0xac)?a.u32(0xac):a.u32(0x6c);
        if(!race) race=a.u32(0x80);
    } else element=a.u32(0xac);
    const int elem=calcBattleElementPoint(b,target,element,true);
    const auto spread=std::max<int>(0x80,divide(product(weapon,64),20));
    const bool small=(t.u32(0xb4)&0x30U)!=0;
    int damage=divide(product(product(weapon,small?128:64),a.i32(0x140)),32);
    const auto defense=small?0:asr(asr(product(t.i32(0x58),64),bit(t.u32(0xb4),14)),bit(t.u32(0xb8),19));
    const auto act=a.u32(0xc0);
    if(act&0x10000000U) damage=divide(product(a.i32(0x258),damage),100);
    // The model leaves this addition wide until the following formula store.
    std::int64_t d=damage;
    if(!(act&0x2000000U)) d+=g.random.rand(spread);
    if(!(a.u32(0xb8)&0x4000U)) {
        d=divide(product(t.i32(0x144),std::max(std::int64_t(0),d-defense)),32);
        if(!(elem<0 && t.i32(0x148)<101)) d=divide(product(d,t.i32(0x148)),100);
        if(t.i32(0x14)==0) {
            const auto vitality=std::max<int>(0,boosted(t.i32(0x40),t,0x244));
            d=divide(product(std::max(std::int64_t(0),256-std::int64_t(vitality)),d),256);
        }
        if(t.u32(0xc0)&0x10000000U) d=divide(product(t.i32(0x25c),d),100);
    }
    if(act&0x400U) d=divide(product(d,150),100);
    d=divide(product(d,magnitude(elem)),16);
    d=divide(product(d,calcBattleRacePoint(t,race)),16);
    d=calcBattleRevisionDamage(b,g,attacker,s32(d),true);
    if(battleAttackRangeBack(b,g,attacker)) d=asr(asr(d,a.i32(0xa0)==1?1:0),t.i32(0xa0)==1?1:0);
    int result=asr(product(asr(d,bit(t.u32(0xb8),20)),power),12);
    if(a.u32(0xb4)&0x20U) result=1;
    result=std::max(0,result);return elem<0?-result:result;
}
bool calcBattleAttackAddStatus(BattleState& b,BattlePersistentState& g,unsigned attacker,unsigned target) {
    const auto a=b.actor(attacker),t=b.actor(target);
    return statusEligible(a,t) && g.random.rand(99)<a.i32(0x90) && (t.i32(0x14)==1 || !(t.u8(0xbe)&0x30U));
}
std::int32_t clampBattleHPDelta(const BattleState& b,std::int32_t value) {
    auto n=magnitude(value);
    if(b.view().u32(0x7df0)&0x10000U) {
        const auto cap=n>=10000?std::int64_t(std::uint32_t(n-9999)>>1)+9999:n;
        n=std::min(cap,std::int64_t(99999));
    } else n=std::min(n,std::int64_t(9999));
    return std::int32_t(value>=0?n:-n);
}
void addBattleDamageHP(BattleState& b,unsigned target,std::int32_t value) {
    auto a=b.actor(target);addFlags(a,0xbc,value<0?0x19:0x11);
    a.put32(0xc8,clampBattleHPDelta(b,s32(std::int64_t(a.i32(0xc8))+value)));
}
void addBattleDamageMP(BattleState& b,unsigned target,std::int32_t value) {
    auto a=b.actor(target);addFlags(a,0xbc,value<0?0x29:0x21);
    a.put32(0xd0,s32(std::int64_t(a.i32(0xd0))+value));clampHPPending(a); // Original HP-clamp quirk.
}
std::int32_t calcBattleTargetDivDamage(std::int32_t side,std::int32_t damage,std::int32_t count) {
    if(count<=1) return damage;
    return divide(product(damage,side==0?500:divide(700,count)+300),1000);
}
void setBattleNormalPhysicalAttack(BattleState& b,BattlePersistentState& g,unsigned attacker,unsigned target,bool heal) {
    auto a=b.actor(attacker),t=b.actor(target);const auto targetState=t.u32(0xb8);
    if(targetState&0x808U) {addFlags(t,0xbc,2);return;}
    if(targetState&4U) {
        const auto count=t.i32(0x1dc);t.put32(0x1dc,s32(std::int64_t(count)-1));
        if(std::int64_t(count)-1==0 || count<1) t.put32(0xb8,targetState&0xfffffffbU);
        addFlags(t,0xbc,2);return;
    }
    if(a.u32(0xb8)&0x400U) addFlags(t,0x1a4,0x40);
    if(!battlePhysicalAttackHit(b,g,attacker,target)) {addFlags(t,0xbc,2);return;}
    addFlags(t,0x1a4,a.i32(0x14)==0?0x81:(a.i32(0x14)==1?0x101:1));
    const auto damage=calcBattlePhysicalAttackDamage(b,g,attacker,target,100);
    const auto act=a.u32(0xc0);
    auto value=damage;
    if(heal || (act&0x20040U)) value=(t.u32(0x84)&0x80U)?damage:s32(-std::int64_t(damage));
    const auto element=a.u32(0xac)?a.u32(0xac):a.u32(0x6c);
    unsigned receiver=target;std::optional<unsigned> drainer;
    if((act&0x10080U) || (element&0x100U)) {
        drainer=attacker;
        if(t.u32(0x84)&0x80U) {receiver=attacker;drainer=target;}
        if(act&0x20U) {
            const auto r=b.actor(receiver);
            const auto n=std::min(magnitude(value),std::max(std::int64_t(0),std::int64_t(r.i32(0xd4))+r.i32(0x38)));
            value=s32(value>=0?n:-n);
        }
    }
    auto r=b.actor(receiver);
    if(r.u8(0xbb)&1U) value=0;
    if(!(act&0x20U)) {
        const int sign=value<0?-1:1;
        const auto amount=value<0?magnitude(value):std::min(std::max(std::int64_t(0),std::int64_t(r.i32(0xcc))+r.i32(0x30)),magnitude(value));
        const auto gain=amount*sign;
        if(drainer) {
            auto d=b.actor(*drainer);addFlags(d,0xbc,gain<0?0x19:0x11);
            d.put32(0xc8,clampBattleHPDelta(b,s32(std::int64_t(d.i32(0xc8))+gain)));
        }
        addFlags(r,0xbc,value<1?0x11:0x19);
        r.put32(0xc8,clampBattleHPDelta(b,s32(std::int64_t(r.i32(0xc8))-value)));
        if(!(a.u8(0xbf)&8U) && a.i32(4)!=r.i32(4) && a.i32(0x14)!=r.i32(0x14)) {
            if(a.i32(0x14)==0 && gain!=0 && (a.u32(0xc0)&0x8000U)) {
                const auto m=requireMember(g,a);
                if(m.i32(0x144)>0) {
                    auto x=std::min(std::int64_t(r.i32(0x30)),magnitude(divide(product(m.i32(0x144),value),100)))*sign;
                    if(receiver!=attacker || drainer!=attacker) {
                        if(receiver==attacker) x=-x;
                        addBattleDamageHP(b,attacker,s32(x));
                    }
                }
            }
            if(r.i32(0x14)==0 && value>0) {
                const auto m=requireMember(g,r);
                if(m.i32(0x148)>0) {
                    const int x=std::max<int>(1,divide(product(m.i32(0x148),value),100));
                    addFlags(r,0xbc,x<0?0x29:0x21);r.put32(0xd0,s32(std::int64_t(r.i32(0xd0))+x));clampHPPending(r);
                }
            }
        }
    } else {
        if(drainer) {
            auto d=b.actor(*drainer);addFlags(d,0xbc,value<0?0x29:0x21);
            d.put32(0xd0,s32(std::int64_t(d.i32(0xd0))+value));clampHPPending(d);
        }
        addFlags(r,0xbc,value<1?0x21:0x29);r.put32(0xd0,s32(std::int64_t(r.i32(0xd0))-value));clampHPPending(r);
    }
    if((t.u32(0xbc)&0x10U) && (t.u8(0xb5)&0xcU)) addFlags(t,0xd8,0xc00);
    if((a.u32(0xc0)&0x1000U) && std::int64_t(t.i32(0xc8))+t.i32(0x30)>0 && !(a.u32(0xb8)&0x40000000U) &&
        statusEligible(a,t) && g.random.rand(99)<a.i32(0x90) && (t.i32(0x14)==1 || !(t.u32(0xbc)&0x300000U))) {
        auto mask=a.u32(0x8c);if(r.i32(0x14)==1) mask&=0xffffdfffU;
        addFlags(t,0xbc,0x81);addFlags(t,0xe0,mask);addFlags(a,0xc4,mask);
    }
    if(a.u8(0x630)) return;
    addFlags(r,0xbc,0x20000000);
    if(drainer) addFlags(b.actor(*drainer),0xbc,0x20000000);
}
}
