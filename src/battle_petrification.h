#pragma once
#include "battle_auto_command.h"
namespace seraph {
bool addBattleGradualStone(BattleState&,unsigned,int,const BattleDeathServices&,const std::function<void(unsigned,bool)>&);
bool addBattlePetrificationStatus(BattleState&,BattlePersistentState&,unsigned,const BattleDeathServices&,
    const std::function<bool(unsigned)>& automatic,const std::function<bool(unsigned,int)>& gradual);
bool petrificationLegacyStepOwned(const BattleState&,bool interval);
}
