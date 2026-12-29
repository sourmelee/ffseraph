#pragma once
// What a game of a module holds while it is played, as the neutral core
// keeps it: nothing here is one game's (docs/MODULES.md, rule 5). The
// providers of the ruleset say how large each part is and fill it for a new
// game.
#include "character.h"
#include <vector>

namespace seraph::neutral {
// A place of the bag: a number the bag's provider knows, and how many.
struct BagPlace {int number=-1;int count=0;}; // number -1: empty

struct Game {
    // The next throw, 0 to below-1 (xorshift; FFSeraph's own, no game's list of numbers).
    int throwDice(int below){
        if(!chance)chance=1;
        chance^=chance<<13;chance^=chance>>17;chance^=chance<<5;
        return int((chance>>8)%std::uint32_t(below));
    }
    std::vector<Character> characters; // every row of the table `characters`, each as they join
    std::vector<int> party;            // the places of those who fight: a row of `characters`, -1 nobody
    std::vector<BagPlace> bag;         // place for place, in the player's order
    std::vector<Stone> stock;          // stones owned and not worn, place for place
    std::vector<bool> known;           // by character: whether the player has met them; who is not yet known joins with a level of their own
    std::vector<bool> jobs;            // by row of the table of the door `jobs`: those the party can choose from
    bool savePoint=false;              // whether the party stands where the game can be saved
    std::uint32_t chance=1;            // where the throws of this game stand
    int magicOrder=0;                  // the player's choices that change what a character is worth
};
}
