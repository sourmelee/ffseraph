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
struct Spell {int number=0,cost=0,targets=0,all=0,fourfold=0,times=0,beside=0,turbo=0;int held=-1;bool closed=false;}; // held: how many there are of a spell that is held by number, -1 when it is not; closed: it is known, and nothing the character has set lets them cast it
struct Reaction {int when=0,number=0,chance=0;}; // what is done unasked, when, and how likely
struct SpellList { // a menu of spells, place for place
    std::string name;
    std::vector<std::optional<Spell>> places;
    std::string table; // row `first` + a spell's number of this table of the module says what the spell is called
    int first=0;
    // Of a list the menu shows by itself (`listsByCommand`): the command it belongs to, how many spells stand side by side,
    // and whether anything that is set gives the command. A place without a spell stays free there.
    int command=-1,columns=2;
    bool on=true;
};
struct Abilities {
    std::vector<std::optional<Command>> menu; // the menu of commands, place for place
    std::string commands;                     // the table of the module whose rows are the commands, by number
    int columns=1;                            // of that menu
    std::vector<SpellList> lists;
    bool listsByCommand=false;                // the menu asks for a command first and then shows its list, instead of all as one
    std::vector<Reaction> reactions;
    std::uint32_t marks=0;                    // bits their provider gives a meaning (under water, long range ...)
    std::vector<int> party;                   // what the character does for the whole party, as its provider orders it
    std::vector<int> support;                 // abilities that are set and work by themselves, by the number their provider gives them
};
// What the player has chosen that changes what a character is worth.
struct Choices {int magicOrder=0;};

