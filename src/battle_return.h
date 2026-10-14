#pragma once
#include "battle_controls.h"

namespace seraph {
struct BattleSceneEndWork {unsigned stage=0;bool completed=false;};
struct BattleSceneEndServices {
    std::function<void()> endBottomMessage,releaseEffects;
    std::function<void(const char*)> record;
};
// BattleSceneEnd owns menus, effect/object payloads and the BSC reference.
// BC's raw menu aliases deliberately survive their native owner destruction.
void endBattleScene(BattleSceneEndWork&,BattleState&,BattleSceneWork&,BattleControls&,
    const BattleSceneEndServices&);
}
