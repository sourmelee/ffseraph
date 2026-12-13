#pragma once
#include "battle_scene.h"
#include "battle_startup.h"
#include "field_battle.h"

namespace seraph {
// Original touch bytes4/6/10/14 and confirm key. Physical touch dispatch remains
// an explicit boundary. Desktop keys feed the wait gate and command adapter.
inline constexpr std::uint32_t battleAutoToggleInput=0x40000000U;
inline constexpr std::uint32_t battleRunHeldInput=0x80000000U;
struct BattleMainInput {
    bool down=false,move=false,up=false,tap=false,confirm=false;
    bool toggleAuto=false,runHeld=false;
};
struct BattleMainGateServices {
    std::function<bool()> objectsMoving,effectsPlaying;
    std::function<void(int)> reserveSE;
    std::function<void(std::uint32_t)> writeGameWord1c;
    std::function<void(const char*)> record;
    unsigned activePartyCount=0;
    int configActive=0;
    std::function<void(unsigned)> waitAnimation;
    std::function<std::string(int)> systemMessage;
};
// These queries inspect the original manager owners without ticking them.
bool battleMainObjectsMoving(const BattleState&,const FieldEffects&,
    const std::array<BattlePlayerModel,13>&,const BattleInitWork&,const BattleEnemyWork&);
bool battleMainEffectsPlaying(const FieldEffects&);
void updateBattleMainNeutralControls(BattleState&,BattleSceneWork&,FieldBattleGame&,
    const BattleMainInput&,const std::function<void(const char*)>& record={},
    const std::function<void(std::uint32_t)>& writeGameWord1c={});
// The phase-2 Run button is sampled before wait checks and scheduling.
bool checkBattleMainEscape(BattleState&,BattleSceneWork* = nullptr,const BattleMainGateServices& = {});
bool battleEscapeAllowed(const BattleState&,unsigned activePartyCount);
// Original Main menu branch: disabled/nonphase2 or an empty inactive queue
// needs no callee. Nonempty command selection and active menus remain pending.
void checkBattleMainCommandMenuIdle(const BattleState&);
bool pollBattleMainWait(BattleState&,const BattleMainInput&,const BattleMainGateServices&);
// Returns true while the gameplay scheduler is held. It never dispatches the
// scheduler or acknowledges the per-frame status/manager/presentation tail.
bool stepBattleMainGate(BattleState&,BattleSceneWork&,FieldBattleGame&,
    const BattleMainInput&,const BattleMainGateServices&);
}
