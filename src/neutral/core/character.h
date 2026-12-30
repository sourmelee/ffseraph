#pragma once
// A character of a game module as the neutral core keeps it: nothing here is
// one game's. Which values there are, where equipment is worn and what a
// socket holds, the providers of the ruleset say (docs/MODULES.md, rule 5).
#include <cstdint>
#include <vector>

namespace seraph::neutral {
// What sits in a socket: a row of the table its provider reads (a Materia),
// and the points it has gathered. kind -1: nothing.
struct Stone {int kind=-1;std::uint32_t points=0;};
// Spells held by number (door `stocks`): a row of the table its provider
// names, and how many. spell -1: an empty place.
struct HeldSpell {int spell=-1;int count=0;};

// What a character has of one job (door `jobs`): how far they have mastered
// it, how far they may, and the points gathered toward the next level.
struct JobState {int level=0,most=0,points=0;};

// Breaks a gauge releases, for a game that has them (door `limit`).
struct Limits {
    int level=1,gauge=0;       // the level chosen, how full the gauge is
    std::uint32_t known=0;     // a bit for each place, level after level
    int beaten=0;              // enemies beaten by the character
    std::vector<int> used;     // by level: how often its first break was used
};

// What is learned for good, by the rows of the tables the door `jobs` names.
struct Known {std::vector<bool> abilities,spells;};

struct Character {
    int row=0;                 // of the table `characters`
    int level=1;
    std::uint32_t experience=0;
    std::vector<int> own;      // by the ruleset's values: what the character has of each by itself
    std::vector<int> added;    // by the ruleset's values: what items have added for good
    int hp=0,mp=0;             // now
    int mood=0;                // bits a provider gives a meaning: what a character carries from battle to battle (fury)
    std::vector<int> worn;     // by the places of equipment: a row of the place's table, -1 nothing
    std::vector<Stone> stones; // by socket
    int job=-1;                  // a row of the table of the door `jobs`, -1 none
    std::vector<JobState> jobs;  // by job, for those a character can have levels of
    int jobPoints=0;             // to spend on how far a job can be mastered
    std::vector<bool> abilities,spells; // learned for good, by the rows of the tables that door names
    Known together;                     // what everybody knows who carries the bag in use (door `parties`); core/parties.h writes it here
    std::vector<int> cells;               // the places abilities are set in, as the provider of the door `cells` writes them
    std::vector<HeldSpell> heldSpells;    // by number, place for place (door `stocks`)
    std::vector<int> junctions;           // by the places of the door `junction`: the spell that stands there, -1 none
    std::vector<int> setCommands,setAbilities; // what the player has set (door `junction`): rows of its table, -1 nothing
    std::uint32_t guardians=0;            // a bit for each guardian that goes with the character (door `gf`)
    std::vector<int> bonds;               // by guardian: how the two stand to each other, a number its provider gives a meaning
    Limits limits;
    std::vector<int> learned;  // by the places of what the character can learn (door `abilities`): the points gathered
    std::vector<bool> chosen;  // by the same places: whether the ability is set
    bool back=false;             // stands in the back row, for a game that has rows
};
}