struct Stage {
    const Choices* choices=nullptr;
    std::vector<int> base,percent,plain; // by value: what it starts from, hundredths added, a plain sum on top
    std::vector<int> fixed;              // by value: the part of `base` that is the character's own and no job scales
    // What is worn says about elements and statuses, as bits of the ruleset's scale.
    std::uint32_t hitsWith=0,halves=0,nothingFrom=0,healedBy=0; // elements
    std::uint32_t weakTo=0,strengthens=0;                       // elements: that hurt more; whose attacks grow
    std::uint32_t gives=0,keepsOut=0;                           // statuses: with a hit; never suffered
    Abilities abilities;
};
struct Worth {
    std::vector<int> values; // by the ruleset's values
    int weaponAttack=-1;     // before the menu adds strength and level, where the game distinguishes them
    int hp=0,mp=0;           // now, never above their most
    std::uint32_t hitsWith=0,halves=0,nothingFrom=0,healedBy=0,gives=0,keepsOut=0,weakTo=0,strengthens=0;
    // Where the rules reckon elements and statuses in hundredths: what of a
    // blow is of the elements it hits with, how likely the statuses are it
    // gives, and what is kept off of each (above 100 of an element: healed).
    int hitsShare=0,givesChance=0;
    std::vector<int> elements,statuses; // in the order of the door `junction`; empty: these rules have no such numbers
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
    // `gains`: whether this provider has that rule yet. `next` gives the
    // throws (0 to 7), for a game whose levels are not all alike.
    virtual bool gains() const {return false;}
    virtual int gain(Character&,std::uint32_t,const std::function<int()>& /*next*/) const {return 0;}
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
    virtual std::size_t many() const=0;           // jobs a character can have levels of: the first rows
    virtual bool hasLevels(int job) const=0;
    virtual std::vector<Lesson> lessons(int job) const=0; // level for level
    virtual int cost(int job,int level) const=0;          // the points it takes to leave a level of it, 0: none can
    virtual bool changes(const Character&) const=0;       // whether they can take another job at all
    virtual bool changesOutfit() const {return true;}      // whether changing job puts the equipment away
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
    // Whether a character knows a spell: learned, or through another it goes with.
    virtual bool knows(const Character&,int spell) const=0;
    // The cheat: all that the levels of a character's jobs teach; how much of it is new.
    virtual int teach(Character&) const=0;
    // Whether a spell is one the player's characters learn, from a job or wherever the game sells it.
    virtual bool learnable(int /*spell*/) const {return false;}
    // What having mastered every job brings, once; an empty answer: nothing, or not yet.
    virtual std::string mastered(Character&) const=0;
    virtual void everything(Game&) const=0;                 // the cheat: every job there is, and points to raise them
};
// Door "cells": abilities set in places that stand in a fixed order. Some are
// filled by the job and cannot be changed; an ability lies over as many of
// the others as it costs.
struct CellsDoor {
    virtual ~CellsDoor()=default;
    virtual std::string_view table() const=0; // of the module, whose rows are the abilities
    struct Place {enum class Kind {fixed,open,covered};Kind kind=Kind::open;int ability=-1;}; // covered: the ability before it lies over this one too
    virtual std::vector<Place> places(const Character&) const=0;
    virtual std::vector<std::string_view> orders() const=0; // the ways the list can be sorted, by name
    virtual std::vector<int> offers(const Character&,int order) const=0; // what can be set, whether it is in use or not
    virtual int cost(int ability) const=0;
    virtual bool active(const Character&,int ability) const=0; // it, or a stronger one of its kind, is in use already
    // Sets an ability at a place, or nearby where it does not fit; -1 as the ability empties the place. What lies in the
    // way goes. The place it begins at, -1: it does not fit.
    virtual int set(Character&,std::size_t place,int ability) const=0;
    virtual void clear(Character&) const=0; // another job begins with empty cells
    virtual bool sound(const Character&) const=0; // whether what is written in the cells can stand there: asked of a saved game
    // What those in use let a character wear beyond their job: kinds of things (bits, as the game counts its kinds), one
    // weapon in both hands, a weapon in each.
    struct Lets {
        std::uint32_t kinds=0;
        bool bothHands=false,twoWeapons=false;
        friend bool operator==(const Lets& a,const Lets& b){return a.kinds==b.kinds&&a.bothHands==b.bothHands&&a.twoWeapons==b.twoWeapons;}
    };
    virtual Lets lets(const Character&) const {return {};}
    // For a game whose abilities open its spells: by family of spells, the levels those in use open (bit 0: the first), and
    // the families (bits) that have a command by what the job brings and what is set, and by any learned ability besides.
    struct Schools {std::vector<std::uint32_t> opens;std::uint32_t set=0,learned=0;};
    virtual Schools schools(const Character&) const {return {};}
};
// Door "equipment": where a character wears something.
struct Place {std::string name,table;bool mayBeEmpty=false;};
struct EquipmentDoor {
    virtual ~EquipmentDoor()=default;
    virtual const std::vector<Place>& places() const=0;
    virtual std::size_t count(std::size_t place) const=0; // rows of the place's table
    // Whether this character may wear that row there (-1: nothing).
    virtual bool mayWear(int characterRow,std::size_t place,int row) const=0;
    // Whether what is worn comes out of the bag and goes back there.
    virtual bool fromBag() const {return true;}
    // What all that is worn adds to a value of the ruleset, for a game whose levels ask that.
    virtual int lifts(const Character&,int /*value*/) const {return 0;}
    // For a game where it hangs on more than who it is (their job, what else they wear, abilities): the character as they are now.
    virtual bool mayWearNow(const Character& c,std::size_t place,int row) const {return mayWear(c.row,place,row);}
    virtual std::vector<int> among(const Character& c,std::size_t place,const std::vector<int>& rows) const { // those of the rows they may wear there now
        std::vector<int> out;
        for(const int row:rows)if(mayWearNow(c,place,row))out.push_back(row);
        return out;
    }
    virtual std::string closed(const Character&,std::size_t /*place*/) const {return {};} // why nothing can be changed there, a sentence; empty: it can
    virtual std::vector<std::string_view> orders(std::size_t /*place*/) const {return {};} // the ways the list for a place can be sorted, by name
    virtual void sort(std::vector<int>& /*rows*/,std::size_t /*place*/,int /*order*/) const {}
    virtual std::vector<int> grants(const Character&) const {return {};} // the abilities (door `cells`) that what is worn brings
    // Where one change can move more than one thing, the provider makes it
    // itself, with the bag. The answers as those of Rules::wear; the caller
    // hands in a copy and drops it when there is one.
    virtual bool changes() const {return false;}
    virtual std::string wear(Game&,int /*character*/,std::size_t /*place*/,int /*row*/) const {return {};}
    virtual std::string strongest(Game&,int /*character*/) const {return {};} // the strongest of the bag in every place
    virtual std::string undress(Game&,int /*character*/) const {return {};}   // all is taken off that can be
    virtual bool canHoldAll(const Game&,int /*character*/) const {return true;} // whether the bag has room for all that is worn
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
// Door "encounters": battles that come to whoever walks the maps.
struct Met {
    int battle=-1;
    bool surprise=false;
    // A field event can supply the formation directly instead of a table row.
    struct Enemy {int monster,x,y,flags;};
    std::vector<Enemy> enemies{};
    int backdrop=-1,script=0;
    unsigned initiative=0;
    bool canFlee=true,defeatReturns=false;
    std::vector<std::string> messages{};
    // Field-led battles share the same random stream as preceding events.
    std::function<std::uint32_t()> draw{};
};
struct EncountersDoor {
    virtual ~EncountersDoor()=default;
    virtual bool here(const Game&,int map,int x,int y) const=0; // whether any can come on this square of this row of `maps`
    // Somebody has walked onto a square. `party`: what each place of the party is worth. What the rule keeps lies in Game::road.
    virtual Met step(Game&,int map,int x,int y,const std::vector<Worth>& party) const=0;
    virtual void wake(Game&) const=0;                           // a saved game goes on, or a battle that was met is over
};
// Door "parties": several parties that are led in turn, and the bags that are
// carried in turn, each with its gil and with what everybody knows who
// carries it. Which party is led and which bag is carried the story says;
// that itself is core/parties.h. A party has places for those who fight and
// behind them for those who go along (`reserve` of the card).
struct Stand {int who=-1;int back=-1;}; // for a place: a row of `characters`, -1 nobody; back: 0 in the front row, 1 in the back row, -1 as they stood
struct PartiesDoor {
    virtual ~PartiesDoor()=default;
    virtual std::string_view table() const=0; // of the module, whose rows are the parties: what each is called
    virtual std::size_t many() const=0;
    virtual std::size_t bags() const=0;
    // Of the party that is led. Who stands there from the first place on;
    // everybody else leaves. Who is named twice stands where they came first.
    virtual void lineUp(Game&,const std::vector<Stand>&) const=0;
    // Somebody comes, to that place, or (-1) to the first free one; who is
    // there already stays where they are. Where somebody stands it is the
    // first free place as well, unless `insists`: then that one goes. Says
    // whether they are in the party now.
    virtual bool join(Game&,Stand,int place=-1,bool insists=false) const=0;
    virtual void leave(Game&,int character) const=0;
    // All bags become the first, which is carried from then on.
    virtual void unite(Game&) const=0;
};
// Door "mp": magic points to pay with.
struct PointsDoor {
    virtual ~PointsDoor()=default;
    virtual bool enough(const Character&,int cost) const=0;
    virtual void pay(Character&,int cost) const=0;
};
// Door "uses": what an item or a spell does outside battle.
struct Someone {Character* who=nullptr;int hpMost=0,mpMost=0;Game* game=nullptr;const Worth* worth=nullptr;}; // a place of the party; who nullptr: nobody stands there; game: the one they are in; worth: by the whole ruleset
using Throws=std::function<int()>; // the next throw of the game that is played, a byte: 0 to 255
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
    // Whom a thing is for besides one of the party: everybody the player
    // knows (with forAll), a guardian, or no character at all.
    virtual bool beyondParty(int) const {return false;}
    // The game would let it be used, and what it does is not built here: a sentence, so that nobody is asked on whom.
    virtual std::string lacks(int /*row*/) const {return {};}
    virtual bool onGuardians(int) const {return false;}
    virtual bool onCharacters(int) const {return true;}
    virtual Used useOnGuardian(Game&,int /*row*/,int /*guardian*/) const {return Used::unknown;}
    // Why this character cannot cast now, a sentence; empty: they can.
    virtual std::string hindered(const Character&) const {return {};}
    // The same of one spell: what stops this one and not every other.
    virtual std::string hinders(const Character&,int /*number*/) const {return {};}
    // The caster pays when it is done. `target` is where the hand stands, also when the spell is for everybody.
    virtual Used cast(int number,int cost,const std::vector<Someone>&,std::size_t caster,const Worth& casterWorth,std::size_t target,bool everybody) const=0;
    // The same two with the throws of the game that is played. A door that needs none leaves them as they are.
    virtual Used use(int row,const std::vector<Someone>& party,std::size_t target,bool savePoint,const Throws&) const {return use(row,party,target,savePoint);}
    virtual Used cast(int number,int cost,const std::vector<Someone>& party,std::size_t caster,const Worth& casterWorth,std::size_t target,bool everybody,const Throws&) const {
        return cast(number,cost,party,caster,casterWorth,target,everybody);
    }
};
// Door "abilities": what a character can learn, and what of it is set.
struct OwnAbility {
    std::string_view table;int row=0; // what it is called and what it does
    int number=0;                     // as its game counts it
    int points=0,need=0;              // gathered, and at how many it is learnt
    bool learnt=false;                // for good
    std::vector<std::size_t> given;   // the places of equipment where something worn gives it now
    bool settable=false,set=false;    // it works by itself once it is set; it is
    int cost=0;                       // what setting it takes
    bool here() const {return learnt||!given.empty();}
};
struct AbilitiesDoor {
    virtual ~AbilitiesDoor()=default;
    virtual std::size_t most() const=0;                                              // `learned` and `chosen` of a character are that long
    virtual std::vector<std::pair<int,OwnAbility>> list(const Character&) const=0;    // each with its place among them, in the game's order
    virtual std::string_view gathers() const=0;                                      // what the game calls the points
    virtual std::string_view currency() const=0;                                     // the value of the ruleset that says how much can be set
    virtual int left(const Character&,const Worth&) const=0;                         // and how much of it is still free
    // Sets what is not set, and takes off what is. An empty answer: done; else a sentence for the player, and nothing has changed.
    virtual std::string turn(Character&,int place,const Worth&) const=0;
    virtual void changed(Character&) const=0;                                        // something else is worn: what only the old thing gave is no longer set
    virtual std::vector<int> gain(Character&,int points) const=0;                    // the points of a battle; the places of what is learnt with them
};
// Door "stocks": spells a character holds by number.
struct StocksDoor {
    virtual ~StocksDoor()=default;
    virtual std::size_t places() const=0;     // a character has
    virtual int most() const=0;               // of one spell
    virtual std::string_view table() const=0; // the spells are its rows
    virtual int held(const Character&,int spell) const=0;
    virtual int add(Character&,int spell,int count) const=0;   // says how many went in
    virtual void take(Character&,int spell,int count) const=0; // with the last one the place is empty and the spell is junctioned nowhere
    // Places with nothing left are emptied; what is not held is junctioned nowhere.
    virtual void tidy(Character&) const=0;
    // Two characters change what a place of each holds; a spell the other has already is put together with it.
    virtual bool mayExchange(const Character&,std::size_t place,const Character& other,std::size_t there) const=0;
    virtual void exchange(Character&,std::size_t place,Character& other,std::size_t there) const=0;
    virtual bool giveAll(Character& from,Character& to) const=0; // as far as there is room; says whether any went
};
// Door "gf": the guardians.
struct Learnable {int ability=0,place=-1;bool known=false;}; // place: in the guardian's own list, -1 when it is not known from there
struct GuardiansDoor {
    virtual ~GuardiansDoor()=default;
    virtual std::size_t count() const=0;
    virtual std::string_view table() const=0;     // the guardians are its rows
    virtual std::string_view abilities() const=0; // and what they learn the rows of this one
    virtual int topLevel() const=0;
    virtual int level(int guardian,std::uint32_t experience) const=0;
    virtual std::uint32_t experience(int guardian,int level) const=0; // all it needs to leave that level
    virtual int hpMost(const Game&,int guardian) const=0;
    // What it knows and, with `offered`, what it can learn now, in the order of the abilities.
    virtual std::vector<Learnable> list(const Game&,int guardian,bool offered=true) const=0;
    virtual std::vector<int> own(int guardian) const=0;              // every ability of its own list
    virtual int price(int ability) const=0;                          // the points it takes to learn it
    virtual int gathered(const Game&,int guardian,int ability) const=0; // of those
    virtual int with(const Game&,int guardian) const=0;              // the character it goes with, -1 nobody
    virtual bool learn(Game&,int guardian,int ability) const=0;      // the next points go to that ability
    virtual bool teach(Game&,int guardian,int ability) const=0;      // it knows it now, whatever would open it
};
// Door "junction": spells that stand at places of a character and lift it, and
// what else the guardians that go with a character open.
struct JunctionPlace {
    enum class Kind {value,hitsElement,hitsStatus,againstElement,againstStatus};
    std::string name;
    Kind kind=Kind::value;
    int value=-1; // of the ruleset's values
};
struct Opened {std::vector<bool> places;std::size_t commands=0,abilities=0;AbilitySet known;}; // places by number; how many commands and abilities can be set; what the guardians know
struct JunctionDoor {
    virtual ~JunctionDoor()=default;
    virtual const std::vector<JunctionPlace>& places() const=0;
    virtual const std::vector<int>& order() const=0;                // in which a page lists them
    virtual const std::vector<std::string>& elements() const=0;     // of Worth::elements
    virtual const std::vector<std::string>& statuses() const=0;     // of Worth::statuses
    virtual const std::vector<std::string>& wishes() const=0;       // what `automatic` can be asked for
    virtual std::string_view abilities() const=0;                   // what can be set: rows of this table
    virtual Opened opened(const Game&,int character) const=0;
    virtual bool fits(int spell,std::size_t place) const=0;         // whether it gives anything there
    // A spell the character holds goes to a place; there already, it is taken off.
    virtual bool junction(Game&,int character,std::size_t place,int spell) const=0;
    virtual void automatic(Game&,int character,std::size_t wish) const=0;
    // What can be set at a place: the commands' places first, then those of the abilities.
    virtual std::vector<int> offers(const Game&,int character,std::size_t place) const=0;
    virtual bool set(Game&,int character,std::size_t place,int ability) const=0; // what is there already is taken out; -1 empties the place
    // A guardian goes with a character, or no more. `before`: the character
    // as the page was entered; what was set then comes back with it.
    virtual bool give(Game&,int character,int guardian,const Character* before=nullptr) const=0;
    virtual bool take(Game&,int character,int guardian) const=0;
    virtual void leave(Game&,int character) const=0;                // the page is left
};
// Door "limit": breaks that a gauge releases. They stand level by level, so
// many places each; Character::limits has a bit for each place.
struct LimitDoor {
    virtual ~LimitDoor()=default;
    virtual int tiers() const=0;              // its levels, counted from 1
    virtual int places() const=0;             // of a level
    virtual int full() const=0;               // of the gauge
    virtual std::string_view table() const=0; // whose rows the breaks are
    virtual int at(int characterRow,int level,int place) const=0; // that row, -1 when nothing stands there
    virtual bool knows(const Character&,int level,int place) const=0;
    virtual void teach(Character&,int level,int place,bool knows) const=0;
    virtual bool choose(Character&,int level) const=0; // false: nothing of that level is known, and nothing has changed
    virtual void struck(Character&,int damage,int hpMost) const=0; // an enemy's blow fills the gauge
    virtual void fought(Character&,int beaten,int uses) const=0;   // a battle is over: enemies beaten, uses of the chosen level's first break
    virtual bool book(int itemRow) const=0;                        // a row of `items` that teaches a break
    virtual bool read(Character&,int itemRow) const=0;             // false: not for them, or not yet; the book is kept
};
// Door "shops": what shops sell and what they pay. Which shop is open, a
// script of the field or the menu's cheat says; the caller moves the things
// and the gil (Rules::buy, sell).
struct Good {bool stone=false;int number=0,recipe=-1;bool spell=false;}; // a kind of stone, or a number of the bag, or a row of the spells, which everybody who carries the bag then knows; recipe: which of the shop's recipes makes it, -1 it is sold as it is
struct Part {int number=0,count=0;};                   // of the bag
struct ShopsDoor {
    virtual ~ShopsDoor()=default;
    virtual std::size_t count() const=0;
    virtual std::string name(std::size_t shop) const=0;  // what it is
    virtual std::string place(std::size_t shop) const=0; // where it is, empty when nothing says so
    virtual const std::vector<Good>& goods(std::size_t shop) const=0;
    virtual std::uint32_t price(const Good&) const=0;
    virtual int most(const Game&,const Good&) const=0;   // how many can be bought now
    virtual long long worth(int number) const=0;         // paid for one of the bag, -1 when no shop takes it
    virtual long long worth(const Stone&) const=0;
    // The same as it is in this game: what is sold and for how much can hang on what the party has learned.
    virtual std::vector<Good> goods(const Game&,std::size_t shop) const {return goods(shop);}
    virtual std::uint32_t price(const Game&,const Good& good) const {return price(good);}
    virtual long long worth(const Game&,int number) const {return worth(number);}
    virtual bool calls(const Game& game,std::size_t shop) const {return shop<game.visited.size()&&game.visited[shop];} // whether it comes when it is called (door `refining`)
    virtual std::uint32_t purse() const {return 0xFFFFFFFFU;} // the most gil
    // A shop that makes things of others (synthesis): each good there has a recipe, its price is the work's, and the shop buys nothing.
    virtual bool makes(std::size_t) const {return false;}
    virtual std::vector<Part> takes(const Good&) const {return {};}   // what one of it takes out of the bag besides the gil
    virtual bool there(std::size_t) const {return true;}              // false: a number of the game behind which no shop stands
    virtual bool ready(const Game& game,const Good& good) const {return price(game,good)<=game.gil;} // whether it is written bright
    virtual int compares(const Good&) const {return -1;}              // the value (of ValueList) such a thing is judged by; -1: the one it changes most
};
// Door "refining": what the whole party can do from the menu by what its
// guardians have learned: things, spells and cards are made into others, a
// shop comes when it is called. The caller asks how often (Rules::refine).
struct Service {enum class Kind {itself,refines,callsShops,remodels};int ability=0;Kind kind=Kind::itself;}; // itself: it works unasked
struct Stuff {enum class Kind {thing,spell,card};Kind kind=Kind::thing;int number=0;}; // a number of the bag, a row of the table of the door `stocks`, a row of the table of cards
struct Recipe {Stuff from,to;int need=1,gives=1,level=0;};                             // level: what a guardian that knows the ability must have
struct RefiningDoor {
    virtual ~RefiningDoor()=default;
    virtual std::string_view abilities() const=0;                     // the table whose rows the services are
    virtual std::string_view cards() const=0;                         // the table of the cards
    virtual int mostOf(int card) const=0;                             // so many of a card the player can have
    virtual std::vector<Service> services(const Game&) const=0;       // those the party has, in the game's order
    virtual const std::vector<Recipe>& recipes(int ability) const=0;  // no two of them take the same
    virtual int level(const Game&,int ability) const=0;               // the highest of the guardians that know it, 0 none
    virtual int held(const Game&,const Stuff&,int character) const=0; // of a spell: by the character
    virtual bool room(const Game&,const Stuff&,int character) const=0; // whether the character has a place for that spell
    // How often a recipe can be worked now, as far as what it takes and the most one can have go; its level is not asked.
    virtual int times(const Game&,const Recipe&,int character) const=0;
    virtual void refine(Game&,const Recipe&,int times,int character) const=0;
};
// Door "remodel": what a character wears is made into another of its kind,
// from things of the bag and gil. What was worn is gone.
struct RemodelDoor {
    struct Offer {int row=0;bool now=false;}; // now: everything for it is there
    virtual ~RemodelDoor()=default;
    virtual std::size_t place() const=0;                          // of the door `equipment`
    virtual bool serves(int characterRow) const=0;                // whether anything is made for them at all
    virtual const std::vector<Part>& parts(int row) const=0;
    virtual std::uint32_t gil(int row) const=0;                   // must be there
    virtual std::uint32_t cost(const Game&,int row) const=0;      // is paid
    // What can be made for a character: only what the player knows of. What
    // everything is there for is known from then on (`learn`, when a shop is entered or left).
    virtual std::vector<Offer> offers(const Game&,int character) const=0;
    virtual void learn(Game&) const=0;
    virtual std::vector<int> shows(int itemRow) const=0;          // what a magazine teaches to make: a row of `items`; empty: it is none
};
// The doors of a battle: core/battle.h.
struct TimeDoor;struct TranceDoor;
struct MindsDoor;
struct ActionsDoor;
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
    virtual const PartiesDoor* parties() const {return nullptr;}
    virtual const UsesDoor* uses() const {return nullptr;}
    virtual const JobsDoor* jobs() const {return nullptr;}
    virtual const CellsDoor* cells() const {return nullptr;}
    virtual const StocksDoor* stocks() const {return nullptr;}
    virtual const GuardiansDoor* guardians() const {return nullptr;}
    virtual const JunctionDoor* junction() const {return nullptr;}
    virtual const LimitDoor* limit() const {return nullptr;}
    virtual const TranceDoor* trance() const {return nullptr;}
    virtual const ShopsDoor* shops() const {return nullptr;}
    virtual const RefiningDoor* refining() const {return nullptr;}
    virtual const RemodelDoor* remodel() const {return nullptr;}
    virtual const AbilitiesDoor* learning() const {return nullptr;} // the door `abilities` (JobsDoor has that name for a table)
    virtual const TimeDoor* time() const {return nullptr;}
    virtual const MindsDoor* minds() const {return nullptr;}
    virtual const ActionsDoor* actions() const {return nullptr;}
    virtual const EncountersDoor* encounters() const {return nullptr;}
    virtual const Look* look() const {return nullptr;} // the provider of the slot `look`
};
struct Doors {
    const LevelsDoor* levels=nullptr;
    const EquipmentDoor* equipment=nullptr;
    const SocketsDoor* sockets=nullptr;
    const StonesDoor* stones=nullptr;
    const BagDoor* bag=nullptr;
    const PointsDoor* points=nullptr;
    const PartiesDoor* parties=nullptr;
    const UsesDoor* uses=nullptr;
    const JobsDoor* jobs=nullptr;
    const CellsDoor* cells=nullptr;
    const StocksDoor* stocks=nullptr;
    const GuardiansDoor* guardians=nullptr;
    const JunctionDoor* junction=nullptr;
    // What a character is worth by the whole ruleset; not to be asked in a stage.
    std::function<Worth(const Character&)> worth;
    const LimitDoor* limit=nullptr;
    const TranceDoor* trance=nullptr;
    const ShopsDoor* shops=nullptr;
    const AbilitiesDoor* abilities=nullptr;
    const RefiningDoor* refining=nullptr;
    const RemodelDoor* remodel=nullptr;
    const TimeDoor* time=nullptr;
    const MindsDoor* minds=nullptr;
    const ActionsDoor* actions=nullptr;
    const EncountersDoor* encounters=nullptr;
};
// Whether a guardian the player has knows an ability, whomever it goes with; and the highest level among those that do, 0 none.
int levelOfKnowing(const GuardiansDoor&,const Game&,int ability);

// The column a provider reads. Throws with a sentence that names all three
// when providers.def does not list the column for that provider (a provider
// reads no other), or when the module's table has not got it in that kind.
const Column& reads(const Tables&,std::string_view provider,std::string_view table,std::string_view column);
// The columns providers.def lists, one a line: "provider table column kind".
std::string listColumns();
}
