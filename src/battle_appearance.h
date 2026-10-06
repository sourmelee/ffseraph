#pragma once
#include "battle_models.h"

namespace seraph {
struct BattleAppearanceWork {
    unsigned party=0,partyPhase=0,enemy=5,status=0,statusBit=0;
    bool completed=false;
};
void popBattleAppearanceStack(BattleState&,BattleImageView);
void placeBattleParty(BattleState&,BattleImageView,int edition,BattlePlayerModel&,FieldEffects&);
void placeBattleEnemy(BattleState&,BattleImageView,BattlePlayerModel&,FieldEffects&);
void setBattleWaitAnimation(BattleState&,BattleImageView,BattlePlayerModel&,PaletteControllers&);
void hideBattleStatusDisplay(BattleImageView);
// Ordered, resumable InitBtl appearance call. Unsupported timed statuses/effect
// ownership stay explicit; no visibility, animation Exec, ATB or RNG is invented.
void appearBattleCharacters(BattleAppearanceWork&,BattleState&,unsigned partySlots,int edition,
    std::array<BattlePlayerModel,13>&,FieldEffects&,PaletteControllers&);
}
