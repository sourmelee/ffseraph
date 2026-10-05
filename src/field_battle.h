#pragma once
#include "seraph.h"
namespace seraph {
class FieldBanks;
struct FieldEventMode;
struct FieldEncounterEffect;
struct FieldTrigger;
struct FieldMapChange;
// BattleClass words touched by the field handover. The battle core will share
// this owner; result and unrelated words survive ScriptEncount.
struct BattleEncounter {
    std::array<std::uint32_t,0x8bc8/4> words{};
    std::uint8_t autoOn=0;
    struct PartyRow {int member=-1;std::optional<int> parameter;};
    std::optional<std::vector<PartyRow>> party;
    std::uint32_t& at(unsigned offset) {return words.at(offset/4);}
    std::uint32_t at(unsigned offset) const {return words.at(offset/4);}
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
