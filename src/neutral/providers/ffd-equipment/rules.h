#pragma once
// What Final Fantasy Dimensions lets a character wear and what it is worth, as
// plain functions, equal to the original's own (FFOracle
// docs/formats/equipment.md 2 to 6): IsEquip, IsPartEquip, IsBothHand, Equip,
// UnEquip, EquipTakeOffAll with its test, MakeSort, SetEquipStrong,
// CalcViewAtc, and SetMemberEquipStatus after its abilities. FFOracle's
// vectors are the program's own answers on made-up tables;
// tests/neutral_ffd_tests.cpp asks these functions the same.
#include <array>
#include <cstdint>
#include <functional>
#include <vector>

namespace seraph::neutral::ffdwear {
constexpr int parts=5,hands=2; // 0 the right hand, 1 the left, 2 head, 3 body, 4 accessory
using Worn=std::array<int,parts>; // numbers of items, 0 nothing
enum {thrown=15,shield=16,firstHead=17,firstBody=20,accessory=23,keepsake=25}; // kinds of items: 1 to 14 weapons, up to 19 for the head, up to 22 for the body; 25 never lies in the bag
enum {takesBoth=1,canTakeBoth=2,oneInEach=4}; // of a weapon's marks: it is for two hands; it can be held in both; it can be one of two
struct Item {
    int kind=0,marks=0;
    std::uint32_t jobs=0;         // bit n+1: only for jobs of class n; 0: whoever may wear its kind
    std::array<int,4> strength{}; // a weapon: attack, accuracy; else defence, evasion, magic defence, magic evasion
    std::array<int,5> lifts{};    // the five values
    int element=0,half=0,none=0,absorbed=0,race=0,status=0; // bits; `element`: a weapon hits with it, what is worn is weak against it
    std::uint32_t always=0;       // statuses it puts on whoever wears it
    int effect=0,much=0;          // one of 32 further effects, 0 none
};
using Items=std::vector<Item>;
struct Wearer {
    std::uint32_t kinds=0;             // bit n-1: may wear kind n
    int jobClass=0;
    bool bothHands=false,twoWeapons=false; // abilities: one weapon in both hands, a weapon in each
    unsigned fixed=0;                  // bit n: part n cannot be changed
    bool leftHanded=false;
};
bool holdsBoth(const Items&,const Wearer&,int item); // held by them it takes both hands
bool open(const Items&,const Wearer&,const Worn&,int part);
bool mayWear(const Items&,const Wearer&,const Worn&,int part,int item,bool inBattle=false);

// The bag as these rules use it. `add` says whether it went in: a thing of which there are 99 does not.
struct Bag {std::function<int(int item)> count;std::function<bool(int item)> add;std::function<void(int item)> take;std::function<std::vector<int>()> items;};
constexpr int mostOfOne=99;
enum class Done {yes,no,bagFull};
Done wear(const Items&,const Wearer&,Worn&,Bag&,int part,int item); // bagFull: the other hand can be empty now
bool takeOff(const Items&,Worn&,Bag&,int part);
bool canTakeAllOff(const Worn&,const Bag&);
bool takeAllOff(const Items&,const Wearer&,Worn&,Bag&); // false: the bag has no room, and nothing has changed

// The orders of a list. For a hand: weapons first by attack, shields first, by kind; else by defence, by magic defence, by kind.
int listOrder(int part,int order);
void sort(std::vector<int>& items,int listOrder,const Items&);
// The strongest of the bag. `again` says what they may wear once all is taken off: what worn things allowed counts no more.
bool strongest(const Items&,const std::function<Wearer(const Worn&)>& again,Worn&,Bag&); // false: as above

struct Totals {
    std::array<int,5> values{};                             // strength, speed, vitality, intellect, mind
    int attack=0,accuracy=0;                                // of both hands
    std::array<int,4> guards{};                             // defence, evasion, magic defence, magic evasion
    struct Hand {int attack=0,accuracy=0,kind=0;bool strikes=false;};
    std::array<Hand,hands> hand{};
    int hitsWith=0,weakTo=0,halves=0,nothingFrom=0,healedBy=0,strongAgainst=0,guardsAgainst=0; // elements; races
    std::uint32_t gives=0,keepsOut=0,always=0;              // statuses
    std::array<int,32> effects{};
};
// `effects` and `keepsOut`: what abilities brought of them before.
Totals totals(const std::array<int,5>& values,int level,const Wearer&,const Worn&,const Items&,std::uint32_t keepsOut=0,const std::array<int,32>& effects={});
int shownAttack(int attack,int strength,int level); // the number the menus show
}
