#pragma once
// The party of a game of a module, as the event machine sees it that this
// program shares with Final Fantasy Dimensions (docs/MODULES.md, "The story
// on the shared event machine").
//
// The machine reads and writes records in memory, laid out as Dimensions
// has them. Here they are a mirror: the game is core/game.h, and the rules
// of the module change it. show() writes the game into the records before
// the machine goes on; take() brings what the machine has written there back
// into the game. What an event asks for that a rule must decide (a thing for
// the bag, another job, a level) comes to the functions below, which ask
// the rules and show the result.
#include "module.h"
#include "rules.h"
#include "story_data.h"
#include "../field_runtime.h"
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace seraph::neutral {
class StoryPeople {
public:
    static constexpr std::size_t places=8; // of a party
    // All must outlive it. `money` is the machine's own record of the purses.
    StoryPeople(const Module&,const Rules&,Game&,FieldMoney& money);
    StoryPeople(const StoryPeople&)=delete;
    StoryPeople& operator=(const StoryPeople&)=delete;

    BattlePersistentState records;               // what the machine reads and writes
    InitialParty sides;                          // who stands where in every party; `active`: the one that is led
    std::shared_ptr<FieldItemInventory> bags;    // as the machine reads them

    // A new game of the story: the parties as a chapter begins with them.
    void begin(const InitialParty&,unsigned bag);
    void show();
    void take();
    std::array<int,places>& line() {return sides.groups.at(sides.active);}
    const std::array<int,places>& line() const {return sides.groups.at(sides.active);}
    MemberStatusImage* member(int who);          // throws when there is none

    // What events ask of the rules.
    void add(int item,int count);                               // to the bag; less than 0: from it
    void equip(bool force,int place,int who,int item);          // item 0: nothing is worn there any more
    void level(int who,int level,bool exactly);                 // or so many more
    void change(int who,int job);
    void unite();                                               // the bags and what is known by them
    void lead(int side);
    void carry(int bag);
    void remember(unsigned flags,int which,int value);
    std::uint32_t gil() const;

    // Whether a record says something else than the module's tables do of how somebody looks on the map: for a saved game.
    struct Look {int who=0,sheet=0,moves=0;};
    std::vector<Look> looks() const;
    void looks(const std::vector<Look>&);
private:
    struct Shown;
    const Module& module_;
    const Rules& rules_;
    Game& game_;
    FieldMoney& money_;
    std::vector<int> values_;      // where the machine reads a value of a character, in the order of `offsets`
    std::vector<int> wornFirst_;   // the bag's number of row 0 of what is worn in each place
    BattlePersistentState last_;   // as they were shown
    InitialParty lastSides_;
    FieldMoney lastMoney_;
    void showOne(std::size_t who);
    void clamp(int who);
};
}
