#pragma once
// The pages of a game module's menu (docs/MODULES.md, rules 3 and 5), laid
// out as Final Fantasy Dimensions' own menus are: with the frame every page
// of FFSeraph shares (page_frame.h: bar, description, lists, questions), in
// the three families of layouts of its menu looks, for every screen size and
// for buttons, a mouse or a finger. What they show comes from the menu's
// model (menu.h), which asks the rules through their doors: no page names a
// game, and none draws a window, a letter or the hand itself.
//
//   0  FFD       title bar, page, description at the bottom; the entries in
//                two columns
//   1  Advance   title and description at the top; the entries in one column
//                at the right
//   2  Remaster  one bar, the description under it; the entries in one
//                column at the left
#include "../page_style.h"
#include "menu.h"
#include <functional>
#include <optional>

namespace seraph::neutral {
// How a character is: Dimensions' menu shows them waiting for battle, on their
// knees with an eighth of their HP or less, lying with none.
enum class Condition {well,weak,fallen};
// What the module's pictures give a page: the picture of a row of the table
// `characters` in a job (-1: none), no larger than asked for; nullptr when
// there is none.
struct PageArt {std::function<const ImagePixels*(int character,int job,int mostWidth,int mostHeight,Condition)> picture;};

// Entries of the bar a tap can press (FieldMenuPresentation::commands). The
// frame's own Back is pageBackKey.
inline constexpr std::uint32_t pageBackKey=0x400000U,pageMemberKey=0x1U,pageLeafKey=0x2U,pageChangeKey=0x4U,pageRaiseKey=0x8U,pageAcceptKey=0x10U,pageOrderKey=0x20U,pageStrongestKey=0x40U,pageNothingKey=0x80U;
// Those of a shop's page (shop_page.cpp), as keys of the menu's model.
struct PageKey {std::uint32_t entry;Menu::Key key;};
inline constexpr PageKey shopKeys[]{{0x200000U,Menu::Key::order},{0x100000U,Menu::Key::ok},{0x10000U,Menu::Key::left},{0x40000U,Menu::Key::right},{0x20000U,Menu::Key::up},{0x80000U,Menu::Key::down}};

// How many columns a family of layouts lists the first page's entries in: give it to Menu::entryColumns.
int menuEntryColumns(int look);
// The page as it stands. `members` of what comes back are the lines a tap can
// choose, their slot the line for Menu::stand.
FieldMenuPresentation menuPage(const Menu&,const PartyPageStyle&,const PageArt& ={});
// The line under a point of the page, in the page's own units.
std::optional<std::size_t> lineAt(const FieldMenuPresentation&,double x,double y);
// The bar's entry under it, 0 none.
std::uint32_t entryAt(const FieldMenuPresentation&,double x,double y);
}
