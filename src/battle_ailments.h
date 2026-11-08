#pragma once
#include "battle_state.h"
namespace seraph {
inline constexpr std::uint32_t battleBasicAppliedAilments=0x400fU;
// Native AddStatus for Poison, Venom, Blind, Silence and Curse.
bool addBattleBasicAilments(BattleState&,unsigned,const std::function<void(unsigned)>& clearWaitEffect={});
void clearBattleBasicAilments(BattleState&,unsigned);
// Check only the first unfinished reflection actor when upgrading an old stop.
bool basicAilmentLegacyStepOwned(const BattleState&,bool clearing);
// Common item/Esuna cures: preserve native order for basic ailments,
// incapacitation and Curse. Other actual removed bits retain their owner.
void clearBattleCureAilments(BattleState&,unsigned);
bool cureAilmentLegacyStepOwned(const BattleState&);
}
