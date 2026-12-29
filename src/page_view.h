#pragma once
// A drawn page as data: what a page of a menu puts on the screen, before any
// window system. The pages lay it out (page_frame.h), a front end paints it
// and finds in it what a tap is on. A platform header (docs/MODULES.md): it
// names nothing of a game's rules, so the pages of Final Fantasy Dimensions
// and those of game modules are the same kind of thing. The names are the
// ones the types had in field_menu.h.
#include "image_assets.h"
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace seraph {
struct FieldMenuText {std::string text;int x=0,y=0,width=0,height=20,flags=0;std::uint32_t color=0xffffffff;float fontSize=14;};
struct FieldMenuPresentation {
    std::vector<std::array<int,4>> windows,selections;
    std::vector<std::array<int,3>> icons;
    struct ScrollArrow {std::array<int,4> rect; bool down;};
    std::vector<ScrollArrow> scrollArrows;
    std::vector<FieldMenuText> text;
    // Command entries a tap can press directly: the rectangle and the key
    // the page's model takes for it (Sort 0x200000, Optimize 0x400, Remove 0x800).
    struct Command {std::array<int,4> rect; std::uint32_t key;};
    std::vector<Command> commands;
    ImagePixels sprites;
    // Only the looks' own pages (party_pages.h) fill these: list windows and
    // member cards for a tap, a picked row, windows drawn over the page with
    // their text (from `overlayText` on), whether the main commands are in
    // one column, and whether the page has tabs.
    std::vector<std::array<int,4>> lists,marked;
    struct Member {int slot; std::array<int,4> rect;};
    std::vector<Member> members;
    std::vector<std::array<int,4>> pictures; // the room each member's picture was given
    std::vector<int> overlays;
    int overlayText=-1;
    struct Fill {std::array<int,4> rect;std::uint32_t color;};
    std::vector<Fill> fills;                 // drawn over the overlays, under their text
    std::array<int,4> slider{},sliderValue{};
    std::vector<std::array<int,4>> answers;  // each answer of an open question
    struct Face {int file,member;std::array<int,2> at;}; // a party picture (56x48) of a save, -1 for the pinned one
    std::vector<Face> faces;
    std::array<int,4> view{};                // a picture or box the frontend fills: the World Map, the name being typed
    int pageRows=0;                          // how many rows of the list are in view
    int helpPages=1;                         // more than one: a description turns its pages
    // The lists a finger can move: where each one's rows are and how far it
    // is scrolled, in UI pixels; `smooth`: it may stop between rows.
    struct ListView {int id;std::array<int,4> rect;int rowHeight,rows,visible,columns,cursor;double offset;bool smooth;};
    std::vector<ListView> listViews;
    // What is drawn of a list that stands between two rows: its text and
    // icons, by index.
    struct Clip {std::array<int,4> rect;std::size_t text,textEnd,icon,iconEnd;};
    std::vector<Clip> clips;
    bool column=false,tabs=false;
    // The design space of every coordinate above: 640x384, or the size a
    // look's own page was laid out for.
    std::array<int,2> space{640,384};
};
}
