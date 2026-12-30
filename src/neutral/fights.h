#pragma once
// Fights that wait at a place of a module's maps (docs/MODULES.md, "Battles
// on the maps"): the table `fights` in the columns every module shares
// (FFSentinel docs/modules/format.md). Whoever steps onto one of its squares
// fights. Only an explicitly repeatable, requested fight can return. Nothing in it belongs to one
// game: what comes by chance is the door `encounters`.
//
// The rule in words and its reference are FFSentinel's tools/module_fights.py.
#include "core/game.h"
#include "core/map.h"
#include "people.h"
#include <map>
#include <vector>

namespace seraph::neutral {
struct Waits {
    int row=0,map=0,x=0,y=0,wide=1,high=1; // the row of `fights`, that of `maps`, the squares
    int battle=0;                          // a row of the table of battles
    int mark=0;                            // what a saved game remembers when it is won
    int needs=-1;                          // it waits only once the fight with this mark is won
    When when;                             // the story has it there: `from` and `before` alone
    bool asked=false;                      // it begins only when the player asks, on its square or before it
    bool repeat=false;                     // keep the first win for story gates, allow another challenge
    int figure=-1;                         // who is seen on its first square until it is won: a row of `figures`
    unsigned facing=1;
    std::vector<int> says,after;           // rows of `talk`: before it begins, and when it is won
    bool holds(int px,int py) const {return px>=x&&py>=y&&px<x+wide&&py<y+high;}
};
class Fights {
public:
    Fights()=default;
    // Throws with a sentence when columns or rows are not what the format says. A module without the table has none.
    explicit Fights(const Tables&);
    const std::vector<Waits>& all() const {return all_;}
    // The first of the table that waits on this square now.
    const Waits* at(const Game&,int map,int x,int y,bool asked) const;
    static bool won(const Game&,int mark);
    static void win(Game&,int mark);
    static bool waits(const Game& game,const Waits& w) {return (w.repeat||!won(game,w.mark))&&(w.needs<0||won(game,w.needs))&&w.when.holds(game.story);}
private:
    std::vector<Waits> all_;
};
// Those of one map who are seen: they stand in the way until they are beaten.
class Guards {
public:
    Guards()=default;
    // Reads the figures' sheets; throws by name when one is missing. The fights must outlive it.
    Guards(const std::filesystem::path& folder,const Tables&,const Fights&,int map,const ModuleMap&);
    const Waits* at(const Game&,int x,int y) const; // somebody who still stands there
    std::vector<Shown> shown(const Game&,const ModuleMap&) const;
private:
    std::vector<const Waits*> here_;
    std::map<int,ImagePixels> sheets_;
};
}
