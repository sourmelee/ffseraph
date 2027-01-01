#pragma once
// The menu of a game module (docs/MODULES.md, M4c), as a model without a
// window: the entries are those the module's card names for the slot
// `menus`, in its order; each page asks the rules through their doors and
// names no game. The pages a player sees are laid out from it in pages.h, in
// the menu look the player chose; screen() says the same as lines of text
// for the tests and for tools without a window.
//
// Pages with their code here: `status`, `equipment`, `materia` (stones in
// the sockets of what is worn), `abilities` (what a character can learn, how
// far it is, and what of it is set), `items` (the bag, and using what is in it),
// `magic` (a character's spells, casting them and, where spells are held by
// number, exchanging them), `junction` (guardians with a character, what is
// set, and which spell stands where), `gf` (the guardians and what each
// learns), `order` (who stands in the party), `jobs` (another job, and how
// far one may be mastered), `config` (what the window offers to choose: the
// menu look and so on), `limit` (the limit breaks of a character and the level
// in use), `save` (the places for saved games, when the window gives them)
// and `cheats`; and `ability`, what the whole party can do from the menu by
// what its guardians have learned: refining (the page `refine` behind it), a
// shop that comes when it is called, and making what is worn into another
// (the page `remodel`, which a script of the map can open too). The two cheats do what the card switches on:
// `everything` fills the bag and the stock, lets a stone's level be set,
// brings every guardian and all spells, can teach the guardians all they can
// come to, can halve everybody's HP and MP so that there is something to
// heal, gives the party levels where the rules know how, teaches every
// limit break, fills the purse, opens every shop of the game, lets what is
// worn be tried where it lies in no bag, and takes every place for a save point;
// `party` lets the party be chosen from every row of `characters`. A shop is
// a page of its own, which a script of the map opens (openShop) and no card
// names.
#include "core/game.h"
#include "module.h"
#include "rules.h"
#include "save.h"
#include <optional>
#include <utility>
#include <string>
#include <vector>

namespace seraph::neutral {
class Menu {
public:
    explicit Menu(const Module&,std::uint32_t chance=1); // the module must outlive the menu; `chance` begins the game's throws
    // `left` and `right` go to the next cell of a page with columns, change
    // a setting, or turn the leaves of the status.
    enum class Key {up,down,ok,back,previous,next,less,more,order,left,right};
    // What a key does. False: the menu was left (back on its first page, or a saved game goes on).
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
    std::size_t cursor() const {return list_?listCursor_:choosing_?who_:page_.empty()?entry_:onCommands()?command_:cursor_;}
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
    // On `magic` where the rules list spells by command: those of the list shown, place for place; row -1 where one is missing.
    std::vector<Known> spells() const;
    bool spreads() const;                              // the chosen spell may be cast on everybody
    std::vector<std::pair<int,OwnAbility>> learnables() const; // what the character of the page can learn, each with its place in the door `abilities`
    int freeCurrency() const;                          // how much of what setting an ability takes is left, 0 without a character
    bool hasRows() const {return rules_.actions()&&rules_.actions()->rows();} // the party stands in two rows: on the page Order the key for it changes one's row
    enum class Cheat {everything,teach,abilities,halve,room,level,jobLevel,limits,gil,shops,remodel,points,battles,peace,throughWalls,songs,vehicles,lead,unite,party};
    static std::string_view cheatName(Cheat);
    std::string cheatHelp(Cheat) const;
    std::vector<Cheat> cheats() const;

    // A shop: `bar` 0 to 2 is the hand on Buy, Sell or Exit, -1 in the list.
    // Up and Down change how many by ten, Left and Right by one.
    // One that makes things of others has no Sell.
    struct Shopping {std::size_t shop=0;int bar=0;bool selling=false,asking=false,alone=false;int quantity=1;};
    // What its list offers: goods of the shop, or things of the bag (`count` of them) and stones of the stock (`place`).
    struct Ware {Good good;int count=0,place=-1;};
    // Opens a shop of the module; leaving it then leaves the menu. False: these rules have no such shop.
    bool openShop(std::size_t);
    const Shopping& shopping() const {return shopping_;}
    // The battles of the module, to be fought one after the other: the page `battles`, opened by a cheat. Whoever has the window asks after each key whether one was chosen, and fights it (battle_screen.h).
    const std::vector<std::size_t>& battles() const {return battles_;} // those in which somebody waits
    std::optional<std::size_t> takeBattle(){return std::exchange(wanted_,std::nullopt);}
    std::vector<std::size_t> shops() const;            // the lines of the page `shops`: every shop, or those that come when they are called
    bool calling() const {return calling_;}            // the latter

