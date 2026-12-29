#pragma once
// The menu of a game module (docs/MODULES.md, M4c), as a model without a
// window: the entries are those the module's card names for the slot
// `menus`, in its order; each page asks the rules through their doors and
// names no game. What is shown comes out as lines of text; the window draws
// them (play_sdl.cpp) until the pages are drawn in a module's own look, and
// the tests read them.
//
// Pages with their code here: `status`, `equipment`, `materia` (stones in
// the sockets of what is worn), `items` (the bag, and using what is in it),
// `magic` (a character's spells, and casting them), `order` (who stands in
// the party) and `cheats`. The two cheats do what the card switches on:
// `everything` fills the bag and the stock, lets a stone's level be set, can
// halve everybody's HP and MP so that there is something to heal, and takes
// every place for a save point; `party` lets the party be chosen from every
// row of `characters`.
#include "core/game.h"
#include "module.h"
#include "rules.h"
#include <string>
#include <vector>

namespace seraph::neutral {
class Menu {
public:
    explicit Menu(const Module&,std::uint32_t chance=1); // the module must outlive the menu; `chance` begins the game's throws
    enum class Key {up,down,ok,back,previous,next,less,more,order};
    // What a key does. False: the menu was left (back on its first page).
    bool press(Key);
    struct Line {std::string text;bool chosen=false;bool heading=false;bool dim=false;};
    // What the last key made happen: a look's sounds are named by it (core/look.h).
    enum class Event {none,move,ok,refused,back,used,worn};
    Event event() const {return event_;}
    static std::string_view eventName(Event);
    struct Screen {
        std::vector<Line> left,right;
        std::string note; // what the tables say of the chosen thing, or what just happened
        std::string keys;
    };
    Screen screen() const;

    const Rules& rules() const {return rules_;}
    const Game& game() const {return game_;}
    Game& game() {return game_;}
    const std::string& page() const {return page_;} // empty: the first page with the entries
    bool listOpen() const {return list_;}
    std::size_t cursor() const {return list_?listCursor_:page_.empty()?entry_:cursor_;}
    int character() const; // the row of `characters` the page is about, -1 nobody
    bool cheat(std::string_view name) const;
    // What the open list offers, line for line: a row of a table, a place of the stock, a character, a place of the party; -1 nothing.
    const std::vector<int>& offered() const {return offered_;}
    bool everybody() const {return everybody_;} // the chosen thing is for the whole party
    // A spell the character of the page knows, and its row in the table that names it.
    struct Known {std::string table;int row=0;Spell spell;};
    std::vector<Known> spells() const;
private:
    std::vector<int> members() const;                 // the places of the party where somebody stands
    std::vector<std::pair<int,Socket>> sockets() const;
    std::size_t rows() const;                         // what the cursor of the page can stand on
    void open();                                      // the list for what the cursor is on
    void choose();                                    // the chosen line of the open list
    void enter(const std::string& page);
    std::string named(std::string_view table,long long row,std::string_view otherwise) const;
    std::string help(std::string_view table,long long row) const;
    void person(const Character&,const Worth&,std::vector<Line>&) const;
    void abilities(const Worth&,std::vector<Line>&) const;
    void party(std::vector<Line>&) const;
    std::string held(const Game&,int character) const; // HP, MP and what else is carried, in a line
    void targets(std::vector<Line>&) const;            // whom the chosen thing is for
    const BagPlace* lying() const;                     // the place of the bag the cursor is on
    bool spreads() const;                              // the chosen spell may be cast on everybody
    enum class Cheat {everything,halve,party};
    std::vector<Cheat> cheats() const;

    const Module& module_;
    Rules rules_;
    Game game_;
    std::vector<std::string> entries_; // the card's pages, in its order
    std::string page_,said_;
    std::size_t entry_=0,who_=0,cursor_=0,listCursor_=0;
    bool list_=false,everybody_=false;
    Event event_=Event::none;
    std::vector<int> offered_;
};
}
