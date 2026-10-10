#pragma once
#include "battle_state.h"

namespace seraph {
// Original callees of ReflectionDamageOne / ReflectionDamage. Runtime owners
// must supply reached callbacks; a missing callee retains an explicit boundary.
struct BattleDamageApplyServices {
    std::function<void(unsigned)> waitAnimation,clearStatus,reviveCharacter,initATBWait;
    std::function<void(unsigned)> setPlayerModel,setPlayerTransform,clearGuard;
    std::function<bool(unsigned)> addStatus;
    std::function<void(unsigned,unsigned,int)> setMagicStatus;
    std::function<void(unsigned,bool)> deadCharacter,setEnemyTransform;
    std::function<void(unsigned,int,bool)> startAction;
    std::function<void(int)> reserveSE;
    std::function<void()> calcFieldParam;
    std::function<void(bool)> calcActivateParam;
};
// Does not clear committed words: the outer ReflectionDamage owns that cleanup.
bool reflectBattleDamageOne(BattleState&,const BattlePersistentState&,unsigned actor,
    const BattleDamageApplyServices&);
// Indexed actor pass, all-slot cleanup and the original saved-sequence quirk.
bool reflectBattleDamage(BattleState&,const BattlePersistentState&,
    const BattleDamageApplyServices&);
}
