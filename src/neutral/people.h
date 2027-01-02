#pragma once
// Who stands on a module's maps, and the chests there (docs/MODULES.md,
// "People and chests"): the tables `people`, `talk` and `chests` in the
// columns every module shares (FFSentinel docs/modules/format.md). Nothing in
// it belongs to one game.
//
// The rule is FFSentinel's tools/module_people.py, which walks the same routes
// (tests/fixtures/module_people_route.txt; the owner's modules in a private
// run): after every step of the game everybody stands on the same square,
// looks the same way and has come as far on the way to the next one.
#include "core/figure.h"
#include "core/game.h"
#include "core/map.h"
#include "core/story.h"
#include "core/tables.h"
#include "../image_assets.h"
#include <cstdint>
#include <filesystem>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace seraph::neutral {
class Rules;
// Whom a scene has sent somewhere (scenes.h): a row of `people`, or -1 the leader of the party. First across, then up or down; `along`: the other way round.
struct Goes {int x=0,y=0;bool along=false;int pace=0;};
using Sent=std::map<int,Goes>;
std::optional<unsigned> towards(int x,int y,const Goes&); // the next direction; none: they are there
struct Person {
    int row=0,map=0,x=0,y=0,level=0; // the row of `people`, that of `maps`, the square and its level; -1: on none, only seen
    int figure=-1;            // a row of `figures`; -1: nobody is seen (a well, a sign)
    unsigned facing=1;
    bool solid=true;          // stands in the way
    bool turns=true;          // looks at who speaks to them
    bool walks=false;         // walks about, else stays
    bool treads=false;        // shows the walk on the spot while standing
    int over=0;               // may be spoken to over so many closed squares: 1 over a counter
    int heals=0;              // makes the party whole when it answers: 1 HP, 2 MP, 4 what ails them
    int pause=95,pace=12;     // steps of the game between two walks, and for a square
    int areaX=0,areaY=0,areaWide=0,areaHigh=0; // where they walk; wide 0: anywhere on the map
    std::vector<int> keeps;   // if any: the only squares they walk to, y * width of the map + x, in order
    std::vector<int> says;    // rows of `talk`
    int shop=-1;               // optional shop row, opened instead of a line
    When when;                // the story has them there
    bool there=true;          // else they come only when a scene lets them stand somewhere
};
struct Chest {
    int row=0,map=0,x=0,y=0,level=0;
    int mark=0;               // what a saved game remembers; the same chest on two forms of a map has one mark
    int number=-1,count=1;    // of the bag; -1 nothing
    std::uint32_t gil=0;
    int stone=-1;             // a new stone of this kind (door `materia`); -1 none
    bool solid=true;
    int closed=0,opened=0;    // squares of the map's sheets drawn there (sheet * 256 + tile), 0 nothing
};
struct Line {std::string speaker,text;};

// Everybody of a module, and its chests that are there.
class Residents {
public:
    Residents()=default;
    // Throws with a sentence when columns or rows are not what the format says. A module without the tables, or with
    // some from before they had common columns, has nobody.
    explicit Residents(const Tables&);
    const std::vector<Person>& people() const {return people_;} // every row of the table
    const std::vector<Chest>& chests() const {return chests_;}
    const Line& line(int row) const {return talk_.at(std::size_t(row));}
    std::vector<const Person*> on(int map) const;
    std::vector<const Chest*> chestsOn(int map) const;
private:
    std::vector<Person> people_;
    std::vector<Chest> chests_;
    std::vector<Line> talk_;
};

// What is drawn on a map beside the party (walk.h).
struct Shown {
    const ImagePixels* sheet=nullptr;
    FigureSheet::Cell cell;
    int px=0,py=0;            // the middle of the square, in dots of the map
    unsigned front=0;         // the parts before the layers over the figures
    int round=-1;             // where they are seen again beyond a seam: 1 from side to side, 2 from top to bottom, 0 nowhere; -1 as the map goes round
};
struct Patch {int x=0,y=0,tile=0;}; // a square of the map's sheets, over the ground

