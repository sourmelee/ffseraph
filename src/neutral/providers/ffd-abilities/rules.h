#pragma once
// The abilities of Final Fantasy Dimensions as plain functions, equal to the
// original's own (FFOracle docs/formats/ability_job.md 2 and 3,
// job_progression.md 6): the cells an ability is set in (SetMember-,
// AddMember-, ReleaseMemberSlotAbility, IsSetMemberSlotAbility and
// ...ToUpper), the list of what can be set (CreateMemberSelectAbilityList,
// SortMemberSelectAbilityList, MakeList_AbilitySetCheck), which abilities are
// in use (SetMemberPassiveAbility with AddPassiveAbility and
// SetMemberCommandAbility) and what they add to the values
// (SetMemberEquipStatus, its first pass). FFOracle's vectors are the
// program's own answers on made-up tables; tests/neutral_ffd_tests.cpp asks
// these functions the same.
#include <array>
#include <cstdint>
#include <functional>
#include <vector>

namespace seraph::neutral::ffdset {
struct Ability {
    int cost=0,family=0,step=0,command=0,ranks=0,flags=0; // `step`: its place within the family (White Magic Lv3); `ranks`: a bit for each level of spells it opens
    int lifts=0,plain=0,hundredths=0;                     // bits of HP, MP and the five values, and what they gain
    int marks=0,group=0,kind=0;                           // of `marks` bit 1: a weapon in both hands, 2: a weapon in each, 3: Recollect; the two numbers its list is sorted by
    std::uint32_t wears=0,keepsOut=0;                     // kinds of things it lets one wear; statuses never suffered
};
using Abilities=std::vector<Ability>;
enum {fromSpells=1,upgrades=4,hidden=12}; // of an ability's flags: it comes with a spell; it takes the place of one the job has; it is not in the list
enum {bothHands=2,twoWeapons=4,recollects=8};
constexpr int most=128;    // beyond this number an ability cannot be learned
constexpr int firstListed=3;

// The cells: a number, 0 empty; the cells after it that belong to it hold -1, -2 ...
using Cells=std::vector<int>;
constexpr std::size_t mostCells=6;
bool put(Cells&,int count,int at,int ability,const Abilities&);  // whatever lies there goes
bool add(Cells&,int count,int ability,const Abilities&);         // into the first empty cell with room behind it, whatever lies there
void release(Cells&,int count,int at);
bool fits(int count,int at,int ability,const Abilities&);
int above(Cells&,int count,int at,int ability,const Abilities&); // where else it could begin, going up from there; -1 nowhere
bool sound(const Cells&,int count,const Abilities&); // every number there is an ability, behind it lies what belongs to it and nothing else, and none lies over the end of the open ones

std::vector<int> list(const Abilities&,const std::function<bool(int)>& learned,bool commandsOnly=false);
// Orders: 0 by the job that teaches them, 1 by group, 2 by cost and group. `taught`: job for job the abilities it teaches, by level (-1: none at that level).
void sort(std::vector<int>&,int order,const Abilities&,const std::vector<std::vector<int>>& taught);
// Whether an ability, or a stronger one of its family, is among those.
bool covered(int ability,const std::vector<int>& innate,const Cells&,int count,const Abilities&);

// The abilities in use, in the order they are taken up, and the levels of spells they open, by family of spells. `marks`,
// `wears` and `keepsOut` are the bits of all that were taken up, also of one for which a better with the same command
// stayed in its place.
struct Selection {std::vector<int> chosen;std::array<int,20> opens{};int marks=0;std::uint32_t wears=0,keepsOut=0;};
void take(Selection&,int ability,const Abilities&,const std::vector<std::uint32_t>& families,const std::function<bool(int)>& learned);
std::vector<int> commands(const Selection&,const Abilities&);
// The families of spells (bits) that have a command: by the abilities the job brings and those set in the cells, and by any
// other that is learned besides (CreateMemberMenuCommand, its first part).
struct Families {std::uint32_t set=0,learned=0;};
Families families(const std::vector<int>& innate,const Cells&,int count,const Abilities&,const std::vector<std::uint32_t>& ofCommands,const std::function<bool(int)>& learned);
// What those in use add to HP, MP and the five values, each share of the value as it was before any.
std::array<int,7> gains(const std::array<int,7>& values,const std::vector<int>& chosen,const Abilities&);
}
