#pragma once
#include "battle_state.h"

namespace seraph {
// Original GameClass scratch list and BattleClass actor commands. No menu input
// or battle action is executed here. Definitions are the existing boot records.
int createMemberSelectAbilityList(BattlePersistentState&,const std::vector<PassiveRecord>&,
    const MemberStatusImage&,bool commandsOnly);
void setBattlePlayerAbility(BattlePersistentState&,const std::vector<PassiveRecord>&,BattleImageView);
}
