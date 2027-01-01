#pragma once
// What somebody on a map says (people.h): a window over the map, in the
// menu's look, font and size, a page at a time. Laid out as the menu's pages
// are (../page_frame.h), for every size of a screen.
#include "../page_style.h"
#include "people.h"
#include <string>
#include <vector>

namespace seraph::neutral {
struct SpeechPage {std::string speaker;std::vector<std::string> lines;};
// The lines somebody says, cut into pages that fit. A line of the table begins a page; a break of line in it stays one;
// a word that is wider than the window, or writing without spaces, is broken between two letters.
std::vector<SpeechPage> speechPages(const PartyPageStyle&,const std::vector<Line>&);
// How wide a line of that window can be, in the page's dots.
int speechRoom(const PartyPageStyle&);
FieldMenuPresentation speechWindow(const PartyPageStyle&,const SpeechPage&,bool more);
// A question with its answers, one below the other; the answers are the page's lines (lineAt, pages.h).
FieldMenuPresentation questionWindow(const PartyPageStyle&,const std::string& question,const std::vector<std::string>& answers,std::size_t cursor);
// Words in the middle of an empty picture: the game is over.
FieldMenuPresentation middleWords(const PartyPageStyle&,const std::string&);
}
