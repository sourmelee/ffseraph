#include "battle_fade.h"
#include <algorithm>

namespace seraph {
void beginBattleSceneFrame(BattleState& b,FieldBattleGame& game) {
    auto v=b.view();
    if(v.i32(0x6de8)!=5) v.put32(0x7dbc,v.u32(0x7dbc)+1U);
    game.softReservation=std::array<int,2>{0,0};
    if(v.i32(0x6de8)!=v.i32(0x6dec)) {
        v.put32(0x6de8,v.u32(0x6dec));v.put32(0x6df8,0);v.put64(0x6df0,0);
    }
}
void stepBattleSceneFade(BattleFadeWork& work,BattleState& b,std::array<BattlePlayerModel,13>& models) {
    auto v=b.view();
    if(v.i32(0x6de8)!=1) throw Unsupported("Battle fade requires original scene state1");
    const int previous=v.i32(0x6df0);
    // Only the reached ten-frame state1 continuation is implemented. Invalid
    // controller work is retained before any partial actor/cache mutation.
    if(previous<0 || previous>9) throw Unsupported("Battle fade counter outside original startup continuation");
    const unsigned step=unsigned(previous)+1,gray=previous<9?step*255/10:255;
    v.put32(0x6df0,step);if(previous>=9) v.put32(0x6dec,2);
    for(unsigned slot=0;slot<13;++slot) {
        const auto a=b.actor(slot);if(!a.u8(0) || !a.u64(0x648)) continue;
        const bool party=a.i32(0x14)==0;
        const unsigned rgb=party?255:gray,alpha=party?255:std::min(gray+128,255U);
        // Original object+d4 is cached draw color, distinct from base color44.
        models[slot].presentation.color=rgb<<24|rgb<<16|rgb<<8|alpha;
    }
    ++work.frames;
}
void prepareBattleEnemyGroups(BattleState& b,const BattleRowBox& box) {
    // Preflight on a byte image so an unsupported later model cannot leave
    // earlier enemy rows partly changed. No scene/actor owner is reconstructed.
    BattleState next=b;checkBattleEnemyPosition(next,box);auto v=next.view();
    for(unsigned group=0;group<5;++group) v.put64(0x816c+8*group,0xffffffffU);
    unsigned distinct=0,special=0;
    for(unsigned slot=5;slot<13;++slot) {
        const auto a=next.actor(slot);if(!a.u8(0) || (a.u8(0xb4)&0xc0)) continue;
        if(a.u8(0xba)&1) {++special;continue;}
        const int id=a.i32(0x10);
        for(unsigned group=0;group<5;++group) {
            const unsigned at=0x816c+8*group;const int existing=v.i32(at);
            if(existing==id || existing==-1) {
                // Match precedes empty-slot allocation, including signed id-1.
                if(existing!=id) {v.put32(at,std::uint32_t(id));++distinct;}
                v.put32(at+4,v.u32(at+4)+1U);break;
            }
        }
    }
    // Preserve the source quirk: five distinct ordinary groups plus special
    // actors writes a sixth raw pair, aliasing work8194/8198. Do not clamp it.
    if(special) {v.put32(0x816c+8*distinct,0xdf);v.put32(0x8170+8*distinct,special);}
    b.words=next.words;
}
unsigned battleFadeWhiteAlpha(const BattleState& b) {
    const auto v=b.view();if(v.i32(0x6de8)!=1) return 0;
    const int step=v.i32(0x6df0);
    if(step<0 || step>10) throw Unsupported("BattleSceneDraw fade counter outside startup continuation");
    return unsigned((10-step)*255/10);
}
}
