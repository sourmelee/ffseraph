#pragma once
#include "battle_state.h"

namespace seraph {
struct BattleFusionComponent {
    std::int16_t kind=0,identity=0; // 1 command, 2 magic; source stores signed words.
};
struct BattleFusionRecipe {
    std::int16_t spell=0;
    std::uint8_t chance=0;
    std::array<BattleFusionComponent,2> components{};
};
struct BattleFusionTable {
    // An unconnected loader is distinct from an original zero-count table.
    bool loaded=false;
    std::vector<BattleFusionRecipe> recipes;
};
struct BattleFusionMatch {
    std::size_t recipeIndex=0;
    BattleFusionRecipe recipe;
};
// Original LoadFusionData: boot section7, BE signed count and nine-byte records.
BattleFusionTable decodeBattleFusions(const Bytes& boot);
// CheckInvokeFusion only: no learning, action, effects or presentation. The
// caller owns ChrActionStart's phase/status gate and accepts only spell > 0.
// Every unlearned recipe draws before comparing the action's components.
std::optional<BattleFusionMatch> checkBattleInvokeFusion(BattlePersistentState&,
    ConstBattleImageView actor,const BattleFusionTable&,const std::vector<MagicLink>&,
    int kind,int identity);
}
