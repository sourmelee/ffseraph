#include "battle_victory.h"
#include "battle_members.h"
#include <algorithm>

namespace seraph {
namespace {
std::int32_t wrap(std::int64_t n) {
    const auto word=std::uint32_t(n);
    return word<=INT32_MAX?std::int32_t(word):std::int32_t(std::int64_t(word)-0x100000000LL);
}
const MemberStatusImage& member(ConstBattleImageView a,const BattlePersistentState& game) {
    const auto h=a.u64(8);
    if(!h || h>std::uint64_t(INT32_MAX)+1) throw Unsupported("BattleScaduleWin requires persistent member ownership");
    const auto found=game.members.find(int(h-1));
    if(found==game.members.end()) throw Unsupported("BattleScaduleWin requires its persistent member record");
    return found->second;
}
std::int32_t bonus(std::int32_t pool,std::int32_t percent) {
    return wrap(std::int64_t(wrap(std::int64_t(percent)*pool)/100)+pool);
}
}
bool checkBattleEnd(BattleState& b,const BattleEndCheckServices& s) {
    unsigned party=0,enemy=0;
    for(unsigned slot=0;slot<13;++slot) {
        const auto a=b.actor(slot);
        if(a.u8(0) && !(a.u8(0xb4)&0xc0U)) {
            if(a.i32(0x14)==0) ++party;else ++enemy;
        }
    }
    if(party && enemy) return false;
    auto v=b.view();v.put8(0x7c4c,0);
    if(!s.cancelMenu) throw Unsupported("CheckBattleEnd requires EndBattleMenu");
    s.cancelMenu();v.put8(0x6e0c,0);
    v.put32(0x7dec,v.u32(0x7dec)|(party?0x100U:0x200U));
    v.put64(0x6e04,0);v.put64(0x6dfc,party?3:4);
    if(party) for(int slot=0;slot<s.activePartyCount;++slot) {
        if(slot>=13) throw Unsupported("CheckBattleEnd party count exceeds native actor ownership");
        if(!s.hideStatus) throw Unsupported("CheckBattleEnd requires SetChrStatusNoDisp");
        s.hideStatus(unsigned(slot));
    }
    return true;
}
void stepBattleVictoryEntry(BattleState& b,const BattleVictoryServices& s) {
    auto v=b.view();
    if(v.i32(0x6e00)!=0)
        throw Unsupported("BattleScaduleWin phase "+std::to_string(v.i32(0x6e00))+" requires victory-pose and reward ownership");
    if(v.u8(0x6e7b)) {
        if(!(v.u8(0x7dd4)&4U) && !(v.u8(0x7de9)&1U)) {
            if(!s.reserveBgm) throw Unsupported("BattleScaduleWin requires ReserveBGM");
            s.reserveBgm(0x25,false);
        }
        for(int slot=0;slot<s.activePartyCount;++slot) {
            if(slot>=13) throw Unsupported("BattleScaduleWin party count exceeds native actor ownership");
            const auto a=b.actor(unsigned(slot));
            if(a.u8(0) && !(a.u32(0xb4)&0xc0U) && !(a.u8(0xb9)&0xcU)) {
                if(!s.moveHome) throw Unsupported("BattleScaduleWin requires original MovePos");
                s.moveHome(unsigned(slot));
            }
        }
        v.put32(0x7df4,v.u32(0x7df4)|4U);
        v.put32(0x7df8,std::max(v.i32(0x7df8),10));
        v.put32(0x7df4,v.u32(0x7df4)|2U);
    }
    v.put32(0x6e00,1);
}
void prepareBattleVictoryRewards(BattleState& b,const BattlePersistentState& game,
    const BattleMemberTables& tables,const BattleVictoryRewardServices& s) {
    auto v=b.view();if(v.i32(0x6e00)!=1) throw Unsupported("Victory reward preparation requires original phase1");
    const int count=s.activePartyCount;
    if(count>13) throw Unsupported("BattleScaduleWin party count exceeds native actor ownership");
    if(v.u8(0x6e7b)) for(int slot=0;slot<count;++slot) {
        const auto a=b.actor(unsigned(slot));
        if(a.u8(0) && !(a.u8(0xb4)&0xc0U) && !(a.u8(0xb9)&0xcU)) {
            if(!s.pose) throw Unsupported("BattleScaduleWin requires original victory animation");
            s.pose(unsigned(slot));
        }
    }
    v.put32(0x7e28,0);v.put64(0x7e20,0);v.put64(0x7e18,0);
    for(int slot=0;slot<count;++slot) {
        const auto a=b.actor(unsigned(slot));
        if(a.u8(0) && a.i32(0x14)==0 && !(a.u8(0xb4)&0xc0U)) {
            const auto m=member(a,game).view();
            for(const auto& p:std::array<std::array<unsigned,2>,5>{{{0x7e18,0x164},{0x7e1c,0x160},{0x7e20,0x168},{0x7e24,0x16c},{0x7e28,0x170}}})
                v.put32(p[0],wrap(std::int64_t(v.i32(p[0]))+m.i32(p[1])));
        }
    }
    const int gil=v.i32(0x7e08);
    if(gil<1) v.put32(0x7e08,0);
    else {
        const auto amount=bonus(gil,v.i32(0x7e1c));v.put32(0x7e08,amount);
        if(!s.addMoney) throw Unsupported("BattleScaduleWin requires original AddMoney");
        s.addMoney(amount);
    }
    const int exp=v.i32(0x7e04);
    if(exp<1) v.put32(0x7e04,0);
    else {
        int amount=bonus(exp,v.i32(0x7e18)),survivors=0;
        for(int slot=0;slot<count;++slot) {
            const auto a=b.actor(unsigned(slot));
            if(a.u8(0) && !(a.u8(0xb4)&0xc0U)) ++survivors;
        }
        if(survivors) amount=std::max(1,amount/survivors);
        v.put32(0x7e04,amount);
    }
    bool eligible=false;
    for(int slot=0;slot<count;++slot) {
        const auto a=b.actor(unsigned(slot));
        if(a.u8(0) && !(a.u8(0xb4)&0xc0U) && canBattleMemberReceiveAp(member(a,game).view(),tables)) {
            eligible=true;break;
        }
    }
    const auto ap=v.i32(0x7e0c);v.put32(0x7e0c,eligible && ap>0?bonus(ap,v.i32(0x7e20)):0);
    if(v.i32(0x7e08)>0 || v.i32(0x7e04)>0 || v.i32(0x7e0c)>0) v.put32(0x6e00,2);
    else {
        if(!(v.u8(0x7ded)&8U)) {
            const auto duration=v.i32(0x7e2c)<1?16U:8U,alpha=v.i32(0x7e2c)<1?255U:128U;
            v.put32(0xbc,duration);v.put32(0xc0,duration);v.put32(0xb4,0);v.put32(0xb8,alpha);
            v.put64(0xac,0xff000000ffULL);v.put32(0xa8,(v.u32(0xa8)&0xfffffff0U)|3U);
            v.put32(0x7df4,v.u32(0x7df4)|0x20U);
        }
        v.put32(0x6e00,300);
    }
}
}