    // Refining, and making what is worn into another: whom they are about is chosen among everybody the player knows, not in the party alone.
    std::vector<Service> services() const;             // the lines of the page `ability`
    struct Refining {int ability=-1;bool asking=false;int quantity=1;}; // asking: how often, changed as a shop's quantity is
    const Refining& refining() const {return refining_;}
    std::vector<std::size_t> recipes() const;          // the lines of the page `refine`: those recipes whose thing is there, whether there is enough of it or not
    const Recipe* recipe() const;                      // the one under its cursor, nullptr none
    bool aboutSpells() const;                          // it takes or makes spells, so it is about a character
    int mostTimes() const;                             // how often that recipe can be worked now
    std::string stuffName(const Stuff&) const;
    std::string stuffHelp(const Stuff&) const;
    std::vector<int> takers() const;                   // whom the page can be about
    std::vector<RemodelDoor::Offer> remodels() const;  // the lines of the page `remodel`
    // The junk shop of a map: as the page is left the menu is left. False: these rules have none, or nobody it serves is known.
    bool openRemodel();
    std::vector<Ware> wares() const;
    std::string wareName(const Ware&) const;
    std::string wareHelp(const Ware&) const;
    bool makes() const;                               // whether the open shop makes what it offers out of other things
    long long warePrice(const Ware&) const;            // of one: what the shop asks, or pays (-1: it takes none)
    std::vector<int> breaks(int level) const;          // the rows of the limit breaks of that level the page's character knows

    // What the window lets the player choose on the page `config`; the window
    // fills this in and reads `at` after a key.
    struct Option {std::string name;std::vector<std::string> values;std::size_t at=0;std::string help;};
    std::vector<Option> options;
    // The game is over: nothing but a saved game can be chosen, on the page `save`, until one is loaded or the page is left.
    void toLoad();
    bool loads() const {return loads_;}
    // One page by itself, as a story opens it (order, save): leaving it leaves the menu. False: this menu has no such page.
    bool openPage(const std::string& page);
    // Where the page `save` keeps games, when the window has such a place. It must outlive the menu.
    Saves* saves=nullptr;
    // Who plays the module's songs, when the window can: the page `songs`, opened by a cheat, lets the player listen to each. It must outlive the menu.
    struct Jukebox {
        struct Entry {std::string name;int maps=0;bool plays=false;}; // maps: how many call for it; plays: one hears it now
        virtual ~Jukebox()=default;
        virtual std::vector<Entry> songs() const =0;
        virtual void play(std::size_t entry)=0;    // over the song of the map
        virtual void stop()=0;                     // the map's song goes on
        virtual std::string said() const {return {};} // why the last one is not heard
    };
    Jukebox* jukebox=nullptr;
    // Who knows the module's vehicles (travel.h), when it has any: the page `vehicles`, opened by a cheat, calls one to where the party can board it. It must outlive the menu.
    struct Harbour {
        struct Entry {std::string name,where;bool here=false;}; // where: "with the party", "waits on ...", or that it is not there yet
        virtual ~Harbour()=default;
        virtual std::vector<Entry> vehicles() const =0;
        virtual std::string call(std::size_t entry)=0;   // says where it waits, or why it does not come
    };
    Harbour* harbour=nullptr;
    // Walk-through-walls developer toggle inside Cheats (wired by the window to Traveller::setThroughWalls).
    std::function<bool()> throughWalls;
    std::function<void(bool)> setThroughWalls;
    // What can be done with a place for a saved game: what offered() lists on the page `save`.
    enum class Deed {save,load,erase,keep,sure}; // sure: erase, asked again
    const std::vector<Saves::Slot>& slots() const {return slots_;} // as they were read when the page was opened or last changed
    std::string deed(int offered) const;
    static std::string clock(std::uint32_t seconds);  // time played: 12:05
    static std::string date(std::uint64_t savedAt);   // in the player's own time: 2026-12-29 21:15
    // How many columns the first page lists its entries in: the menu look says (pages.h).
    int entryColumns=1;

