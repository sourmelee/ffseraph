#pragma once
// Final Fantasy IV, Pixel Remaster: how a blow, a spell, a status, Steal, a
// thrown thing and the moves with a rule of their own are worked out, and
// what a battle brings. Plain rules: numbers in, numbers out, chance through
// a throw. The provider `ff4-pixel-battle` puts them to work when the core
// has its part of a battle (who stands there, the list of events; M5).
#include <array>
#include <cstdint>
#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace seraph::neutral::ff4pixel {
// The game's own throw: a whole number from the first to below the second.
using Throw=std::function<int(int,int)>;
using Numbers=std::vector<int>;
using Pairs=std::vector<std::pair<int,int>>; // element: how somebody stands to it; status: how likely, or what withstands it
enum class Hit {hit=0,critical=1,miss=2};

// The game's numbers of the table `game_constant_int`, asked for by name; the
// provider will read them, and until then whoever calls the rules does.
using Constant=std::function<int(const std::string&)>;
struct BattleConstants {
    std::array<int,3> stealRates{};
    std::array<int,8> dropRates{};
    static BattleConstants of(const Constant&);
};

struct Weapon {bool there=false;int attack=0;Numbers elements,races;Pairs adds;}; // adds: status, chance in a hundred
struct Attacker {
    bool monster=false;
    int attack=0,accuracy=0,critical=0,blows=0,luck=0;
    Numbers statuses,elements,races; // the last two of a monster itself
    std::array<Weapon,2> weapons;    // the right hand, the left
    int shield=-1;                   // defence of what the left hand holds up, -1 nothing
    bool twoHanded=false;            // a weapon for both hands, or a bow
};
struct Struck {
    bool party=false,immune=false;
    int defence=0,dodges=0,evasion=0;
    Numbers statuses,races,withstands;
    Pairs elements;
};
struct Blow {
    bool behind=false,theyBehind=false;     // the row each side stands in
    bool leads=false,theyLead=false;        // a leader on either side
    bool jumps=false;
    bool bangles=false,theirBangles=false;  // what makes gathered strength count three times
    bool reaches=false;                     // rows do not count
    int kind=0,chance=0;                    // the ability's kind; a chance of its own, 0 none
};
struct Outcome {int damage=0;Hit hit=Hit::miss;int landed=0;Numbers statuses;};
Outcome strike(const Attacker&,const Struck&,const Blow&,const Throw&);

struct Caster {bool monster=false;int magic=0,spirit=0,intelligence=0;Numbers statuses,partners;}; // partners: the intelligence of those who cast with them
struct Enchanted {bool party=false,immune=false;int magicEvasion=0,magicDefence=0,guards=0;Numbers statuses;Pairs elements;};
struct SpellRule {
    int base=0,accuracy=0,element=0,kind=0,targets=1,reach=0;
    int fixed=0; // 1 the base stands, 2 the result stands
    bool leads=false,theyLead=false,item=false,worn=false; // cast by a leader, at one; from an item; from something worn
};
// Damage below nought heals.
Outcome cast(const Caster&,const Enchanted&,const SpellRule&,const Throw&);
// Whether a spell lays its status.
bool lays(const Caster&,const Enchanted&,const SpellRule&,const Throw&);
// Whether a monster's blow lays its own; withstands: how the target stands to it (1: not at all).
bool blowLays(int withstands,int magicDefence,int damage,const Throw&);
int thrown(int level,int attack,const Throw&);
struct Theft {int damage=0,place=0;Hit hit=Hit::miss;}; // to the thief; which of the monster's things, from 1, 0 none
Theft steal(const BattleConstants&,int level,int theirLevel,int mostHp,const Throw&);
Outcome kick(int attack,int blows,int defence,const Throw&);
// One status of a group by weight. Withstood: a miss.
Outcome oneOf(const Pairs& group,const Pairs& withstands,const Throw&);
// Which spell two cast together: a row is an ability, the group of statuses
// it is for, and its weight. 0: nothing is begun.
struct Pairing {
    struct Row {int ability=0,group=0,weight=0;};
    bool free=true;
    std::vector<Row> rows;
    std::vector<std::pair<int,Numbers>> needs; // of a group: any of these statuses on the caster
    Pairs costs;                               // ability, MP
    int otherwise=0;
};
struct Partner {bool paired=false;int mp=0;};
int together(const Numbers& statuses,const std::vector<Partner>& party,const Pairing&,const Throw&);

// What the fallen bring.
struct Fallen {int experience=0,gil=0,dropRate=0;std::array<std::pair<int,int>,8> drops{};}; // content, how many
struct Spoils {int experience=0,gil=0,money=0;Pairs things;}; // money: gil that lay among the things
Spoils spoils(const BattleConstants&,const std::vector<Fallen>&,bool noGil,int stolen,const Throw&);
// How much of the experience each who still stands gets.
int shareOf(int experience,int standing);
}
