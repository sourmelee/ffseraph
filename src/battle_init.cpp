#include "battle_init.h"
#include "battle_actors.h"

namespace seraph {
void resetBattleFieldElement(BattleState& b) {
    auto v=b.view();v.put64(0x154,0);v.put32(0x15c,0);
}
std::optional<std::size_t> battleFormationInitEntry(const BattleState& b,const Bytes& script) {
    const auto id=b.view().i32(0x8bc0);if(id<=0) return {};
    const auto record=mainEntry(script,0,unsigned(id)).record;const auto hook=script.sbe16(record);
    if(hook<0) return {};
    const auto entry=record+std::size_t(hook);script.require(entry,1);return entry;
}
bool runBattleFormationInit(BattleInitWork& work,const BattleState& b,const Bytes& script,
    const std::function<bool(unsigned,int)>& start,const std::function<void()>& execute) {
    const auto entry=battleFormationInitEntry(b,script);
    if(!entry){work.formationInitChecked=true;return false;}
    if(!start||!execute)throw Unsupported("Formation initialization requires the live battle-script owner");
    while(work.nextFormationActor<13){
        const auto slot=work.nextFormationActor;
        if(!work.formationScriptPending&&b.actor(slot).u8(0))
            work.formationScriptPending=start(slot,b.view().i32(0x8bc0));
        if(work.formationScriptPending){execute();work.formationScriptPending=false;}
        ++work.nextFormationActor;
    }
    work.formationInitChecked=true;return true;
}
void initBattleWorkPrefix(BattleState& b,const BattlePersistentState& game) {
    auto v=b.view();v.put64(0x7dbc,0);
    for(unsigned i=0;i<13;++i) initBattleActor(b.actor(i));
    v.put32(0x7f08,0);for(unsigned at=0x7f10;at<=0x7f70;at+=8) v.put64(at,0);
    v.put64(0x7e80,0);v.put32(0x7e88,0);v.put64(0x7df4,0);v.put64(0x7dec,0);v.put64(0xdc,0);v.put64(0xd4,0);
    static constexpr std::array<int,6> speed{60,76,90,100,112,124},messages{16,24,32,40,48,56};
    if(game.configBattleSpeed<0 || game.configBattleSpeed>=6 || game.configMessageSpeed<0 || game.configMessageSpeed>=6)
        throw Unsupported("Battle timing setting outside original table");
    v.put32(0x7de0,speed[std::size_t(game.configBattleSpeed)]);v.put32(0x7de4,messages[std::size_t(game.configMessageSpeed)]);
}
void initBattlePartyPrefix(BattleState& b,unsigned partySlots) {
    if(partySlots>5) throw Unsupported("Battle party exceeds original five actor slots");
    b.view().put32(0x7dfc,0);for(unsigned i=0;i<partySlots;++i) initBattleActor(b.actor(i));
}
int setBattlePlayerBeforeModel(BattleState& b,unsigned slot,int id,int edition,unsigned partySlots,
    BattlePersistentState& game,const BattleMemberTables& tables,FieldEffects& effects) {
    if(id<0) return -1;
    auto a=b.actor(slot);const auto object=effects.objectPool.allocate();
    if(object<0) throw Unsupported("SetBtlPlayerParam original object-pool exhaustion");
    // Object active/present, automatic release cleared before any model binding. The
    // owning pool is shared with the original scene effect/object managers.
    a.put64(0x648,std::uint64_t(object)+1);a.put32(0x10,id);a.put32(0x14,0);a.put8(0,1);
    if(edition==1) a.put32(0x640,int(slot)*50+108);
    else if(edition==0) a.put32(0x640,int(slot)*(partySlots?210/int(partySlots):0)+80);
    auto& member=game.members.at(id);refreshBattleMember(game,member,tables);
    setBattlePlayerNumbers(a,member,id);setBattlePlayerAbility(game,tables.initial.passives,a);
    return object; // Next original call: SetBtlPlayerModel, before palette/poison/equipment tail.
}
}
