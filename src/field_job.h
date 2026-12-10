#pragma once
#include "field_items.h"

namespace seraph {
bool hasFieldJobLevels(ConstBattleImageView);
int fieldJobChoice(ConstBattleImageView menu);
void buildFieldJobList(BattleImageView menu,ConstBattleImageView member,
    const BattlePersistentState&,const BattleMemberTables&);
void openFieldJob(BattleImageView menu,FieldItemServices&,const BattleMemberTables&);
void changeFieldJob(MemberStatusImage&,FieldItemInventory&,BattlePersistentState&,const BattleMemberTables&,
    int job,const std::function<void()>& equipStatus={});
void commitFieldJob(BattleImageView menu,FieldItemServices&,const BattleMemberTables&);
void stepFieldJob(BattleImageView menu,FieldItemServices&,const BattleMemberTables&,
    unsigned trigger,unsigned repeat,std::string& notice,bool desktopGrid=false,int* preferredColumn=nullptr);
}
