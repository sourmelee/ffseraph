#pragma once
// What items and spells of Final Fantasy Dimensions do outside battle, as
// plain functions equal to the original's own (FFOracle
// docs/formats/field_use.md 2 to 5): UseMagic, which spells and most items go
// through, ItemEffect, IsItemSelect, and whether a character may cast
// (MakeList_Mgc). FFOracle's vectors are the program's own answers on made-up
// tables; tests/neutral_ffd_tests.cpp asks these functions the same.
#include <cstdint>
#include <functional>
#include <optional>
#include <vector>

namespace seraph::neutral::ffduse {
// Bits of what a character carries. `down` is the original's own mark beside no HP.
enum {silenced=8,mini=0x10,toad=0x20,stone=0x40,down=0x80};
struct Body {
    bool here=false;
    int hp=0,mp=0,hpMost=0,mpMost=0;
    std::uint32_t states=0;
    int level=1,intellect=0,mind=0;
};
struct Spell {
    int marks=0,cost=0;                                            // `marks` bit 0: it can be cast from the menu
    int fills=0,way=0,basis=0,formula=0,power=0,factor=0,flags=0;  // fills: 1 HP, 2 MP; way must be 2; basis 2: the target's own HP count
    int special=0;                                                 // 1 all HP, 2 all MP, 3 both; 7 Teleport
    int event=0;                                                   // what it calls on the map, + 1
    int states=0,mask=0;                                           // states: 1 lays the mask on, 2 takes it away
    int targets=0;                                                 // bit 1: one or all, as the player likes
};
enum {fromMenu=1,oneOrAll=2,steady=0x20,teleports=7};
using Dice=std::function<std::uint32_t()>; // the next number of the game, 32 bits of which 31 count

// Casts on one place, or on all of them. The places keep their order, which is that of the dice. True: something happened.
// Nobody pays here.
bool cast(const Spell&,std::vector<Body>& party,std::size_t caster,std::size_t target,bool all,const Dice&);
void pay(Body&,int cost);
// Whether what the character carries, and what is left of their MP, let them cast it from the menu.
bool able(const Spell&,const Body&);
bool muted(const Spell&,std::uint32_t states); // only the first of the two

struct Item {int kind=0,use=0,event=0,spell=0,marks=0,much=0;}; // kind: 0 a thing to use, 1 to 23 (not 15) worn, 25 a key item
enum {inField=1,atSavePoint=8,usedUp=0x10,eventOnly=0x20};      // of its marks
enum {forAll=4,moreHp=7,moreMp=8,uses=9};                       // of its use: below `uses` it is for somebody of the party
bool worn(const Item&);
bool chosen(const Item&,bool savePoint,bool barred); // the Item screen lets it be chosen; what is worn can be, to be looked at
// The two kinds of things that raise the most HP or MP for good: how much there is to add to what was their own `already`;
// nothing: it cannot be used on them.
std::optional<int> raises(const Item&,const Body&,int already);
}
