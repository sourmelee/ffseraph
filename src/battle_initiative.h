#pragma once
#include "battle_state.h"

namespace seraph {
using BattleInitiativeMember = std::function<const MemberStatusImage*(unsigned)>;
// InitBtlStatus only. The caller's ambush debt and final battle phase are
// separate, ordered InitBtl operations, not part of this routine.
void initBattleStatus(BattleState&,unsigned partySlots,BattleRandom&,const BattleInitiativeMember&);
void initBattleAmbushDebt(BattleState&);
}
