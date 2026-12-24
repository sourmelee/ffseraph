#pragma once
// FFSeraph's own menus in each menu look: the save lists, command menus
// (pause, Save Transfer, debug tools) and the title's menu. The frontend
// fills in what they show and owns what happens; see party_pages.h for the
// looks and the measures.
#include "party_pages.h"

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

struct ShopOffer {std::string name,count,price;int icon=-1;bool enabled=true;};
// A party member beside the pointed-at equipment. `brief` is the change in
// a few letters, for the smallest screens.
struct ShopMember {int member=-1;std::string name,mark,change,brief,detail;std::uint32_t color=0xffffffff;};
struct ShopPage {
    std::string title,gil,hint,notice;
    bool selling=false;int command=-1;          // the cursor is on Buy, Sell or Exit (0 to 2), or in the list
    std::vector<ShopOffer> offers;int cursor=0,columns=1;
    std::string owned,equipped;                 // of the pointed-at offer
    bool compares=false;                        // the shop sells equipment: keep room for the party
    std::vector<ShopMember> party;
    // How many, once an offer is chosen; a spell is bought once.
    bool asking=false,single=false;std::string item,total;int quantity=1;
};
// `faces` holds the party's pictures (file shopFace, member the member's
// id); `commands` the bar's entries and, with a pointer, the buttons of the
// question, with the shop's own keys.
inline constexpr int shopFace=-2;
FieldMenuPresentation shopPage(const ShopPage&,const PartyPageStyle&);
}
