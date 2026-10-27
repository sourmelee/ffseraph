#pragma once
#include "battle_death.h"
namespace seraph {
// Party petrification and Mini/Frog toggles. Gradual-stone additions and
// Confuse/Berserk remain separate owners; cure requests check actual bits.
bool addBattleShapeStatus(BattleState&,unsigned,const BattleDeathServices&);
void clearBattleShapeStatus(BattleState&,unsigned);
void setBattlePlayerTransform(BattleState&,unsigned,
    const std::function<void(unsigned)>& model,const std::function<void(int)>& sound);
bool shapeStatusLegacyStepOwned(const BattleState&,bool clearing);
}
