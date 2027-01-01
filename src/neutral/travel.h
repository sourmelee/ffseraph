#pragma once
// The ways between a module's maps (docs/MODULES.md, "Ways between maps"): its
// doors, stairs and gates, read from the table `exits`, and who walks through
// them. Nothing in it belongs to one game: every game's builder writes its
// ways with the same columns (FFSentinel docs/modules/format.md), and a module
// without them is walked on one map as before.
//
// The rule is FFSentinel's tools/module_ways.py, which walks the same routes
// (tests/fixtures/module_ways_route.txt; a module of the owner in a private
// run): both must stand on the same square of the same map after every step.
#include "core/whereabouts.h"
#include "fights.h"
#include "vehicles.h"
#include "walk.h"
#include <deque>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace seraph::neutral {
// A way: a rectangle of squares of a map, and where it leads.
struct Way {
    enum class Kind {to,back,out}; // to a square; back to where one came from; out to a square, with everything before it forgotten
    int map=0,x=0,y=0,wide=1,high=1; // on this row of the table `maps`
    int toMap=-1,toX=0,toY=0;        // -1: the module does not say, or has no such map
    Kind kind=Kind::to;
    bool remembers=true;             // the square one leaves is one to come back to
    bool asked=false;                // taken only when the player asks for it
    int facing=4;                    // where one looks then: a direction, or 4 as before
    When when;                       // the story has it there
    unsigned by=0;                   // 0: for who walks, and for who comes in a vehicle that enters; else a bit for each vehicle it is for
    bool rides=false;                // the vehicle goes along; else it waits before the way
    int level=-1,toLevel=0;          // the level of its map it lies on (-1: all), and that of the square it leads to (core/map.h)
    bool holds(int px,int py) const {return px>=x&&py>=y&&px<x+wide&&py<y+high;}
};

// The ways of a module, and what its maps are called.
class Ways {
public:
    Ways()=default;
    // Throws with a sentence when the table's columns or rows are not what the format says. A module without the table, or
    // with one from before the ways had common columns, has none.
    explicit Ways(const Tables&);
    std::size_t size() const {return ways_.size();}
    int row(const std::string& map) const;           // the row of `maps` with this file; -1 none
    const std::string& file(int row) const;          // maps/NAME.map; empty: the module has no such map
    const std::string& place(int row) const;         // what the place is called; empty: it has no name
    const std::vector<std::string>& files() const {return files_;} // of every row
    // The first way of the table on this square of a level that the story has there and that is for who walks; with a vehicle for that one: its own, and when it `enters` those of who walks.
    const Way* at(int row,int x,int y,bool asked,int level=0,const Story& story={},int vehicle=-1,bool enters=false) const;
    const Way* into(int row,int vehicle=-1) const;   // the first way of the table that leads here from another map and is remembered
    std::vector<const Way*> onMap(int row,int level=-1,const Story& story={}) const; // active ways on a map (for minimap)
private:
    std::vector<Way> ways_;                          // those that are there in a new game, in the order of the table
    std::vector<std::vector<std::size_t>> on_;       // of each map
    std::vector<std::string> files_,places_;
};

// Who walks a module's maps and through its doors.
class Traveller {
public:
    static constexpr std::size_t kept=64;            // so many squares to come back to
    static constexpr int fade=6;                     // steps of the game the picture takes to go dark, and as many to come back
    // The module must outlive the traveller. Throws as Walker does.
    explicit Traveller(const Module&);

    // One step of the game, as Walker::tick. While the picture is dark nobody walks.
    // `dash` applies on foot only (halving tile step duration while keeping 30 Hz animation).
    void tick(std::optional<unsigned> direction,bool dash=false);
    // The player asks (Enter, A): a way under one's feet or before one that waits for it. True: it is taken.
    bool ask();
    // The player asks whoever or whatever is there: somebody, a chest (it is opened by openChest, people.h), else a way.
    // While somebody speaks the game does not step; the next step ends it.
    struct Answer {const Person* person=nullptr;const Chest* chest=nullptr;bool way=false;const Waits* fight=nullptr;bool scene=false;};
    Answer address() {return address({},{});}
    // With scenes (scenes.h): who has something to do though nothing to say, and whether one begins on the squares under and before the party.
    Answer address(const std::function<bool(const Person&)>& speaks,const std::function<bool(int x,int y)>& asked);
    ImagePixels render(int width,int height) const;

    // Which chests are opened, by their marks: asked whenever it matters. Without it all are closed.
    void setOpened(std::function<bool(int mark)> opened) {opened_=std::move(opened);}
    const Residents& residents() const {return residents_;}
    // The game that is played: whoever stands first in its party is who walks, dressed for their job, and the fights that wait
    // at a place (fights.h) ask it. It must outlive the traveller; without it the module's first character walks and none waits.
    void setGame(Game* game);
    // The story alone, where there is no game (tests).
    void setStory(const Story* story) {story_=story;}

    // For scenes: one step of the game in which everybody goes where they are sent (-1 the party), and nobody by themselves.
    void staged(const Sent&);
    Crowd& people() {return *crowd_;}
    Walker& party() {return *walker_;}
    // The party comes to another map as through a door, onto this very square; what it remembers stays. False: that map cannot be read.
    bool go(int map,int x,int y,unsigned facing);
    void refresh() {crowd_->refresh(story());}
    // Whether the last step of the game ended on another square, and no way was taken there: a battle may come.
    bool arrived() const {return arrived_;}
    const Waits* waits() const {return game_?fights_.at(*game_,map_,walker_->x(),walker_->y(),false):nullptr;}
    const Ways& ways() const {return ways_;}
    const Crowd& crowd() const {return *crowd_;}

