#pragma once
#include "battle_startup.h"
#include "battle_screen.h"

namespace seraph {
struct BattleMainWork {
    unsigned completedFrames=0,gateCalls=0,groupPreparations=0;
    unsigned tailStage=0;
    bool schedulerPending=false;
    std::vector<int> objectOrder;
};
// Status animation offset and display flags are distinct from object movement.
void battleStatusDisplay(BattleState&,std::array<BattlePlayerModel,13>&,const FieldEffects&);
// Execute the reached original Main tail. Nonempty unported managers/controllers
// retain their own callee boundary instead of being acknowledged as empty.
void finishBattleMainTail(BattleMainWork&,BattleState&,FieldEffects&,
    std::array<BattlePlayerModel,13>&,BattleInitWork&,BattleEnemyWork&,
    PaletteControllers&,BattleRandom&,const std::function<void(const char*)>& record={},const std::function<void()>& animations={},const std::function<void()>& effects={},
    const std::function<void(int)>& directEffect={}); // MtxEfcCtrl::Exec of background effect 0 / 1 (controller index)
}
