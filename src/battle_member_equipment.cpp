#include "battle_members.h"
#include <algorithm>

namespace seraph {
namespace {
int wrap(std::int64_t n) {const auto u=std::uint32_t(n);return u<=INT32_MAX?int(u):int(std::int64_t(u)-0x100000000LL);}
int adjust(int n) {return n>99?100+(n-100)/2:n;}
void clear(BattleImageView v,unsigned first,unsigned n) {for(unsigned i=0;i<n;++i) v.put8(first+i,0);}
}
void setMemberEquipmentStatus(MemberStatusImage& m,const BattlePersistentState& game,const std::vector<PassiveRecord>& defs,
    std::uint32_t jobMask,const std::array<int,5>& recollect,const std::function<void()>& passive) {
    if(!passive) throw Unsupported("Member equipment needs passive ownership");auto v=m.view();const int level=v.i8(0x114)+1;
    for(unsigned off:{0x124,0x130,0x12c}) v.put32(off,0);clear(v,0x138,0x80);v.put32(0x128,jobMask);passive();
    const auto count=v.i16(0x310);if(count<0 || count>128) throw Unsupported("Member selected list outside owner");
    clear(v,0x412,0x82);unsigned ncmd=0;
    auto append=[&](int id){if(ncmd>=64) throw Unsupported("Member commands outside original owner");v.put16(0x414+2*ncmd++,id);v.put16(0x412,ncmd);};
    for(int i=0;i<count;++i) {const auto id=v.i16(0x312+2*i);const auto cmd=defs.at(std::size_t(id)).body[6];if(cmd) append(cmd);}for(int cmd:{2,3,4}) append(cmd);
    if(v.u32(0x12c)&8) for(unsigned i=0;i<5;++i) v.put32(0x1dc+4*i,std::min(255,recollect[i]));
    std::array<int,7> snapshot{};for(unsigned i=0;i<7;++i) {snapshot[i]=v.i32(0x1d4+4*i);v.put32(0x1f0+4*i,snapshot[i]);}
    for(int i=0;i<count;++i) {
        const auto& d=defs.at(std::size_t(v.i16(0x312+2*i))).body;
        for(unsigned j=0;j<8;++j) if(d[1]&(1U<<j)) {const auto off=0x1f0+4*j;v.put32(off,wrap(std::int64_t(v.i32(off))+d[2]));if(d[3]) v.put32(off,wrap(std::int64_t(v.i32(off))+std::max(1,wrap(std::int64_t(j<7?snapshot[j]:0)*d[3])/100)));}
    }
    for(unsigned off:{0x244,0x248,0x24c,0x250,0x23c,0x240,0x254,0x20c,0x260,0x214,0x218,0x21c,0x220,0x224,0x228,0x22c,0x230,0x234}) v.put32(off,0);
    v.put32(0x25c,v.u32(0x124));bool unarmed=true;std::array<int,5> items{};
    auto item=[&](int id){const auto found=game.items.find(id&0xffff);if(found==game.items.end()) throw Unsupported("Member equipment item lacks native table ownership");return found->second.view();};
    for(unsigned slot=0;slot<5;++slot) {
        const int id=items[slot]=v.i16(0x4e +2*slot);if(!id) continue;const auto it=item(id);const unsigned type=it.u8(0x10);
        if(type>=0x10 && type<0x18) {
            for(unsigned k=0;k<4;++k) {const unsigned off=0x214+4*k;v.put32(off,wrap(std::int64_t(v.i32(off))+it.i16(0x38+2*k)));}
            for(unsigned k=0;k<4;++k) {const unsigned off=0x246+2*k;v.put16(off,v.u16(off)|it.u8(0x29+k));}
            v.put16(0x252,v.u16(0x252)|it.u8(0x31));v.put32(0x25c,v.u32(0x25c)|std::uint32_t(std::int32_t(it.i16(0x2e))));if(slot<2) v.put16(0x240+2*slot,type);
        } else if(type<0x1a && ((1U<<type)&0x3000001U)) {if(slot<2) v.put16(0x240+2*slot,type);}
        else {
            unarmed=false;if(slot<2) {const auto h=2*slot;
                v.put16(0x224+h,v.i16(0x224+h)+it.i16(0x38));v.put16(0x228+h,v.i16(0x228+h)+it.i16(0x3a));
                v.put16(0x230+h,v.u16(0x230+h)|it.u8(0x31));v.put16(0x22c+h,v.u16(0x22c+h)|it.u8(0x28));v.put16(0x23c+h,id);v.put16(0x238+h,it.u8(0x30));
                v.put16(0x234+h,v.u16(0x234+h)|it.u16(0x2e));v.put16(0x240+h,type);
            }
        }
        for(unsigned k=0;k<5;++k) {const unsigned off=0x1f8+4*k;v.put32(off,std::clamp(wrap(std::int64_t(v.i32(off))+it.i16(0x40+2*k)),1,255));}
        v.put32(0x260,v.u32(0x260)|it.u32(0x34));const auto kind=it.i16(0x4a);if(kind<1) continue;
        if(kind>=32) throw Unsupported("Equipment modifier outside member owner");const unsigned off=0x138+4*kind;const int amount=it.i16(0x4c);
        v.put32(off,(kind&0xfffe)==0x1a?std::max(v.i32(off),amount):wrap(std::int64_t(v.i32(off))+amount));
    }
    int hitSum=0;unsigned hands=0;
    for(unsigned hand=0;hand<2;++hand) {
        const auto h=2*hand;bool active=false;const auto type=v.u16(0x240+h);const int other=items[1-hand];
        if(type>=1 && type<=15) {
            v.put16(0x224+h,v.i16(0x224+h)+(adjust(v.i32(0x1f8))+level)/8+2);v.put16(0x228+h,v.i16(0x228+h)+(adjust(v.i32(0x1fc))+level)/16);active=true;
            const auto flags=v.u32(0x12c);
            if(!(flags&4) || !other) {if((flags&2) && !other && (item(items[hand]).u16(0x26)&2)) v.put16(0x224+h,int(v.i16(0x224+h))*3/2);}
            else {const auto oi=item(other);if(oi.u8(0x10)>=1 && oi.u8(0x10)<=15 && (item(items[hand]).u16(0x26)&4) && (oi.u16(0x26)&4)) v.put16(0x224+h,int(v.i16(0x224+h))*3/4);}
        } else if(unarmed) {
            if(v.i16(0x23c+h)>=0 && hand==v.u8(0x33)) {active=true;v.put16(0x240+h,0);v.put16(0x224+h,(adjust(v.i32(0x1f8))+level)/8+2);v.put16(0x228+h,(adjust(v.i32(0x1fc))+level)/16+80);}
        } else v.put16(0x23c+h,0xffff);
        v.put16(0x224+h,std::max(0,int(v.i16(0x224+h))));v.put16(0x228+h,std::max(0,int(v.i16(0x228+h))));
        if(active) {hitSum+=v.i16(0x228+h);++hands;v.put16(0x244,v.u16(0x244)|v.u16(0x22c+h));v.put32(0x20c,wrap(std::int64_t(v.i32(0x20c))+v.i16(0x224+h)));v.put16(0x24e,v.u16(0x24e)|v.u16(0x230+h));v.put32(0x254,v.u32(0x254)|std::uint32_t(std::int32_t(v.i16(0x234+h))));}
    }
    v.put32(0x20c,std::max(0,v.i32(0x20c)));v.put32(0x210,std::max(0,hands<=1?hitSum:hitSum/int(hands)));
    for(unsigned off:{0x214,0x21c,0x218,0x220}) v.put32(off,std::max(0,v.i32(off)));
    v.put32(0x1f0,std::min(9999,v.i32(0x1f0)));v.put32(0x1f4,std::min(999,v.i32(0x1f4)));for(unsigned i=0;i<5;++i) v.put32(0x1f8+4*i,std::min(255,v.i32(0x1f8+4*i)));
    v.put32(0x118,std::min(v.i32(0x118),v.i32(0x1f0)));v.put32(0x11c,std::min(v.i32(0x11c),v.i32(0x1f4)));clear(v,0x2b4,0x40);clear(v,0x264,0x28);
}
}
