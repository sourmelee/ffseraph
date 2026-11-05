#pragma once
#include "battle_state.h"
#include <functional>

namespace seraph {
enum class FieldMenuHostAction {none,save,quickSave};
struct FieldSystemMenuServices {
    BattlePersistentState& game;
    std::function<bool()> saveEnabled;
    std::function<void(FieldMenuHostAction)> request;
};
// Original ConfigFunc value-ID groups; the keyboard/widget adapter is separate.
bool fieldConfigChoice(BattlePersistentState&,int widgetId);
void fieldConfigVolumes(BattlePersistentState&,int bgm,int se);
}