    // What one rides, sails and flies (vehicles.h). Which vehicle the party sits in: a row of the table `vehicles`; -1 on foot.
    int riding() const {return fleet_->in;}
    const Vehicles& vehicles() const {return vehicles_;}
    const Fleet& fleet() const {return *fleet_;}
    int song() const {return fleet_->in<0?-1:vehicles_.all()[std::size_t(fleet_->in)].song;} // over that of the map; -1 none
    // The cheat: a vehicle comes to where one can board it. Says where it waits, or why it does not come.
    std::string call(std::size_t vehicle);
    // What asking would do about a vehicle here; empty: nothing.
    std::string offer() const;
    // Vehicles go as quick as they are (else a step of the game is one of who walks: for whoever counts squares).
    void setQuick(bool on) {quick_=on;}

    // Walls stop nobody (a cheat, for looking at maps one cannot reach on foot yet). The map's edge still does.
    void setThroughWalls(bool on);
    bool throughWalls() const {return walker_->throughWalls();}

    // For a saved game: where one stands, and that a game goes on there. Where the module no longer has the
    // map, one stands where the module begins; a square that is a wall by now gives the free one nearest to it.
    Whereabouts whereabouts() const;
    void goOn(const Whereabouts&);

    const Walker& walker() const {return *walker_;}
    int map() const {return map_;}                   // the row of `maps`; -1: the module has no table of them
    const std::string& place() const;                // what the place is called; may be empty
    bool changing() const {return dark_!=0;}         // on the way through a door
    int darkness() const {return dark_;}             // steps of the game into the change, 0 none
    std::size_t remembered() const {return behind_.size();}
    int arrivals() const {return arrivals_;}         // how often a way was taken
    // Why the last way was not taken; empty when there is nothing to say.
    const std::string& said() const {return said_;}
private:
    struct Spot {int map=0,x=0,y=0,level=0;};
    const Story& story() const {static const Story none;return story_?*story_:none;}
    bool take(const Way&,bool there=false);          // `there`: onto its very square, wall or none. False: it leads nowhere this module has; said() tells
    bool leads(const Way&) const;                    // it leads somewhere, for who walks
    void begin(unsigned direction);                  // before a step: who gets into something or out of it
    bool askVehicle();                               // the player asks, sitting in one or standing where one waits
    enum class Boards {step,none,ask};               // by a step onto it; also one that is carried else; by asking
    int waiting(const Fleet&,int row,int x,int y,Boards) const; // the vehicle that waits there; -1 none. `none`: by a step or carried
    void leave(Fleet&,int x,int y,bool beforeDoor) const; // the vehicle one sits in is left on that square
    static void sit(Fleet&,int vehicle);             // it is the party's now
    // The walker goes as what one sits in goes, and looks like it.
    void dress(Walker&,const std::shared_ptr<const Waters>&,const Fleet&) const;
    void ready();                                    // the vehicles by the names the module has now; those of a new game where the game has none yet
    bool letsOut(int vehicle,int x,int y) const {return waters_->letsOut(vehicle,x,y)&&!walker_->map().blocked(x,y,walker_->level());}
    const ImagePixels& craft(const std::string& sheet) const;
    std::vector<bool> shore() const;                 // the squares beside those who walks reaches without taking a way
    void step(std::optional<unsigned> direction,bool advanceAnimation=true,bool dash=false);
    void change();                                   // in the dark: the next map
    void follow();                                   // whoever stands first in the party walks
    std::unique_ptr<Walker> open(int row) const;
    // Everybody on the map of `walker_`, as they are when one comes.
    std::unique_ptr<Crowd> gather(int row,const Walker&,int arrivals) const;
    void settle(std::unique_ptr<Crowd>);             // they and the walker stand in each other's way
    bool opened(int mark) const {return opened_&&opened_(mark);}
    const Module& module_;
    Ways ways_;
    Residents residents_;
    Fights fights_;
    Guards guards_;
    Vehicles vehicles_;
    Game* game_=nullptr;
    Fleet own_,nextFleet_;                           // own_: without a game
    Fleet* fleet_=&own_;
    std::shared_ptr<const Waters> waters_,nextWaters_; // of the map of walker_, and of next_
    int boards_=-1;                                  // the vehicle one gets into when this step ends, waiting on the square the step leads to
    bool quick_=true;
    mutable std::map<std::string,ImagePixels> crafts_;
    const Story* story_=nullptr;
    bool arrived_=false;
    std::function<bool(int)> opened_;
    Figure figure_;
    std::pair<int,int> walks_{-1,-1};                // whose figure that is, and in which job; -1 the module's first character
    std::unique_ptr<Walker> walker_;
    std::deque<Spot> behind_;
    std::string said_;
    std::optional<Way> taken_;
    std::unique_ptr<Crowd> crowd_,nextCrowd_;
    std::unique_ptr<Walker> next_;                   // read before the picture goes dark, so that a damaged map changes nothing
    Spot arrival_;
    int map_=-1,dark_=0,arrivals_=0;                 // dark_: steps into the change, 1 to 2 * fade
};
}
