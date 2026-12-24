#pragma once
// The game's own screens outside the party menu in each menu look: naming a
// character, the World Map, Help, and what a battle brought. As in
// menu_pages.h the frontend fills in what they show and owns what happens.
#include "party_pages.h"

namespace seraph {
// Naming a character. `cells` are the letters of the page in view and then
// the commands (NameScreen's own order); `members` has each one's place for
// a tap, `view` the name itself, and `pageRows` how many rows the commands
// take (they are split where one row has no room for the hand).
struct NamePage {
    std::string caption,name,hint;int length=6;
    std::vector<std::string> letters,commands;int columns=10;
    int cursor=0,current=0;                     // current: the command of the page in view
    int member=-1;                              // whose picture stands beside the name
};
FieldMenuPresentation namePage(const NamePage&,const PartyPageStyle&);

// The World Map: `view` is the square the map is drawn in, and the bar's
// entries are Town and Dungeon with the keys that choose them.
struct MapPage {std::vector<std::string> places;int cursor=-1,tab=0;std::string hint;};
FieldMenuPresentation mapPage(const MapPage&,const PartyPageStyle&);

// Help: the topics, or one topic's text wrapped for the page, from line
// `top` on. `listViews` then says how many lines there are and in view.
struct HelpPage {std::vector<std::string> topics;int cursor=0;std::string title,hint;std::vector<std::string> lines;bool reading=false;int top=0;};
FieldMenuPresentation helpPage(const HelpPage&,const PartyPageStyle&);

// The end of a battle, laid out for the room above the battle windows.
struct VictoryRow {std::string name,exp,ap;std::uint32_t color=0xffffffff,expColor=0xffffffff,apColor=0xffffffff;};
struct VictoryPage {
    std::vector<std::array<std::string,2>> totals; // gil, EXP and AP, with their names
    std::array<std::string,3> titles;              // over the names, EXP and AP
    std::vector<VictoryRow> rows;                  // the five places of the party, empty ones too
    bool right=false;                              // after a back attack the party stands at the left
};
FieldMenuPresentation victoryPage(const VictoryPage&,const PartyPageStyle&);
struct SpoilsItem {std::string name;int count=1,icon=-1;};
FieldMenuPresentation spoilsPage(const std::string& title,const std::vector<SpoilsItem>&,const PartyPageStyle&);
}
