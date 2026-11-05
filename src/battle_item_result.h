#pragma once
#include "battle_victory.h"

namespace seraph {
// BattleResult is called behind IsBtlWait in BattleScene state3. Its entry
// grants the ten positive drop slots once, then owns the result-window fade.
void stepBattleItemResult(BattleState&,const std::function<void(int,int)>& addItem);
bool battleItemResultLegacyBoundary(const std::string&);
struct BattleItemResultRow {int slot=0,item=0,count=0,x=0,y=0,icon=-1;std::string name;};
struct BattleItemResultPresentation {
    std::string title;
    std::array<std::array<int,4>,2> windows{{{0,0,640,32},{48,53,544,200}}};
    std::vector<BattleItemResultRow> rows;
    std::uint32_t fade=0;
};
// BattleResultDraw. Item data is queried only for displayed ids1..639;
// window/row/icon coordinates and final black fade follow Oracle battle text.
std::optional<BattleItemResultPresentation> battleItemResultPresentation(const BattleState&,
    const std::function<std::string(int)>& message,
    const std::function<std::pair<std::string,int>(int)>& item);
}
