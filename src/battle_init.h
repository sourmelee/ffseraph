#pragma once
#include "battle_members.h"
#include "battle_commands.h"
#include "effect_runtime.h"
#include "field_resources.h"

namespace seraph {
inline constexpr const char* battleFormationInitLegacyPrefix="BattleScene::InitBtl retained before formation init hook: script ";
// Ordered slices of InitBtl, ending before the first player model service.
// Completing a slice is never a claim that the whole initializer ran.
void initBattleWorkPrefix(BattleState&,const BattlePersistentState&);
void initBattlePartyPrefix(BattleState&,unsigned partySlots);
int setBattlePlayerBeforeModel(BattleState&,unsigned actorSlot,int memberId,int edition,
    unsigned partySlots,BattlePersistentState&,const BattleMemberTables&,FieldEffects&);
void resetBattleFieldElement(BattleState&);
// Hook0 gate used by InitBtl. Main-body script execution belongs to the later
// formation monitor and must never substitute for an absent initialization hook.
std::optional<std::size_t> battleFormationInitEntry(const BattleState&,const Bytes&);
struct BattlePlayerObject {
    int index=-1,actorSlot=-1,memberId=-1;
    bool present=false,active=false,autoRelease=false; // Object+18 is release ownership, not drawing.
    bool complete=false;
    bool updateEnabled=true;
    std::uint32_t executions=0;
};
struct BattleInitWork {
    bool prefixApplied=false;
    bool partyCompleted=false;
    bool statusCompleted=false;
    bool backgroundCompleted=false,fieldElementReset=false,formationInitChecked=false;
    unsigned nextPartySlot=0;
    unsigned nextFormationActor=0;
    bool formationScriptPending=false;
    std::optional<BattlePlayerObject> playerBeforeModel;
    std::array<std::optional<BattlePlayerObject>,4> otherPlayers;
    std::optional<BattlePlayerObject>& object(unsigned slot) {
        if(slot>=5)throw Unsupported("Player object outside the original five party slots");
        return slot?otherPlayers[slot-1]:playerBeforeModel;
    }
    const std::optional<BattlePlayerObject>& object(unsigned slot) const {
        if(slot>=5)throw Unsupported("Player object outside the original five party slots");
        return slot?otherPlayers[slot-1]:playerBeforeModel;
    }
};
// InitBtl starts the formation's hook0 for each present actor, then executes its first frame.
bool runBattleFormationInit(BattleInitWork&,const BattleState&,const Bytes&,
    const std::function<bool(unsigned,int)>& start,const std::function<void()>& execute);
}
