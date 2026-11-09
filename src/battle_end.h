#pragma once
#include "battle_state.h"

namespace seraph {
struct BattlePlayerModel;
class FieldEffects;
struct BattleScheduleEscapeServices {
    std::function<void()> endMenu;
    std::function<void(int)> reserveSE;
    std::function<void(unsigned)> hideStatus;
};
// BattleScaduleEscape (phase5). BattleMain owns the object and screen wait
// gates, and the scene-ending path owns field return and persistent writeback.
void stepBattleScheduleEscape(BattleState&,unsigned partySlots,
    std::array<BattlePlayerModel,13>&,FieldEffects&,const BattleScheduleEscapeServices&);
inline constexpr const char* battleDefeatLegacyPrefix="BattleScene retained before BattleScaduleLose: formation ";
void stepBattleScheduleDefeat(BattleState&,const std::function<std::string(int)>& systemMessage);
// BattleScaduleEnd runs only after the scheduler's existing action/script and
// IsBtlWait gates. Screen execution remains in BattleMain's normal frame tail.
void stepBattleScheduleEnd(BattleState&);
void writeBackBattleParty(BattleState&,BattlePersistentState&,unsigned partySlots);
void releaseBattleActorAnimation(BattleImageView,unsigned controller);
struct BattleEndWork {
    unsigned stage=0,nextActor=0,nextController=0;
    bool completed=false;
};
struct BattleEndServices {
    std::function<void()> endBottomMessage,disposeImages,releaseMemoryList5;
    std::function<void(unsigned,unsigned)> releaseAnimation;
    std::function<void(int,bool)> reserveBgm;
    std::function<void(int)> modeChange;
    std::function<void(const char*)> record;
};
// Original state4 callee. Persistent member writeback precedes resource release;
// manager/widget/script destruction belongs to the later ChangeMainFunc call.
void endBattle(BattleEndWork&,BattleState&,BattlePersistentState&,unsigned partySlots,
    const BattleEndServices&);
}
