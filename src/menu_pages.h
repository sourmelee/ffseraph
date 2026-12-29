#pragma once
// FFSeraph's own menus in each menu look: the save lists, command menus
// (pause, Save Transfer, debug tools) and the title's menu. The frontend
// fills in what they show and owns what happens; see party_pages.h for the
// looks and the measures.
#include "party_pages.h"
#include "shop_page.h"

namespace seraph {
struct FileMember {std::string name,job,level,hp,maxHp,mp,maxMp;bool present=false;};
struct FileEntry {
    std::string label,notice;                   // notice: why there is no save to show
    std::string location,time,gil;bool save=false,assisted=false;
    std::array<FileMember,5> party;
};
struct FilePage {
    int id=0;std::string title,note,hint,notice;
    std::vector<FileEntry> files;int cursor=0;
    std::optional<FileEntry> pinned;            // a save above the list, such as a received one
    std::string question;std::vector<std::string> answers;int answer=0;
};
// The FFD and Advance looks draw a window for each save; the Remaster look
// lists the saves beside the chosen one's party. `members` holds the shown
// files for a tap, `faces` where each party picture goes, `pageRows` how
// many files are in view.
FieldMenuPresentation filePage(const FilePage&,const PartyPageStyle&);

struct CommandPage {
    int id=0;std::string title,note,hint,notice;
    std::vector<std::string> rows;int cursor=0;
    std::string code;                           // large, over the commands
    std::optional<FileEntry> file;              // a save under the commands
    bool over=false;                            // a small menu over the game, with no page behind it
};
FieldMenuPresentation commandPage(const CommandPage&,const PartyPageStyle&);

// The title's menu. `logo` is where the logo stands on the page. FFD puts the
// menu at its right where it fits; the other looks, and narrow pages, under
// it. The Remaster look has no window, so its text is dark on the white page.
struct TitlePage {std::vector<std::string> rows;int cursor=0;std::string notice,version;std::array<int,4> logo{};};
// Whether the menu goes under the logo, with room for every title command.
bool titleMenuBelow(const PartyPageStyle&,const std::array<int,4>& logo);
FieldMenuPresentation titlePage(const TitlePage&,const PartyPageStyle&);
}
