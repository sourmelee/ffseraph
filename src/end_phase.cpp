#include "seraph.h"

namespace seraph {
bool pollEndWait(State& s,const EndFade& fade) {
    // IsBtlWait c:63294 (timer) and c:63354 (fade). Unknown wait services block.
    if(s.pending & ~0x22U) throw Unsupported("Wait requires unreconstructed action/input/effect service");
    bool waiting=false;
    if(s.pending & 2) {
        if(s.waitAmount<1) s.pending &= ~2U;
        else { waiting=true; --s.waitAmount; }
    }
    if(s.pending & 0x20) {
        if((fade.flags & 0x11)==0) s.pending &= ~0x20U;
        else waiting=true;
    }
    return waiting;
}
void tickEndFade(EndFade& fade) {
    // BattleMain c:63202: phase-6's non-looping fade path. No wall-clock assumption.
    if(fade.flags & ~3U) throw Unsupported("Nonlinear/looping end-fade flags not reconstructed");
    if(fade.flags & 2) {
        if(fade.remaining<1) fade.flags &= ~1U;
        else --fade.remaining;
    }
}
void stepEndPhase(State& s,EndPhase& phase,bool frameActive) {
    // BattleScadule drains pending script/action work BEFORE phase dispatch.
    if(frameActive) throw Unsupported("Script continuation must finish before phase-6 dispatch");
    if(s.pending) throw Unsupported("Wait must be polled before phase-6 dispatch");
    if(phase.sceneRequest) throw Unsupported("EndBattle cleanup and field return not reconstructed");
    if(phase.words[0]!=6) throw Unsupported("Only battle phase 6 is reconstructed here");
    // BattleScaduleEnd c:72223, exact writes. Bit 11 suppresses the fade.
    if(phase.words[1]==0) {
        if(!s.controlFlags) throw Unsupported("Battle control flags not initialized");
        if((*s.controlFlags & (1U<<11))==0) {
            if(phase.fade.flags & ~3U) throw Unsupported("Existing fade state needs unreconstructed effects");
            phase.fade.flags=(phase.fade.flags & ~15U)|3U;
            phase.fade.rawWords={255,255,0,255};
            phase.fade.remaining=phase.fade.total=15;
            s.pending |= 0x20;
        }
        phase.words[1]=1;
    } else if(phase.words[1]==1) phase.sceneRequest=4;
}
}
