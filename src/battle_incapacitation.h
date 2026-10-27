#pragma once
#include "battle_ailments.h"
namespace seraph {
// Sleep/Paralysis plus the existing basic additions/cures, preserving native order.
bool addBattleIncapacitation(BattleState&,unsigned,const std::function<void(unsigned)>& clearWaitEffect={});
void clearBattleIncapacitation(BattleState&,unsigned);
// One original actor interval. Returns a request for the caller's wait-pose refresh.
bool checkBattleIncapacitationInterval(BattleState&,BattleRandom&,unsigned);
bool incapacitationLegacyStepOwned(const BattleState&,bool clearing);
bool incapacitationLegacyIntervalOwned(const BattleState&);
}
