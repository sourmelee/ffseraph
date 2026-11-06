#pragma once
#include "field_items.h"

namespace seraph {
struct FieldAbilityList {
    std::array<std::uint32_t,4> equipped{};
    bool covered(int id)const;
};
AbilitySlots readAbilitySlots(ConstBattleImageView);
void sortFieldAbilities(BattlePersistentState&,const BattleMemberTables&,int mode);
void markFieldAbilities(FieldAbilityList&,const BattlePersistentState&,ConstBattleImageView,
    const std::vector<PassiveRecord>&);
bool canChangeFieldAbilities(ConstBattleImageView);
void openFieldAbility(BattleImageView,FieldAbilityList&,FieldItemServices&,const BattleMemberTables&);
void stepFieldAbility(BattleImageView,FieldAbilityList&,FieldItemServices&,const BattleMemberTables&,
    unsigned trigger,unsigned repeat,std::string& notice,bool afterJob=false);
}
