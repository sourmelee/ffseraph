#pragma once
// The screen of a battle, laid out for a menu look, a size of the window and
// for buttons, a mouse or a finger, as every page of FFSeraph is
// (page_frame.h): the field with whoever stands there, the party's window
// with its gauges, the enemies' names, the menu of commands, lists, the
// question whom, and what the battle brought. It shows a BattleScreen and
// names no game; what the module has no picture of is drawn as a plain shape
// with its name.
#include "../page_style.h"
#include "battle_screen.h"
#include "core/figure.h"
#include <functional>

namespace seraph::neutral {
// What the module's pictures give the screen; each may give nullptr, or be left out.
struct BattleArt {
    // A cell of the sheet of a row of `characters` in a job (-1 none), whole: the figure stands on the middle of its lower edge.
    std::function<const ImagePixels*(int character,int job,FigureSheet::Cell)> pose;
    // One of the other side, by its row of `monsters`, looking at the party, in the dots of the figures.
    std::function<const ImagePixels*(int monster)> monster;
    // Where it is fought, by Battle::ground(): it is laid out from its middle and turned over at its edges.
    std::function<const ImagePixels*(int ground)> ground;
};
// The pictures of games for small screens are kept with every dot doubled (figure.h). Where a field is too small for
// that they are shown in their own dots, never in any size between. Empty when a picture is not a doubled one.
ImagePixels halved(const ImagePixels&);
// `members` of what comes back are the lines a tap can choose, their slot the line for BattleScreen::stand; the entries
// of `commands` have the keys of pages.h (pageBackKey, pageOrderKey: one or all, pageAcceptKey).
FieldMenuPresentation battlePage(const BattleScreen&,const PartyPageStyle&,const BattleArt& ={});
}
