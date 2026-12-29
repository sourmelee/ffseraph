#pragma once
// A provider: the code that fills one slot of a ruleset with one game's rule
// (docs/MODULES.md, rules 4 and 5). It lies in src/neutral/providers/NAME/,
// includes the core's headers and nothing of another provider, reads its
// tables by name, and reaches the rest of a ruleset only through the doors
// below.
//
// What a character is worth is put together in stages: each provider adds
// its part to a Stage in turn (growth first, then equipment, then the rest),
// the core reckons the values (core/values.h), and each provider may settle
// what its game does after that.
#include "character.h"
#include "game.h"
#include "look.h"
#include "tables.h"
#include "values.h"
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace seraph::neutral {
// What a character can do, as the stages of a ruleset put it together.
struct Command {int number=0,all=0,beside=0;}; // a command of battle: how often it may be aimed at all; bits of what it does besides
struct Spell {int number=0,cost=0,targets=0,all=0,fourfold=0,times=0,beside=0,turbo=0;};
struct Reaction {int when=0,number=0,chance=0;}; // what is done unasked, when, and how likely
struct SpellList { // a menu of spells, place for place
    std::string name;
    std::vector<std::optional<Spell>> places;
    std::string table; // row `first` + a spell's number of this table of the module says what the spell is called
    int first=0;
};
struct Abilities {
    std::vector<std::optional<Command>> menu; // the menu of commands, place for place
    std::string commands;                     // the table of the module whose rows are the commands, by number
    int columns=1;                            // of that menu
    std::vector<SpellList> lists;
    std::vector<Reaction> reactions;
    std::uint32_t marks=0;                    // bits their provider gives a meaning (under water, long range ...)
    std::vector<int> party;                   // what the character does for the whole party, as its provider orders it
};
// What the player has chosen that changes what a character is worth.
struct Choices {int magicOrder=0;};

struct Stage {
    const Choices* choices=nullptr;
    std::vector<int> base,percent,plain; // by value: what it starts from, hundredths added, a plain sum on top
    std::vector<int> fixed;              // by value: the part of `base` that is the character's own and no job scales
    // What is worn says about elements and statuses, as bits of the ruleset's scale.
    std::uint32_t hitsWith=0,halves=0,nothingFrom=0,healedBy=0; // elements
    std::uint32_t gives=0,keepsOut=0;                           // statuses: with a hit; never suffered
    Abilities abilities;
};
struct Worth {
    std::vector<int> values; // by the ruleset's values
    int hp=0,mp=0;           // now, never above their most
    std::uint32_t hitsWith=0,halves=0,nothingFrom=0,healedBy=0,gives=0,keepsOut=0;
    Abilities abilities;
};

// Door "levels": experience and what a level brings.
struct LevelsDoor {
    virtual ~LevelsDoor()=default;
    virtual int topLevel() const=0;
    // All the experience a character needs to leave a level.
    virtual std::uint32_t experience(int characterRow,int level) const=0;
    virtual int levelAt(int characterRow,std::uint32_t experience) const=0;
    // A value (of the ruleset's list) after the step from `level` to the
    // next, when it was `now`; chance is the game's own throw (0 to 7 here).
    virtual int after(int characterRow,int value,int now,int level,int chance) const=0;
    // Somebody joins later: the level the game gives them, from the levels of
    // those the player knows and, for some, a level the story has noted
    // (-1: none). `next` gives the throws.
    virtual void join(Character&,const std::vector<int>& known,int noted,const std::function<int()>& next) const=0;
    // The experience of a battle, and the levels it brings; says how many.
    // `gains`: whether this provider has that rule yet.
    virtual bool gains() const {return false;}
    virtual int gain(Character&,std::uint32_t) const {return 0;}
};
// Door "jobs": a character's job, the levels of their jobs and what a job
// gives. What a level teaches is a Lesson; its row is of the table that
// `abilities` or `spells` names.
struct Lesson {enum class Kind {nothing,ability,spell,slot,other};int level=0;Kind kind=Kind::nothing;int row=0;}; // `level`: the one that is reached with it
struct JobsDoor {
    virtual ~JobsDoor()=default;
    virtual std::string_view table() const=0;     // of the module, whose rows are the jobs
    virtual std::string_view abilities() const=0; // of what a lesson teaches
    virtual std::string_view spells() const=0;
    // What the game calls the points a job gathers, and those that raise how far one can be mastered; empty where a game has none.
    virtual std::string_view gathers() const=0;
    virtual std::string_view raises() const=0;
    virtual int topLevel() const=0;
    virtual bool hasLevels(int job) const=0;
    virtual std::vector<Lesson> lessons(int job) const=0; // level for level
    virtual int cost(int job,int level) const=0;          // the points it takes to leave a level of it, 0: none can
    virtual bool changes(const Character&) const=0;       // whether they can take another job at all
    // The jobs a character can take now, in the order of the game's menu.
    virtual std::vector<int> offers(const Game&,const Character&) const=0;
    virtual int slots(const Character&) const=0;            // for abilities, in the job they have
    virtual std::vector<int> innate(const Character&) const=0; // the abilities the job has by itself
    struct Gain {int levels=0;std::vector<Lesson> learned;}; // `learned`: what is new to the character
    // The points of a battle, to the job they have.
    virtual Gain gain(Character&,int points) const=0;
    // Another job. What was worn is put away before (Rules::change).
    virtual void take(const Game&,Character&,int job) const=0;
    // A job may be mastered one level further, for one of the points the character has for that. False: it cannot.
    virtual bool raise(Character&,int job) const=0;
    // What having mastered every job brings, once; an empty answer: nothing, or not yet.
    virtual std::string mastered(Character&) const=0;
    virtual void everything(Game&) const=0;                 // the cheat: every job there is, and points to raise them
};
// Door "equipment": where a character wears something.
struct Place {std::string name,table;bool mayBeEmpty=false;};
struct EquipmentDoor {
    virtual ~EquipmentDoor()=default;
    virtual const std::vector<Place>& places() const=0;
    virtual std::size_t count(std::size_t place) const=0; // rows of the place's table
    // Whether this character may wear that row there (-1: nothing).
    virtual bool mayWear(int characterRow,std::size_t place,int row) const=0;
};
// Door "sockets": the places for stones that what a character wears has.
struct Socket {
    int place=0;       // of equipment
    int partner=-1;    // the socket it forms a pair with (an index of the same list), -1 none
    int growth=1;      // how many times the points of a battle a stone gains here
    bool guards=false; // what is worn there protects (armour); else it strikes (a weapon)
};
struct SocketsDoor {
    virtual ~SocketsDoor()=default;
    virtual std::size_t most() const=0; // sockets a character can have at all; `stones` is that long
    // The sockets there are now, each with its number among `stones`.
    virtual std::vector<std::pair<int,Socket>> sockets(const Character&) const=0;
    // How many times the points of a battle a stone gains at a number among
    // `stones`, whether a socket is there or not.
    virtual int growthAt(const Character&,std::size_t stone) const=0;
};
// Door "materia": the stones themselves.
struct StonesDoor {
    virtual ~StonesDoor()=default;
    virtual int level(int kind,std::uint32_t points) const=0;
    virtual int levels(int kind) const=0; // how many it has
    virtual std::size_t count() const=0;  // kinds of stones there are
    virtual std::string_view table() const=0; // the table of the module whose rows they are
    virtual std::size_t stock() const=0;      // places for stones owned and not worn
    virtual std::uint32_t pointsFor(int kind,int level) const=0; // the points at which it reaches a level
    struct Gain {std::uint32_t rose=0;std::vector<int> born;}; // a bit for each stone that rose a level; the kinds of which a new one is born
    // The points of a battle, given to every stone the character carries.
    virtual Gain gain(Character&,std::uint32_t points) const=0;
};
// Door "items": the bag.
struct BagKind {std::string table;int first=0,many=0,most=0;}; // rows of a table lie in the bag under the numbers from `first` on; so many of one may be held
struct BagDoor {
    virtual ~BagDoor()=default;
    virtual const std::vector<BagKind>& kinds() const=0;
    virtual std::size_t places() const=0;                        // of a bag
    virtual const BagKind* kindOf(int number) const=0;           // nullptr: the bag knows no such number
    virtual int number(std::string_view table,int row) const=0;  // -1: that row lies in no bag
    virtual int count(const Game&,int number) const=0;
    virtual int add(Game&,int number,int count) const=0;         // says how many went in
    virtual int take(Game&,int number,int count) const=0;        // all of them or none
};
// Door "mp": magic points to pay with.
struct PointsDoor {
    virtual ~PointsDoor()=default;
    virtual bool enough(const Character&,int cost) const=0;
    virtual void pay(Character&,int cost) const=0;
};
// Door "uses": what an item or a spell does outside battle.
struct Someone {Character* who=nullptr;int hpMost=0,mpMost=0;}; // a place of the party; who nullptr: nobody stands there
enum class Used {nothing,done,unknown}; // it would do nothing, and nothing has changed; it is used; it is not for here
struct UsesDoor {
    virtual ~UsesDoor()=default;
    virtual std::string_view table() const=0;            // of the things that can be used: its rows are the numbers below
    virtual bool offers(int row) const=0;                // the menu lets it be chosen
    virtual bool forAll(int row) const=0;                // it is for everybody at once
    virtual bool wantsSavePoint(int row) const=0;
    virtual bool casts(int number) const=0;              // the spell can be cast in the menu
    virtual bool spreads(int number) const=0;            // and on everybody, when something lets it
    virtual std::vector<std::string> moods(const Character&) const=0; // what the character carries, in words
    virtual Used use(int row,const std::vector<Someone>&,std::size_t target,bool savePoint) const=0;
    // The caster pays when it is done. `target` is where the hand stands, also when the spell is for everybody.
    virtual Used cast(int number,int cost,const std::vector<Someone>&,std::size_t caster,const Worth& casterWorth,std::size_t target,bool everybody) const=0;
};
// The doors of a ruleset, for a provider that needs one of another.
struct Doors;

class Provider {
public:
    virtual ~Provider()=default;
    virtual void bring(ValueList&) const {}       // the values it brings
    virtual void bind(const ValueList&) {}         // when all are there: find those it needs, by name
    virtual void meet(const Doors&) {}             // and the doors it needs; throws by name when one is not offered
    virtual void begin(Character&) const {}        // its part of a character as they join (`row` says who)
    virtual void begin(Game&) const {}             // and its part of a new game: the bag, the stock
    virtual void choices(Choices& many) const {}   // of each choice that is its own: how many there are to choose from
    virtual void stage(const Character&,Stage&) const {}
    virtual void settle(const Character&,const Stage&,Worth&) const {}
    virtual const LevelsDoor* levels() const {return nullptr;}
    virtual const EquipmentDoor* equipment() const {return nullptr;}
    virtual const SocketsDoor* sockets() const {return nullptr;}
    virtual const StonesDoor* stones() const {return nullptr;}
    virtual const BagDoor* bag() const {return nullptr;}
    virtual const PointsDoor* points() const {return nullptr;}
    virtual const UsesDoor* uses() const {return nullptr;}
    virtual const JobsDoor* jobs() const {return nullptr;}
    virtual const Look* look() const {return nullptr;} // the provider of the slot `look`
};
struct Doors {
    const LevelsDoor* levels=nullptr;
    const EquipmentDoor* equipment=nullptr;
    const SocketsDoor* sockets=nullptr;
    const StonesDoor* stones=nullptr;
    const BagDoor* bag=nullptr;
    const PointsDoor* points=nullptr;
    const UsesDoor* uses=nullptr;
    const JobsDoor* jobs=nullptr;
};

// The column a provider reads. Throws with a sentence that names all three
// when providers.def does not list the column for that provider (a provider
// reads no other), or when the module's table has not got it in that kind.
const Column& reads(const Tables&,std::string_view provider,std::string_view table,std::string_view column);
// The columns providers.def lists, one a line: "provider table column kind".
std::string listColumns();
}
