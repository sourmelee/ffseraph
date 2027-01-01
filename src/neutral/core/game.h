#pragma once
// What a game of a module holds while it is played, as the neutral core
// keeps it: nothing here is one game's (docs/MODULES.md, rule 5). The
// providers of the ruleset say how large each part is and fill it for a new
// game.
#include "character.h"
#include "story.h"
#include "fleet.h"
#include <bitset>
#include <string>
#include <vector>

namespace seraph::neutral {
// A place of the bag: a number the bag's provider knows, and how many.
struct BagPlace {int number=-1;int count=0;}; // number -1: empty

// A being that goes with a character, grows and learns (door `gf`).
using AbilitySet=std::bitset<128>; // rows of the table of abilities
struct Guardian {
    bool here=false;             // the player has it
    std::uint32_t experience=0;
    int hp=0;                    // now
    AbilitySet knows;
    std::vector<int> points;     // by the places of its list: gathered for what is learned there
    int learning=-1;             // the ability the next points go to, -1 none
    std::uint32_t forgotten=0;   // a bit for each place of its list that is not offered again
};

// A bag that waits while another is carried, with what goes with it (door `parties`).
struct Pack {
    std::vector<BagPlace> bag;
    std::uint32_t gil=0;
    Known together;              // what everybody knows who carries it
};

struct Boosts {
    int expRate=1,apRate=1,gilRate=1;     // 0 to 100; 1 = original
    int encounters=0;                      // 0 normal, 1 half, 2 off
    bool noDamage=false,freeMagic=false,fullGauge=false,oneHit=false;
    bool healAfter=false,saveAnywhere=false,reserveShare=false;
    bool original() const {
        return expRate==1&&apRate==1&&gilRate==1&&encounters==0&&
            !noDamage&&!freeMagic&&!fullGauge&&!oneHit&&
            !healAfter&&!saveAnywhere&&!reserveShare;
    }
    friend bool operator==(const Boosts& a,const Boosts& b){
        return a.expRate==b.expRate&&a.apRate==b.apRate&&a.gilRate==b.gilRate&&a.encounters==b.encounters&&
            a.noDamage==b.noDamage&&a.freeMagic==b.freeMagic&&a.fullGauge==b.fullGauge&&a.oneHit==b.oneHit&&
            a.healAfter==b.healAfter&&a.saveAnywhere==b.saveAnywhere&&a.reserveShare==b.reserveShare;
    }
    friend bool operator!=(const Boosts& a,const Boosts& b){return !(a==b);}
};

struct Game {
    // The next throw, 0 to below-1 (xorshift; FFSeraph's own, no game's list of numbers).
    int throwDice(int below){
        if(!chance)chance=1;
        chance^=chance<<13;chance^=chance>>17;chance^=chance<<5;
        return int((chance>>8)%std::uint32_t(below));
    }
    std::vector<Character> characters; // every row of the table `characters`, each as they join
    std::vector<int> party;            // the places of those who fight: a row of `characters`, -1 nobody; with the door `parties` those of who goes along stand behind them (Rules::fighting)
    std::vector<BagPlace> bag;         // place for place, in the player's order
    std::vector<Stone> stock;          // stones owned and not worn, place for place
    std::uint32_t gil=0;
    // Of a game with several parties and bags (door `parties`; core/parties.h): those that wait, under their numbers. Where the
    // party that is led and the bag that is carried belong nothing lies: theirs are `party`, `bag`, `gil` and `together`.
    std::vector<std::vector<int>> parties;
    std::vector<Pack> packs;
    int led=0,carried=0;
    Known together;
    std::vector<int> opened;           // the marks of the chests that are opened, in their order (people.h)
    std::vector<Guardian> guardians;   // every row of the table the door `gf` names
    std::vector<bool> known;           // by character: whether the player has met them; who is not yet known joins with a level of their own
    std::vector<bool> jobs;            // by row of the table of the door `jobs`: those the party can choose from
    std::vector<int> cards;            // by row of the table of cards (door `refining`): how many of each the player has
    std::vector<bool> designs;         // by row of what the door `remodel` makes: whether the player knows how
    std::vector<bool> visited;         // by shop (door `shops`): whether the party has been there
    std::vector<int> road;             // what the rule of the door `encounters` keeps between two squares: whole numbers only it understands
    Fleet fleet;                       // what one rides, sails and flies, and where it waits (vehicles.h)
    std::vector<int> fought;           // the marks of the fights that waited at a place and are won, in their order (fights.h)
    Story story;                       // how far it has come (scenes.h)
    bool peace=false;                  // a cheat: no battle comes on the way
    bool savePoint=false;              // whether the party stands where the game can be saved
    std::uint32_t chance=1;            // where the throws of this game stand
    int magicOrder=0;                  // the player's choices that change what a character is worth
    std::vector<std::uint8_t> shared;  // bytes the scripts of battles and maps leave each other
    std::uint32_t fled=0;              // battles run from
    std::vector<std::string> names;    // by character: what the player calls them; empty, or not there: as the table has it
    std::vector<std::uint8_t> tale;    // what a story that runs on the shared event machine keeps besides, in a form only it reads (story_field.h)
    std::uint32_t seconds=0;           // played, as a battle that asks for it is told; what counts them is who runs the game
    std::string called(std::size_t who) const {return who<names.size()?names[who]:std::string();}
    Boosts boosts;                     // player gameplay boosts (not saved; marks `assisted` when active)
    bool assisted=false;               // saved in ASST chunk once any boost or gift was used
    bool encounterSkip=false;          // transient parity toggle for Half encounter rate
};
}