// The people of one map, moving.
class Crowd {
public:
    using Asks=std::function<bool(int x,int y,int level)>;
    // `may(x,y,direction,level)`: the field's rule for a step; `way(x,y,level)`: whether a way lies there. The figures' sheets are read
    // from the module's folder; throws by name when one is missing. `Residents` and the map must outlive the crowd.
    Crowd(const std::filesystem::path& folder,const Tables&,const Residents&,int map,int arrivals,const ModuleMap&,
          std::function<bool(int,int,unsigned,int)> may,Asks way,const Story& story={});
    // One step of the game. `party`: whether the party stands on a square or walks to it.
    void tick(const Asks& party);
    // Whether somebody or something solid is on the square.
    bool taken(int x,int y,int level) const;

    // Who or what answers when the party, on x, y of a level and looking `facing`, asks. Neither: nobody does.
    struct Answer {const Person* person=nullptr;const Chest* chest=nullptr;};
    // `speaks`: who has nothing to say but something to do (a scene).
    Answer ask(int x,int y,unsigned facing,int level,const std::function<bool(int mark)>& opened,const std::function<bool(const Person&)>& speaks={});
    // All is said: who turned round and does not walk about looks again where they looked.
    void said();

    // For scenes (scenes.h). Everybody moves as they are sent, nobody by themselves.
    void staged(const Sent&);
    struct Where {int x=0,y=0;bool walking=false;};
    std::optional<Where> where(int row) const;           // none: they are not there
    void look(int row,unsigned facing);
    void stand(int row,int x,int y,unsigned facing);     // there or not; the figure's sheet is read then
    void pose(int row,int cell,bool turned);             // of their sheet, until they walk, look or stand again; -1: as they stand
    void leave(int row);                                 // until the map is left
    void refresh(const Story&);                          // whom the story takes away goes, whom it brings stands at their place
    void forget(){turned_=nullptr;}                      // who turned round stays so

    std::vector<Shown> shown() const;
    std::vector<Patch> patches(const std::function<bool(int mark)>& opened) const;
    // For the comparison with the reference: everybody's row, square, direction, whether they walk, and how far they have come.
    std::string state() const;
    std::size_t size() const {return here_.size();}
    // Positions of visible people and chests on this map (for minimap overlay).
    std::vector<std::array<int,3>> peopleSpots() const {
        std::vector<std::array<int,3>> out;
        for(const auto& s:here_)if(s.who&&s.who->figure>=0)out.push_back({s.x,s.y,s.level});
        return out;
    }
    const std::vector<const Chest*>& chests() const {return chests_;}
private:
    struct Somebody {
        const Person* who;
        int x,y;unsigned facing;
        int elapsed=0,wait=0,pace=0;    // pace: that of the square they are on the way over
        bool walking=false;
        int level=0;
        int animPhase=0;
        unsigned animFacing=1;
        bool animWalking=false;
        int pose=-1;bool turned=false;            // a cell of the sheet they show while they do not walk
    };
    void advanceAnim(Somebody&) const;
    bool on(const Somebody&,int x,int y,int level) const; // stands on that square, or walks from or to it
    int below(int n);
    Somebody* find(int row);
    Somebody& add(const Person&);
    void dress(const Person&);
    void arrive(Somebody&) const;                         // on the next square, over a seam or onto another level too
    int pause(const Person&);
    bool taken(int x,int y,int level,const Somebody* but) const;
    bool free(const Somebody&,unsigned direction,const Asks& party) const;
    std::filesystem::path folder_;
    const Tables* tables_;
    const Residents* all_;
    int row_;
    std::set<int> gone_;
    std::vector<Somebody> here_;
    std::vector<const Chest*> chests_;
    std::map<int,Figure> figures_;
    std::map<int,ImagePixels> sheets_;
    const ModuleMap* map_;
    std::function<bool(int,int,unsigned,int)> may_;
    Asks way_;
    std::uint32_t lots_=1;
    Somebody* turned_=nullptr;
    unsigned looked_=1;
};

// Opens a chest for the party: what is in it goes into the bag or the purse, and it is marked. What the player is told;
// a chest whose contents do not fit stays closed.
std::string openChest(Game&,const Rules&,const Chest&);
bool chestOpened(const Game&,int mark);
}
