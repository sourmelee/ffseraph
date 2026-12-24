#pragma once
#include "battle_render.h"
#include "battle_strip.h"

namespace seraph {
inline int battleItemListIcon(int type,bool enabled=true){return type>=0&&type<24?0x3a+2*type+int(!enabled):-1;}
inline int battleSpellListIcon(int category,bool enabled=true){return category>=1&&category<=3?0x68+2*category+int(!enabled):-1;}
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
// The same two windows laid out by a measured BattleStrip (battle_strip.h):
// the menu looks' arrangement. Text draws carry their column width in
// rect[2]. Content rules are those of the classic projections above.
std::vector<BattleHudDraw> battlePartyHud(const BattleState&,unsigned partyCount,
    const BattleAnimation&,bool targets,const std::function<std::string(int)>& member,
    const std::function<std::string(int)>& message,int language,const BattleStrip&);
std::vector<BattleHudDraw> battleEnemyHud(const BattleState&,
    const std::function<std::string(int)>& enemy,const BattleStrip&);
// The enemy window's rows, top to bottom: the grouped names it lists.
std::vector<std::string> battleEnemyHudNames(const BattleState&,const std::function<std::string(int)>& enemy);
// The enemy window's row (0..4) that lists battle slot `slot`, by the same
// grouping; -1 when the window does not list it.
int battleEnemyHudRow(const BattleState&,unsigned slot);
bool battlePartyHudVisible(const BattleState&);
BattleDrawCommand battleHudIcon(const BattleHudAssets&,const BattleHudDraw&);
}
