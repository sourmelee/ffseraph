#pragma once
#include "battle_scene.h"
#include "battle_startup.h"
#include "field_battle.h"

namespace seraph {
// Original touch bytes4/6/10/14 and confirm key. Physical touch dispatch remains
// an explicit boundary. Desktop keys feed the wait gate and command adapter.
struct BattleMainInput {
    bool down=false,move=false,up=false,tap=false,confirm=false;
};
struct BattleMainGateServices {
    std::function<bool()> objectsMoving,effectsPlaying;
    std::function<void(int)> reserveSE;
    std::function<void(std::uint32_t)> writeGameWord1c;
    std::function<void(const char*)> record;
};
// These queries inspect the original manager owners without ticking them.
bool battleMainObjectsMoving(const BattleState&,const FieldEffects&,
    const std::array<BattlePlayerModel,13>&,const BattleInitWork&,const BattleEnemyWork&);
bool battleMainEffectsPlaying(const FieldEffects&);
void updateBattleMainNeutralControls(BattleState&,BattleSceneWork&,FieldBattleGame&,
    const BattleMainInput&,const std::function<void(const char*)>& record={},
    const std::function<void(std::uint32_t)>& writeGameWord1c={});
// Phase2 reads the real ESCAPE control. Its inactive path is a pure query;
// active escape/cancel remains an explicit boundary.
bool checkBattleMainEscape(const BattleState&,const BattleSceneWork* scene=nullptr);
// Original Main menu branch: disabled/nonphase2 or an empty inactive queue
// needs no callee. Nonempty command selection and active menus remain pending.
void checkBattleMainCommandMenuIdle(const BattleState&);
bool pollBattleMainWait(BattleState&,const BattleMainInput&,const BattleMainGateServices&);
// Returns true while the gameplay scheduler is held. It never dispatches the
// scheduler or acknowledges the per-frame status/manager/presentation tail.
bool stepBattleMainGate(BattleState&,BattleSceneWork&,FieldBattleGame&,
    const BattleMainInput&,const BattleMainGateServices&);
}
