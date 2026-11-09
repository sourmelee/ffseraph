#pragma once
#include "battle_state.h"

namespace seraph {
struct BattleScriptFormula {
    int power;
    unsigned stat;
    int spreadLow,spreadHigh;
    bool healing;
};
void applyBattleScriptFormula(BattleState&,BattleRandom&,int selected,const BattleScriptFormula&,
    const std::function<std::int32_t(int targetSlot)>& value);
}
