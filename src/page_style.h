#pragma once
// How a page is to be laid out: the menu look, the page's size, the font's
// measures, what points at it. And the page of settings, which every menu
// has. A platform header (docs/MODULES.md), used by the pages of Final
// Fantasy Dimensions (party_pages.h, menu_pages.h, scene_pages.h) and by
// those of game modules; the layouts are in page_frame.h and in the pages.
#include "page_view.h"
#include <functional>
#include <map>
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
// The whole UI scale for a party page on a screen of w x h pixels: about
// 640x360 UI pixels, never fewer than 320x240; `percent` is the player's
// UI size.
int partyPageScale(int w,int h,int percent=100);
}
