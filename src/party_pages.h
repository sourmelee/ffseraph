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
#include <optional>

namespace seraph {
// A list a finger is moving: its id and how far it is scrolled, in UI pixels.
struct ListSlide {int id=-1;double offset=0;};
struct PartyPageStyle {
    int look=0;                              // UiLook
    int width=640,height=360;                // the page, in UI pixels
    int line=12,step=14;                     // text height and line pitch
    int handTip=9,handBody=14;               // see BattleStripText
    bool pointer=false;                      // touch or mouse: a Back button, taller rows
    bool sprites=true;                       // draw the party's pictures
    std::function<int(const std::string&)> measure;
    std::function<std::string(std::string)> prompts; // names the keys in "{confirm}" and the like
    std::string location,time;
    double clock=0;                          // milliseconds the page has been open, for a long description
    int finger=0;                            // the least row height a finger needs, 0 without touch
    const ListSlide* slide=nullptr;          // the list in motion
    std::map<int,int>* scroll=nullptr;       // the first row shown of each list, kept between frames
};
// A page of settings (Options and its pages, the FFSeraph and Boosts tabs of
// Config) in the same looks.
struct SettingsRow {
    std::string label,value;
    bool adjust=false;   // Left and Right change it
    bool enabled=true,changed=false;
};
struct SettingsPage {
    int id=0;            // keeps each page's own scroll position
    std::string title,note,hint,notice;
    std::vector<std::string> tabs;int tab=-1;
    std::vector<SettingsRow> rows;int cursor=0;
    std::optional<std::array<std::uint32_t,4>> swatches;int swatch=0; // the window colours of the four corners
    std::string question;int answer=1;                    // a Yes / No over the page
    struct {bool shown=false;std::string title;int value=1,least=1,most=100;} slider; // a value on a bar over the page
};
// Bar entries of a settings page: tab n is settingsTabKey+n.
inline constexpr std::uint32_t settingsTabKey=0x10000U;
inline constexpr std::uint32_t settingsLessKey=0x20000U; // the left half of the selected value
// Fills `members` with the shown rows (slot = row index) for a tap, and
// `slider` / `sliderValue` with the open bar and the area that accepts it.
FieldMenuPresentation settingsPage(const SettingsPage&,const PartyPageStyle&);
FieldMenuPresentation partyPages(const FieldMenu&,const std::array<int,8>& ids,const BattlePersistentState&,
    const BattleMemberTables&,int money,const std::function<std::string(int)>& message,const FieldItemInventory* bag,
    const PartyPageStyle&);
// The whole UI scale for a party page on a screen of w x h pixels: about
// 640x360 UI pixels, never fewer than 320x240; `percent` is the player's
// UI size.
int partyPageScale(int w,int h,int percent=100);
}
