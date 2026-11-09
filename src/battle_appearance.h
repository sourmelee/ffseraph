#pragma once
#include "battle_models.h"
#include <functional>

namespace seraph {
inline constexpr char battleAppearanceStatusLegacyPrefix[]="AppearBtlCharacter requires SetMagicStatus(";
// Return true for an owned status even when immunity prevents a change.
using BattleAppearanceTimedStatus=std::function<bool(unsigned slot,unsigned type,int duration)>;
struct BattleAppearanceWork {
    unsigned party=0,partyPhase=0,enemy=5,status=0,statusBit=0;
    bool completed=false;
};
void popBattleAppearanceStack(BattleState&,BattleImageView);
void placeBattleParty(BattleState&,BattleImageView,int edition,BattlePlayerModel&,FieldEffects&);
void placeBattleEnemy(BattleState&,BattleImageView,BattlePlayerModel&,FieldEffects&);
void setBattleWaitAnimation(BattleState&,BattleImageView,BattlePlayerModel&,PaletteControllers&,bool* legacyCurseStop=nullptr,
    const std::function<void(bool create)>& waitEffect={});
void hideBattleStatusDisplay(BattleImageView);
// Ordered, resumable InitBtl appearance call. Apply timed statuses after
// placement and before the actor's final status palette update.
void appearBattleCharacters(BattleAppearanceWork&,BattleState&,unsigned partySlots,int edition,
    std::array<BattlePlayerModel,13>&,FieldEffects&,PaletteControllers&,
    const BattleAppearanceTimedStatus& timedStatus={});
}