    // For whoever lays the pages out.
    const Module& module() const {return module_;}
    const std::vector<std::string>& entries() const {return entries_;} // the card's pages, in its order
    const std::string& said() const {return said_;}                    // what just happened, or why not
    bool built(std::string_view page) const;                           // whether that page has its code and its rules here
    std::vector<int> members() const;                                  // the places of the party where somebody stands
    std::size_t place() const {return who_;}                           // which of them the page is about
    // The page `order` where the rules have places behind those who fight (door `parties`): a place is chosen, then another, and
    // who stands there changes places; the same place twice, or Left and Right, puts them in the other row. The cheat `party`
    // opens the page in its other form, where anybody takes any place.
    bool arrangesPlaces() const {return page_=="order"&&rules_.parties()&&!anybody_;}
    std::size_t places() const;                                        // of the party: those who fight, and behind them as far as somebody stands
    std::vector<std::pair<int,Socket>> sockets() const;
    std::vector<int> offers() const;                                   // what the list for the cursor's line would offer
    bool usable(const BagPlace&) const;                                // the menu lets it be used here
    // The page `jobs`: what is done with a job is chosen in the bar at the top, then the job.
    enum class JobAct {change,raise};
    JobAct jobAct() const {return jobAct_;}
    bool inBar() const {return bar_;}                                  // the cursor is in that bar
    bool press(JobAct);                                                // as an entry of the bar is tapped; as press(Key)
    std::vector<int> jobs() const;                                     // the cells of the page: rows of the jobs' table
    int job() const;                                                   // the one under its cursor, -1 none
    // The page `abilities` has two forms: a list of what can be learnt and set (door `abilities`), or places an ability is set
    // in (door `cells`, which comes first where a ruleset has both). Of the second: the places of the page's character, and how the open list is sorted.
    std::vector<CellsDoor::Place> cells() const;
    int cellOrder() const {return cellOrder_;}
    bool dressing() const {return newJob_;}                            // a job was taken just now: back goes on to the equipment
    bool onCells() const;
    // The page `equipment` where the door `equipment` makes its changes itself: a bar above the places, and orders for the list.
    enum class WearAct {strongest,nothing,order};
    WearAct wearAct() const {return wearAct_;}
    bool press(WearAct);                                               // as an entry of the bar is tapped; as press(Key)
    bool arranges() const {return page_=="equipment"&&rules_.equipment()&&rules_.equipment()->changes();}
    std::string wearOrder() const;                                     // how the list for the cursor's place is sorted
    // The page `magic` where the rules list spells by command (Abilities::listsByCommand): first a command, then its spells.
    bool byCommand() const {return page_=="magic"&&byCommand_;}
    bool onCommands() const {return byCommand()&&bar_;}                // the cursor is on the commands
    std::vector<SpellList> spellLists() const;                         // of the page's character, a line each
    std::size_t spellList() const {return command_;}                   // the one shown
    // Of the status: 0 the values, 1 what is worn and what can be done, 2 elements and statuses in hundredths; of a job looked at: 0 the values, 1 its lessons.
    // Of `junction`: 0 the guardians, 1 what is set, 2 where the spells stand.
    int leaf() const {return leaf_;}
    int leaves() const;                                                // how many the page has
    std::vector<int> guardians() const;                                // those the player has: rows of their table
    // The lines of the leaf where the spells stand: a place of the door `junction`, or -1 and less for what it can be asked to choose by itself.
    std::vector<int> stands() const;
    static int wish(int line){return -1-line;}                         // of such a line: which
    static int guardian(int offered){return offered<=-2?-2-offered:-1;} // of a line of the open list on `items`: the guardian, -1 a place of the party
    enum class Asks {nothing,whom,where};                              // while spells are exchanged: which character, which of their places (-1: they get all)
    Asks asks() const {return asks_;}
    int partner() const {return partner_;}                             // whom they are exchanged with
    // The character as the open list's line would leave them; nothing when the rules refuse it.
    std::optional<Character> tried() const;
    int columns() const;                                               // the cells side by side on what is open
    std::string named(std::string_view table,long long row,std::string_view otherwise) const;
    std::string help(std::string_view table,long long row) const;
    std::string taught(const Lesson&) const;                           // what a level of a job teaches, empty for nothing
    static std::string word(std::string name);                         // "magic_attack" as it is shown: "Magic attack"; "hp": "HP"
private:
    std::size_t rows() const;                         // what the cursor of the page can stand on
    void open();                                      // the list for what the cursor is on
    void choose();                                    // the chosen line of the open list
    void exchangeWith();                              // the list of those spells can be exchanged with
    void enter(const std::string& page);
    void person(const Character&,const Worth&,std::vector<Line>&) const;
    void abilities(const Worth&,std::vector<Line>&) const;
    void party(std::vector<Line>&) const;
    std::string held(const Game&,int character) const; // HP, MP and what else is carried, in a line
    void targets(std::vector<Line>&) const;            // whom the chosen thing is for
    bool trade(Key);                                   // a key in a shop
    bool work(Key);                                    // a key while it is asked how often a recipe is worked
    bool remodelling(const std::string& from);         // opens the page `remodel`; `from`: the page to go back to
    bool makesThings() const;                          // whether any shop of the game does
    int mostWares() const;                             // how many of the chosen ware can change hands
    void readSlots();
    void store(Deed);                                  // on the page `save`, with the slot the cursor is on
    const BagPlace* lying() const;                     // the place of the bag the cursor is on
    void look();                                       // the page about jobs is open, or shows another character
    void gain(Cheat);                                  // a level for the party
    int waitingParty() const;                          // the next party after the one that is led with somebody in it, -1 none
    void leadOther();
    void uniteParties();
    void toCells();                                    // the page about cells is open, or shows another character: the first of their cells
    void sortCells();                                  // the next way to sort what can be set
    void setCell(int ability);                         // the chosen line of the open list
    bool leaveCells();                                 // what may be worn is another now, or a job was taken: on to the equipment. False: it is not
    void dress(const std::string& said);               // the strongest is worn, and the page about it is open
    void screenOfCells(Screen&) const;
    std::string change(Game&,int what) const;          // on `junction` and `equipment`: what a line of the open list does
    std::size_t spellPlace() const;                    // on `magic`: the place of the character's stock the cursor is on
    void junctions(Screen&) const;
    void beings(Screen&) const;

