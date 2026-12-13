#pragma once
#include "seraph.h"
#include "battle_state.h"
namespace seraph {
class FieldBanks;
struct FieldEventMode;
struct FieldEncounterEffect;
struct FieldTrigger;
struct FieldMapChange;
// The field handover and battle actor views share one BattleClass image;
// result and unrelated words survive ScriptEncount.
struct BattleEncounter : BattleState {
    struct PartyRow {int member=-1;std::optional<int> parameter;};
    std::optional<std::vector<PartyRow>> party;
};
struct FormationSource {
    std::function<void()> load,release;
    std::function<const Bytes&()> get;
    // Optional allocator contents for column1, which createArray2D does not clear.
    std::function<std::optional<int>(unsigned)> partyParameter;
};
std::int32_t fieldBattleReference(const FieldBanks&,const Bytes&,const BattleEncounter&,
    int type,int index,unsigned* diagnostics=nullptr);
void fieldScriptEncounter(BattleEncounter&,const std::array<std::int32_t,7>&,
    const FieldBanks&,const Bytes&,int bank,int partyCount,const FormationSource&,std::array<std::int32_t,10>& work);
struct FieldBattleGame {
    int current=3,requested=0,returnMode=0,returnMap=0;
    std::uint8_t requestFlag=0,encounterBusy=0;
    std::optional<std::array<int,2>> softReservation; // GameClass+0xa4/+0xa8.
    int previous=0;
    std::uint32_t controlMode=0; // GameClass+0x1c, written by the battle Auto widget.
};
// Native effect manager supplies the controller lifetime, execution and release.
// A null EffectPlay leaves the previously configured duration untouched.
struct FieldBattlePauseServices {
    std::function<std::optional<int>(int,int)> play;
    std::function<void()> initializeEvents,execute,release;
    std::function<void(int)> sound,modeChange;
};
void fieldBattlePause(FieldEventMode&,FieldEncounterEffect&,FieldBattleGame&,int map,
    bool& effectOwned,FieldMapChange&,std::vector<FieldTrigger>&,const FieldBattlePauseServices&);
}
