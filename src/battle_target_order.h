#pragma once
#include "battle_state.h"
namespace seraph {
struct BattleEnemyTargetOrder {
    std::array<std::int64_t,8> keys{}; // Native QuickSort's ascending packed screen keys.
    std::vector<unsigned> slots; // CreateTargetIDList reverses the sorted IDs.
};
using BattleEnemyTargetBoxes=std::array<std::optional<std::array<float,2>>,8>;
BattleEnemyTargetOrder battleEnemyTargetOrder(const BattleState&,const BattleEnemyTargetBoxes&);
}
