#pragma once
// The party menu's pages for each menu look (ui_look.h), measured for the
// font and screen in use. FFSeraph's own arrangement of the state that
// FieldMenu owns; FieldMenu::presentation keeps the 640x384 original and is
// what the menu's own list handling compares, whatever the look.
//
//   FFD       title bar, page, description at the bottom; the command list
//             in two columns
//   Advance   separate title and command windows, the description under
//             them, lists at the bottom; the commands in one column
//   Remaster  one bar, the description under it, the member always in a
//             column on the left; the commands in one column
//
// A small screen (New 3DS, 320x240 second screen) and a tall one (portrait
// phone) have their own order for each look.
#include "field_menu.h"
#include "page_style.h"
#include <optional>

namespace seraph {
FieldMenuPresentation partyPages(const FieldMenu&,const std::array<int,8>& ids,const BattlePersistentState&,
    const BattleMemberTables&,int money,const std::function<std::string(int)>& message,const FieldItemInventory* bag,
    const PartyPageStyle&);
}
