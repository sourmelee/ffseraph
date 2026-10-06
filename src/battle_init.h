#pragma once
#include "battle_members.h"
#include "battle_commands.h"
#include "effect_runtime.h"

namespace seraph {
// Ordered slices of InitBtl, ending before the first player model service.
// Completing a slice is never a claim that the whole initializer ran.
void initBattleWorkPrefix(BattleState&,const BattlePersistentState&);
void initBattlePartyPrefix(BattleState&,unsigned partySlots);
int setBattlePlayerBeforeModel(BattleState&,unsigned actorSlot,int memberId,int edition,
    unsigned partySlots,BattlePersistentState&,const BattleMemberTables&,FieldEffects&);
struct BattlePlayerObject {
    int index=-1,actorSlot=-1,memberId=-1;
    bool present=false,active=false,visible=false;
    bool complete=false;
};
struct BattleInitWork {
    bool prefixApplied=false;
    bool partyCompleted=false;
    bool statusCompleted=false;
    unsigned nextPartySlot=0;
    std::optional<BattlePlayerObject> playerBeforeModel;
};
}
