#include "battle_victory.h"
#include <algorithm>

namespace seraph {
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
}
