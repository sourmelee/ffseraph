#pragma once
#include "battle_startup.h"
#include "battle_timing.h"

namespace seraph {
struct BattleFadeWork {
    unsigned frames=0,groupPreparations=0;
    bool mainPending=false;
};
// Original caller prefix; dispatch remains a separate, explicit boundary.
void beginBattleSceneFrame(BattleState&,FieldBattleGame&);
// State1 has no BattleMain, wait, manager, effect or ATB execution.
void stepBattleSceneFade(BattleFadeWork&,BattleState&,std::array<BattlePlayerModel,13>&);
// DrawEnemyParamWindow's gameplay mutation is prepared once per completed live
// frame. Desktop repaint is read-only; the original HUD remains a drawing seam.
void prepareBattleEnemyGroups(BattleState&,const BattleRowBox&);
unsigned battleFadeWhiteAlpha(const BattleState&);
}