    const Module& module_;
    Rules rules_;
    Game game_;
    std::vector<std::string> entries_;
    std::string page_,said_;
    std::size_t entry_=0,who_=0,cursor_=0,listCursor_=0;
    bool list_=false,everybody_=false,choosing_=false,bar_=false,left_=false,loads_=false,alone_=false;
    bool anybody_=false;                               // on `order`: opened by the cheat
    JobAct jobAct_=JobAct::change;
    WearAct wearAct_=WearAct::strongest;
    bool newJob_=false;
    CellsDoor::Lets lets_;                             // as the page about cells was opened
    std::vector<Saves::Slot> slots_;
    bool byCommand_=false;                             // the rules list spells by command
    std::size_t command_=0;                            // among spellLists()
    std::size_t slot_=std::size_t(-1); // the place used last; none in a game just begun
    int leaf_=0,cellOrder_=0,wearOrder_=0;
    Asks asks_=Asks::nothing;
    int partner_=-1;
    Character before_;                                 // on `junction`: the character as the page was entered
    Event event_=Event::none;
    std::vector<int> offered_;
    Shopping shopping_;
    Refining refining_;
    bool calling_=false;
    std::vector<std::size_t> battles_;
    std::optional<std::size_t> wanted_;
    std::size_t fought_=0;                             // the line of the page `battles` that was used last
    std::size_t taker_=0;                              // among takers()
    std::string from_;                                 // where the page `remodel` was opened
};
}
