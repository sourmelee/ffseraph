#include "battle_actors.h"
#include <algorithm>

namespace seraph {
namespace {
std::int32_t s32(std::int64_t n) {
    const auto bits=std::uint32_t(n);
    return std::int32_t(bits<=INT32_MAX?std::int64_t(bits):std::int64_t(bits)-0x100000000LL);
}
int adjusted(int n) {return n<100?n:100+(n-100)/2;}
std::int32_t product(std::int64_t a,std::int64_t b) {
    return s32(std::uint32_t(std::uint64_t(std::uint32_t(a))*std::uint32_t(b)));
}
void clear(BattleImageView v,unsigned begin,unsigned end) {
    Bytes zero;zero.data.resize(end-begin);v.copy(begin,zero);
}
const BattleItemImage& item(const BattlePersistentState& g,int id) {
    if(id<0 || id>=640) throw Unsupported("SetBtlEquipParam: original NULL item dereference outside 0..639");
    const auto found=g.items.find(id);
    if(found==g.items.end()) throw Unsupported("Battle actor requires an owned item definition");
    return found->second;
}
int boost(ConstBattleImageView a,int base,unsigned own,unsigned passive,unsigned bit) {
    const auto act=a.u32(0xc0),state=a.u32(0xb8);
    const bool personal=bit<32 && ((act>>bit)&1),focus=(act&4)!=0,power=(state&0x4000000)!=0;
    int count=int(personal)+int(focus)+int(power);
    const auto bonus=(personal?std::int64_t(a.i32(own)):0)+(focus?std::int64_t(a.i32(0x208)):0)+(power?std::int64_t(a.i32(passive)):0);
    if(bonus>0) return product((count>=2?100-100*count:0)+bonus,base)/100;
    return base;
}
}
void initBattleActor(BattleImageView a) {
    // Frozen derive.INIT_RANGES: bytes outside these ranges are deliberately kept.
    static constexpr std::array<std::array<unsigned,2>,18> ranges={{{0,1},{0x18,0xc4},{0xc8,0x155},{0x158,0x15d},
        {0x160,0x174},{0x178,0x2b0},{0x2b4,0x444},{0x448,0x48c},{0x490,0x4c0},{0x4d0,0x4d4},
        {0x4d8,0x4e0},{0x4e8,0x500},{0x504,0x507},{0x508,0x60c},{0x610,0x633},{0x634,0x650},{0x834,0x835},{0x838,0x83e}}};
    BattleImage<0x840> defaults;auto d=defaults.view();
    for(const auto off:{0x18,0x160,0x164,0x168,0x46c,0x470,0x4f8,0x4fc,0x620,0x624}) d.put32(off,UINT32_MAX);
    d.put32(0xa8,100);d.put32(0x13c,100);d.put32(0x140,32);d.put32(0x144,32);d.put32(0x148,100);d.put32(0x14c,32);d.put32(0x150,100);
    for(unsigned off=0x2b4;off<0x3b4;off+=4) d.put32(off,UINT32_MAX);
    for(unsigned off=0x3f8;off<0x408;off+=4) d.put32(off,UINT32_MAX);
    d.put32(0x504,0x100);d.put32(0x62c,0x10101);d.put32(0x630,1);
    for(const auto& r:ranges) for(unsigned off=r[0];off<r[1];++off) a.put8(off,d.u8(off));
}
void setBattleMemberStatus(BattleImageView a,const MemberStatusImage& member,int id) {
    if(id<0) throw Unsupported("SetMemberStatus requires a persistent member identity");
    const auto m=member.view();a.put64(8,std::uint64_t(id)+1); // Portable persistent-member handle, never an ARM pointer.
    a.put32(0x28,int(m.i8(0x114))+1);a.put32(0x2c,m.u32(0x1f0));a.put32(0x34,m.u32(0x1f4));
    for(const auto& p:std::array<std::array<unsigned,2>,5>{{{0x3c,0x1f8},{0x40,0x200},{0x44,0x204},{0x48,0x208},{0x68,0x1fc}}}) a.put32(p[0],adjusted(m.i32(p[1])));
    for(const auto& p:std::array<std::array<unsigned,2>,6>{{{0x4c,0x20c},{0x54,0x210},{0x58,0x214},{0x5c,0x218},{0x60,0x21c},{0x64,0x220}}}) a.put32(p[0],m.u32(p[1]));
    for(unsigned k=0;k<8;++k) a.put32(0x6c+4*k,m.i16(0x244+2*k));
    a.put32(0x8c,m.u32(0x254));a.put32(0x90,m.u32(0x258));a.put32(0x94,m.u32(0x25c));a.put32(0x98,0);a.put32(0x9c,m.u32(0x260));
}
void setBattleEquipmentParam(BattleImageView a,const MemberStatusImage* member,const BattlePersistentState& g,const std::array<int,2>& ids) {
    a.put32(0x170,0);a.put32(0x16c,0);a.put32(0x164,ids[0]);a.put32(0x168,ids[1]);
    const auto t0=item(g,ids[0]).view().u8(0x10),t1=item(g,ids[1]).view().u8(0x10);
    const bool w0=t0>=1 && t0<=15,w1=t1>=1 && t1<=15;a.put32(0x160,0);
    if(!w0 && !w1) {
        if(a.i32(0x14)==0 && !member) throw Unsupported("SetBtlEquipParam requires the actor's persistent member");
        a.put32(0x160,a.i32(0x14)==0?(1U<<(member->view().u8(0x33)&31)):1U);a.put8(0x15c,0);return;
    }
    a.put8(0x15c,w0 && w1);
    if(w0) {a.put32(0x16c,t0);a.put32(0x160,1);}
    if(!w1) return; // Original early return with a weapon only in hand 0.
    a.put32(0x170,t1);a.put32(0x160,w0?3:2);
}
void setBattleEnemyNumbers(BattleImageView a,const BattleMonsterImage& monster,int id,BattleRandom& random) {
    const auto m=monster.view();a.put8(0,1);a.put32(0x10,id);a.put32(0x14,1);a.put32(0x18,id);
    a.put32(0x28,m.u8(8));a.put32(0x30,m.u32(0xc));a.put32(0x2c,m.u32(0xc));
    a.put32(0x34,m.i32(0xc)/8);a.put32(0x38,m.i32(0xc)/8);a.put32(0x3c,m.u8(8));a.put32(0x40,m.u8(8));
    for(unsigned k=0;k<7;++k) a.put32(0x4c+4*k,m.u8(0x19+k));
    a.put32(0x138,16);a.put32(0x140,32);a.put32(0x144,32);a.put32(0x14c,32);
    a.put32(0x148,m.u8(0x20));a.put32(0x150,m.u8(0x21));a.put32(0x44,m.u8(0x24));a.put32(0x48,m.u8(0x24));
    a.put32(0xa4,m.u8(0x25)&6);const int delta=int(m.u8(0x23))-int(m.u8(0x22));
    a.put32(0x68,int(m.u8(0x22))+(delta>0?random.rand(delta+1):0));
    a.put32(0x6c,0);for(unsigned k=0;k<4;++k) a.put32(0x70+4*k,m.u8(0x27+k));
    a.put32(0x80,m.u8(0x26));a.put32(0x84,m.u8(0x26));a.put32(0x88,0);a.put32(0x8c,m.i16(0x2c));
    a.put32(0x90,m.u8(0x2e));a.put32(0x94,m.i16(0x30));a.put32(0x98,m.u32(0x34));a.put32(0x9c,m.u32(0x38));
    if(m.u32(0x38)&1) a.put32(0xb4,a.u32(0xb4)|0x2000);
    if(m.u8(0x25)&1) a.put32(0xbc,a.u32(0xbc)|0x2000);
    if(!m.u8(0x3f) || m.i16(0x44)<1) a.put32(0xc0,a.u32(0xc0)|2);
    if(m.i32(0x14)<1) a.put32(0xc0,a.u32(0xc0)|1);
    a.put32(0x1c,int(m.i8(0x49))-1);
    // Timed-status application and model/formation placement are later ordered services.
}
void setBattlePlayerNumbers(BattleImageView a,const MemberStatusImage& member,int id) {
    const auto m=member.view();a.put32(0x10,id);a.put32(0x14,0);a.put8(0,1);setBattleMemberStatus(a,member,id);
    a.put32(0x30,m.u32(0x118));a.put32(0x38,m.u32(0x11c));a.put32(0x140,32);a.put32(0x144,32);a.put32(0x138,16);a.put32(0x14c,32);
    a.put32(0xa0,m.u32(0x134));a.put32(0xb4,m.u32(0x120));
    a.put32(0xb8,(a.u32(0xb8)&~0x20000000U)|(m.i32(0x118)<=a.i32(0x2c)/8?0x20000000U:0));
    // SetBtlPlayerAbility, SetBtlPlayerModel and SetStatusPal occur here, before finish.
}
std::int32_t battleMyTimer(const BattleState& b,ConstBattleImageView a) {
    const auto spd=boost(a,a.i32(0x68),0,0x250,32);
    const auto value=s32(std::int64_t(b.view().i32(0x7de0))*b.view().i32(0x7e8c))/std::max(1,spd);
    return std::max(1,s32(std::int64_t(std::max(1,value))*16));
}
void finishBattlePlayerNumbers(BattleImageView a,const MemberStatusImage& member,const BattleState& b,const BattlePersistentState& g) {
    if(a.u32(0xb4)&1) a.put32(0x1d8,s32(std::int64_t(battleMyTimer(b,a))*5)/4);
    a.put8(0x834,1);a.put32(0x838,UINT32_MAX);
    setBattleEquipmentParam(a,&member,g,{member.view().i16(0x4e),member.view().i16(0x50)});
}
std::int32_t battleCharacterParam(const BattleState& b,ConstBattleImageView a,int modifier,int k) {
    int v=0;
    switch(k) {
    case 0:v=a.i32(0x28);break;case 2:v=a.i32(0x4c);break;case 5:v=a.i32(0x138);break;
    case 1:v=boost(a,a.i32(0x3c),0,0x240,32);break;
    case 6:v=boost(a,a.i32(0x68),0,0x250,32);break;
    case 7:v=boost(a,a.i32(0x40),0,0x244,32);break;
    case 3:v=boost(a,a.i32(0x44),0x210,0x248,3);break;
    case 4:v=boost(a,a.i32(0x48),0x218,0x24c,4);break;
    default:break;
    }
    if(modifier>=0) {
        const auto index=std::int64_t(a.i32(0x14))*6+modifier;
        const auto side=index>=0 && index<12?b.view().i32(0x11c+4*unsigned(index)):0;
        v=s32(std::int64_t(s32(std::int64_t(side)*v)/100)+v);
    }
    return std::max(0,v);
}
void setBattleUseWeaponParam(BattleImageView a,const MemberStatusImage* member,const BattlePersistentState& g,int hand) {
    const auto act=a.u32(0xc0);a.put32(0x174,hand);a.put32(0xc0,act&0xfffcffffU);
    const auto h=unsigned((~(a.u32(0x160)+(hand==-1?(a.i32(0x16c+(a.u32(0x160)&1)*4)!=0?1U:0U):std::uint32_t(hand))))&1);
    a.put32(0x178,h);
    if(!(a.u32(0xb4)&0x30) && a.i32(0x16c+4*h)!=0) {
        const auto id=a.i32(0x164+4*h);a.put32(0x17c,id);
        if(id && (act&0x8000)) {const auto found=g.items.find(id);unsigned flags=found==g.items.end()?0:found->second.view().u16(0x26);
            if(g.legacyWeaponPriceFlags&&found!=g.items.end()){
                const auto price=found->second.view().u32(0x14);
                if((price^flags)&0x1800U)g.legacyWeaponPriceFlagsEncountered=true;
                flags=price;
            }
            if(flags&0x800) a.put32(0xc0,a.u32(0xc0)|0x20000);if(flags&0x1000) a.put32(0xc0,a.u32(0xc0)|0x10000);}
    } else a.put32(0x17c,0);
    if(a.i32(0x14)!=0) return;
    if(!member) throw Unsupported("SetUseWeaponParam requires the actor's persistent member");const auto m=member->view();
    if(hand==-1 || a.u32(0x178)>1) {
        a.put32(0x4c,m.u32(0x20c));a.put32(0x54,m.u32(0x210));a.put32(0x6c,m.i16(0x244));a.put32(0x80,m.i16(0x24e));
        a.put32(0x8c,m.u32(0x254));a.put32(0x90,m.u32(0x258));
    } else {
        a.put32(0x4c,m.i16(0x224+2*h));a.put32(0x54,m.i16(0x228+2*h));a.put32(0x8c,m.i16(0x234+2*h));
        a.put32(0x90,m.i16(0x238+2*h));a.put32(0x6c,m.i16(0x22c+2*h));a.put32(0x80,m.i16(0x230+2*h));
    }
}
void initBattleSceneActorPrefix(BattleState& b,int returnMode,unsigned partySlots) {
    if(partySlots>5) throw Unsupported("BattleSceneInit party slots exceed the original actor region");
    auto v=b.view();v.put32(0x6ce8,0);v.put64(0x7fe8,0);v.put32(0x8bb0,returnMode);v.put64(0x8058,0);
    for(unsigned slot=0;slot<13;++slot) {
        auto a=b.actor(slot);initBattleActor(a);a.put32(4,slot);
        v.put64(0x7ff0+8*slot,0);v.put64(0x8060+8*slot,0);v.put64(0x80c8+8*slot,0);
    }
    v.put32(0x6d78,0);clear(v,0x6d80,0x6d80+8*partySlots);
    clear(v,0x7f80,0x7fe8);v.put64(0x28,0);v.put64(0x30,0);v.put64(0x48,0);
    clear(v,0x7e9c,0x7f0c);clear(v,0x7f10,0x7f7c);
    // The original next call is InitEffectWork(0x23), before UI/resource setup.
}
}
