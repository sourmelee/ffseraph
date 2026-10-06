#include "battle_timing.h"
#include <algorithm>
#include <cmath>

namespace seraph {
namespace {
std::int32_t s32(std::int64_t value) {
    const auto bits=std::uint32_t(value);
    return bits<=INT32_MAX?std::int32_t(bits):std::int32_t(std::int64_t(bits)-0x100000000LL);
}
int trunc(float value) {
    if(!std::isfinite(value) || double(value)<INT32_MIN || double(value)>INT32_MAX)
        throw Unsupported("CheckEnemyPosition requires representable original model geometry");
    return int(value);
}
bool living(ConstBattleImageView a) {return a.u8(0) && !(a.u8(0xb4)&0xc0);}
bool expire(BattleImageView a,unsigned off) {
    const auto old=a.i32(off);a.put32(off,s32(std::int64_t(old)-1));
    return old<=1; // Decrement and signed comparison, including wrap at INT32_MIN.
}
}
void checkBattleEnemyPosition(BattleState& b,const BattleRowBox& box) {
    std::array<std::array<float,2>,8> sizes{};
    std::array<int,8> tops{},rights{},ends{};
    // Validate native owners/float conversions before writing any row. No
    // dimensions are synthesized for a missing original object/model owner.
    for(unsigned slot=5;slot<13;++slot) if(living(b.actor(slot))) {
        if(!box) throw Unsupported("CheckEnemyPosition requires original model boxes");
        sizes[slot-5]=box(slot);const auto a=b.actor(slot);const auto size=sizes[slot-5];
        tops[slot-5]=trunc(float(a.i32(0x640))-size[1]*0.5f);
        rights[slot-5]=trunc(size[0]*0.5f+float(a.i32(0x63c)));
    }
    for(unsigned slot=5;slot<13;++slot) if(living(b.actor(slot))) {
        const auto k=slot-5;const auto height=sizes[k][1];
        ends[k]=trunc(height+float(tops[k])-1.0f);
        for(unsigned other=5;other<13;++other) if(living(b.actor(other)))
            (void)trunc(height+float(tops[other-5])-1.0f);
    }
    for(unsigned slot=5;slot<13;++slot) if(living(b.actor(slot))) {
        auto a=b.actor(slot);a.put32(0xa0,0);const auto k=slot-5;
        for(unsigned other=5;other<13;++other) {
            if(other==slot || !living(b.actor(other))) continue;
            const auto j=other-5;
            // Original quirk: the outer monster's height is used for BOTH
            // lower edges; each top uses its own height. Strict 1-pixel margin.
            if(rights[k]<rights[j] && tops[j]<ends[k] &&
                tops[k]<trunc(sizes[k][1]+float(tops[j])-1.0f)) {a.put32(0xa0,1);break;}
        }
    }
}
void initBattleBaseTimer(BattleState& b,unsigned partySlots) {
    if(partySlots>5) throw Unsupported("InitBaseTimer exceeds original party slots");
    std::int32_t total=0;int count=0;
    for(unsigned slot=0;slot<partySlots;++slot) if(b.actor(slot).u8(0)) {
        total=s32(std::int64_t(total)+b.actor(slot).i32(0x68));++count;
    }
    b.view().put32(0x7e8c,std::max(1,count?total/count:total));
}
void initBattleATBWait(BattleATBWaitWork& work,BattleState& b,unsigned slot,const BattleATBServices& services) {
    auto a=b.actor(slot);
    if(work.phase==BattleATBWaitWork::start) {
        if((a.u32(0xbc)&0x1000000) && (b.view().u32(0x7df0)&0x200)) {work.phase=BattleATBWaitWork::done;return;}
        if((a.u32(0xc0)&4) && expire(a,0x204)) {
            a.put64(0x204,0);a.put32(0xc0,a.u32(0xc0)&~4U);work.clearEffect=true;
        }
        work.phase=BattleATBWaitWork::clearWait;
    }
    if(work.phase==BattleATBWaitWork::clearWait) {
        if(work.clearEffect) {
            if(!services.clearWaitEffect) throw Unsupported("InitATBWait retained before ClsWaitEffect ownership");
            services.clearWaitEffect(slot);
        }
        work.phase=BattleATBWaitWork::threshold;
    }
    if(work.phase==BattleATBWaitWork::threshold) {
        a.put32(0x408,0);a.put32(0xbc,a.u32(0xbc)&0xffc7ffffU);
        a.put32(0x40c,std::max(1,s32(std::int64_t(a.i32(0x13c))*battleMyTimer(b,a))/100));
        a.put32(0x13c,100);
        for(const auto pair:std::array<std::array<unsigned,2>,2>{{{8,0x20c},{16,0x214}}})
            if((a.u32(0xc0)&pair[0]) && expire(a,pair[1])) {
                a.put64(pair[1],0);a.put32(0xc0,a.u32(0xc0)&~pair[0]);
            }
        work.phase=BattleATBWaitWork::confuse;
    }
    if(work.phase==BattleATBWaitWork::confuse) {
        const auto status=a.u32(0xb4);
        if((status&0x400) && expire(a,0x238)) {
            a.put32(0xb4,status&~0x400U);work.waitAction=!a.u8(0x504) && !(status&0xc0);
        }
        work.phase=BattleATBWaitWork::startWaitAction;
    }
    if(work.phase==BattleATBWaitWork::startWaitAction) {
        if(work.waitAction) {
            if(!services.startAction) throw Unsupported("InitATBWait retained before SetStartAction(0x10,true)");
            services.startAction(slot,0x10,true);
        }
        work.phase=BattleATBWaitWork::berserk;
    }
    if(work.phase==BattleATBWaitWork::berserk) {
        if((a.u32(0xb4)&0x200) && expire(a,0x23c)) a.put32(0xb4,a.u32(0xb4)&~0x200U);
        work.phase=BattleATBWaitWork::done;
    }
}
void setBattleStartATB(BattleStartATBWork& work,BattleState& b,unsigned partySlots,BattleRandom& random,const BattleATBServices& services) {
    if(work.completed) return;
    if(!work.baseInitialized) {initBattleBaseTimer(b,partySlots);work.baseInitialized=true;}
    for(;work.nextActor<13;++work.nextActor) {
        auto a=b.actor(work.nextActor);
        if(a.u8(0)) {
            initBattleATBWait(work.wait,b,work.nextActor,services);
            if(!(a.u8(0xb4)&0xc0)) {
                const auto threshold=a.i32(0x40c);const auto flags=b.view().u32(0x7de8);
                if(flags&1) {
                    if(a.i32(0x14)!=0) a.put32(0x40c,s32(std::int64_t(threshold)*2));
                    else a.put32(0x408,threshold);
                } else if(flags&2) {
                    if(a.i32(0x14)==1) a.put32(0x408,threshold);
                } else a.put32(0x408,s32(std::int64_t(threshold)*random.rand(8))/24);
            }
        }
        work.wait={};
    }
    work.completed=true;
}
}
