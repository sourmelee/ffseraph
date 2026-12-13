#pragma once
#include "field_party_ops.h"

namespace seraph {
inline constexpr unsigned fieldFormationPartySize=battlePartySlotCount;
struct FieldFormationWidget {
    int active=0,selected=0,dragRow=-1,dragItem=-1;
    std::array<std::uint8_t,8> marks{};
};
struct FieldFormationServices {
    FieldPartyTable& party;
    std::function<void(const std::string&,int,int)> hook;
};
// Oracle FormationFunc and InitMenuMode(7). The PC adapter supplies a chosen
// cursor row for Enter and limits navigation to five playable positions.
// The default span preserves the original eight-cell table/vector interface.
void stepFieldFormation(BattleImageView,FieldFormationServices&,std::uint32_t trigger,std::uint32_t repeat,FieldFormationWidget*,unsigned positions=8);
int openFieldFormation(BattleImageView,FieldFormationServices&,bool first,bool reset=false,unsigned positions=8);
}
