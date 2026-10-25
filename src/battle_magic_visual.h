#pragma once
#include "battle_models.h"

namespace seraph {
// Original PlayTargetMagicEffect target palette route. Color is a zero-based
// GameClass::_color_tbl selector; delay is the effect sequence's native offset.
void setBattleMagicTargetPalette(BattleState&,unsigned slot,unsigned color,int delay,
    const std::array<BattlePlayerModel,13>&,const FieldEffects&,PaletteControllers&);
}
