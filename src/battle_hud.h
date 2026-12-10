#pragma once
#include "battle_render.h"

namespace seraph {
enum class BattleHudKind {window,border,text,icon,fill};
struct BattleHudDraw {
    BattleHudKind kind=BattleHudKind::text;
    std::array<int,4> rect{};
    int value=0,flags=0;
    std::uint32_t color=0xffffffffU;
    std::string text;
};
struct BattleHudAssets {
    BattleAnimation animation;
    std::shared_ptr<const BattleAnimation> statusAnimation;
    std::array<FieldImage,4> images;
};
BattleHudAssets prepareBattleHudAssets(const std::filesystem::path&);
// Pure projection of DrawPlayerParamWindow / TargetMode. Original icon UVs
// supply the gauge inset/width. No timing, RNG, widgets or actor mutation.
std::vector<BattleHudDraw> battlePartyHud(const BattleState&,unsigned partyCount,
    const BattleAnimation&,bool targets,const std::function<std::string(int)>& member,
    const std::function<std::string(int)>& message,int language=1,bool classic=false);
// Read-only CalcEnemyGroup projection; CheckEnemyPosition's row writes remain
// exclusively in the runtime. Dead/absent/special groups use original rules.
std::vector<BattleHudDraw> battleEnemyHud(const BattleState&,
    const std::function<std::string(int)>& enemy);
bool battlePartyHudVisible(const BattleState&);
BattleDrawCommand battleHudIcon(const BattleHudAssets&,const BattleHudDraw&);
}
