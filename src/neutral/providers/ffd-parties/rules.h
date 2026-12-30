#pragma once
// The parties and bags of Final Fantasy Dimensions as plain functions, equal
// to the original's own (FFOracle docs/formats/events.md, "Party-table ops"
// and "Party-data ops"): who stands where after a script has sent somebody
// or named a whole line-up (SetPartyMember, PartyMemberAway, the event
// commands 0x17 and 0x18), and what becomes of the three bags when the
// parties come together (MargePartyData with MargeItem and SortItem).
// FFOracle's vectors are the program's own answers on made-up games;
// tests/neutral_ffd_tests.cpp asks these functions the same.
#include <array>
#include <cstdint>
#include <utility>
#include <vector>

namespace seraph::neutral::ffdparty {
struct Member {int hp=0;std::uint32_t states=0;int row=0;}; // row: 0 in front, 1 behind; the original keeps any number
enum : std::uint32_t {stone=0x40,down=0x80};
using Places=std::vector<int>;       // of one party: a character each, -1 nobody
using Members=std::vector<Member>;   // every character

int placeOf(const Places&,int who);  // -1: they are not in it
int firstFree(const Places&);        // -1: there is none
// Somebody to a place, or (-1) nobody. Nothing happens when there is no such
// place, or when they are in the party already.
void stand(Places&,Members&,int place,int who,int row);
// When any of the party is down or petrified, everybody is so no longer, and who had no HP has one.
void standUp(const Places&,Members&);
// The whole party anew: who stands on the first places, each with a row.
void lineUp(Places&,Members&,const std::vector<std::pair<int,int>>&);
struct Coming {
    int who=-1;
    bool comes=true;                 // false: they go
    bool keepsRow=true;int row=0;    // the row they had, or this one
    bool named=false;int place=0;    // that place; else where they stand, or the first free one
    bool insists=false;              // whoever stands on that place goes; else it is the first free one then
};
void join(Places&,Members&,const Coming&);

// A thing as the order of the bag asks for it.
struct Thing {int kind=0,use=0,marks=0,first=0,second=0;};
inline constexpr int neverKept=0x19; // a kind that is not kept in a bag
inline constexpr std::array<int,18> byUse{255,0,1,2,3,4,5,100,100,100,6,7,100,100,100,100,100,8}; // by what a thing is used for: which comes first
std::int64_t rank(int number,const Thing&,const std::array<int,18>& uses,int turned=0); // `turned` 0 to 2: things, weapons or armour first
using Counts=std::vector<int>;       // by the number of a thing
// The numbers of a bag in its order; what is not kept is gone from the counts then.
std::vector<int> arranged(Counts&,const std::vector<Thing>&,const std::array<int,18>& uses=byUse,int turned=0);
int together(int gil,int more,int still);
// What the others have goes to the first, ninety-nine of each at most; the others are empty then.
void merge(std::array<Counts,3>&,const std::vector<Thing>&);
}
