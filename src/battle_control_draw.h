#pragma once
#include "battle_render.h"
namespace seraph {
// Read-only StatusDispDraw Doom digit projection; ordinary status animation
// icons remain with their existing display owner.
std::vector<BattleDrawCommand> battleDoomNumberDraw(ConstBattleImageView,unsigned flags,bool visible,
    std::array<float,2> position,std::array<float,2> size,float statusOffset);
}
