#pragma once
// The menu of a game module (docs/MODULES.md, M4c), as a model without a
// window: the entries are those the module's card names for the slot
// `menus`, in its order; each page asks the rules through their doors and
// names no game. The pages a player sees are laid out from it in pages.h, in
// the menu look the player chose; screen() says the same as lines of text
// for the tests and for tools without a window.
//
// Pages with their code here: `status`, `equipment`, `materia` (stones in
// the sockets of what is worn), `items` (the bag, and using what is in it),
// `magic` (a character's spells, and casting them), `order` (who stands in
// the party), `jobs` (another job, and how far one may be mastered),
// `config` (what the window offers to choose: the menu look and so on) and
// `cheats`. The two cheats do what the card switches on:
// `everything` fills the bag and the stock, lets a stone's level be set, can
// halve everybody's HP and MP so that there is something to heal, gives the
// party levels where the rules know how, and takes every place for a save
// point; `party` lets the party be chosen from every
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
    // `left` and `right` go to the next cell of a page with columns, change
    // a setting, or turn the leaves of the status.
    enum class Key {up,down,ok,back,previous,next,less,more,order,left,right};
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
    // On the first page: a page about one character was chosen and it is asked whose.
    bool choosing() const {return choosing_;}
    std::size_t cursor() const {return list_?listCursor_:choosing_?who_:page_.empty()?entry_:cursor_;}
    std::size_t entry() const {return entry_;} // of the first page, also while it is asked whose page
    std::size_t line() const {return cursor_;} // of the page, also while its list is open
    // The cursor on a line of what is open, as a pointer puts it there; false when there is no such line.
    bool stand(std::size_t line);
    int character() const; // the row of `characters` the page is about, -1 nobody
    bool cheat(std::string_view name) const;
    // What the open list offers, line for line: a row of a table, a place of the stock, a character, a place of the party; -1 nothing.
    const std::vector<int>& offered() const {return offered_;}
    bool everybody() const {return everybody_;} // the chosen thing is for the whole party
    // A spell the character of the page knows, and its row in the table that names it.
    struct Known {std::string table;int row=0;Spell spell;};
    std::vector<Known> spells() const;
    bool spreads() const;                              // the chosen spell may be cast on everybody
    enum class Cheat {everything,halve,level,jobLevel,party};
    static std::string_view cheatName(Cheat);
    std::string cheatHelp(Cheat) const;
    std::vector<Cheat> cheats() const;

    // What the window lets the player choose on the page `config`; the window
    // fills this in and reads `at` after a key.
    struct Option {std::string name;std::vector<std::string> values;std::size_t at=0;std::string help;};
    std::vector<Option> options;
    // How many columns the first page lists its entries in: the menu look says (pages.h).
    int entryColumns=1;

    // For whoever lays the pages out.
    const Module& module() const {return module_;}
    const std::vector<std::string>& entries() const {return entries_;} // the card's pages, in its order
    const std::string& said() const {return said_;}                    // what just happened, or why not
    bool built(std::string_view page) const;                           // whether that page has its code and its rules here
    std::vector<int> members() const;                                  // the places of the party where somebody stands
    std::size_t place() const {return who_;}                           // which of them the page is about
    std::vector<std::pair<int,Socket>> sockets() const;
    std::vector<int> offers() const;                                   // what the list for the cursor's line would offer
    bool usable(const BagPlace&) const;                                // the menu lets it be used here
    int leaf() const {return leaf_;}                                   // of the status: 0 the values, 1 what is worn and what can be done; of a job looked at: 0 the values, 1 its lessons
    // The page `jobs`: what is done with a job is chosen in the bar at the top, then the job.
    enum class JobAct {change,raise};
    JobAct jobAct() const {return jobAct_;}
    bool inBar() const {return bar_;}                                  // the cursor is in that bar
    bool press(JobAct);                                                // as an entry of the bar is tapped; as press(Key)
    std::vector<int> jobs() const;                                     // the cells of the page: rows of the jobs' table
    int job() const;                                                   // the one under its cursor, -1 none
    int columns() const;                                               // the cells side by side on what is open
    std::string named(std::string_view table,long long row,std::string_view otherwise) const;
    std::string help(std::string_view table,long long row) const;
    std::string taught(const Lesson&) const;                           // what a level of a job teaches, empty for nothing
    static std::string word(std::string name);                         // "magic_attack" as it is shown: "Magic attack"; "hp": "HP"
private:
    std::size_t rows() const;                         // what the cursor of the page can stand on
    void open();                                      // the list for what the cursor is on
    void choose();                                    // the chosen line of the open list
    void enter(const std::string& page);
    void person(const Character&,const Worth&,std::vector<Line>&) const;
    void abilities(const Worth&,std::vector<Line>&) const;
    void party(std::vector<Line>&) const;
    std::string held(const Game&,int character) const; // HP, MP and what else is carried, in a line
    void targets(std::vector<Line>&) const;            // whom the chosen thing is for
    const BagPlace* lying() const;                     // the place of the bag the cursor is on
    void look();                                       // the page about jobs is open, or shows another character
    void gain(Cheat);                                  // a level for the party

    const Module& module_;
    Rules rules_;
    Game game_;
    std::vector<std::string> entries_;
    std::string page_,said_;
    std::size_t entry_=0,who_=0,cursor_=0,listCursor_=0;
    bool list_=false,everybody_=false,choosing_=false,bar_=false;
    JobAct jobAct_=JobAct::change;
    int leaf_=0;
    Event event_=Event::none;
    std::vector<int> offered_;
};
}
