#pragma once
// The module's tables as a battle of Final Fantasy VII reads them.
#include "../../core/battle.h"
#include <array>
#include <map>
#include <string>
#include <vector>

namespace seraph::neutral::ff7 {
inline constexpr int none8=255,none16=0xFFFF;
// The statuses, as bits.
namespace status {
inline constexpr std::uint32_t dead=1u<<0,nearDeath=1u<<1,asleep=1u<<2,poisoned=1u<<3,sad=1u<<4,furious=1u<<5,confused=1u<<6,silent=1u<<7,
    hasted=1u<<8,slowed=1u<<9,stopped=1u<<10,frog=1u<<11,small=1u<<12,numbing=1u<<13,petrified=1u<<14,regenerating=1u<<15,
    barrier=1u<<16,magicBarrier=1u<<17,mirrored=1u<<18,dual=1u<<19,shielded=1u<<20,sentenced=1u<<21,manipulated=1u<<22,berserk=1u<<23,
    peerless=1u<<24,paralysed=1u<<25,blind=1u<<26,drained=1u<<27,deathForce=1u<<28,resisting=1u<<29,lucky=1u<<30,imprisoned=1u<<31;
}
// A spell, a thing, a break of a limit or an attack of a monster.
struct Deal {
    std::string name,help;
    int hit=none8,mp=0,targets=none8,rule=0,power=0,change=none8,extra=none8,extraValue=none8,show=none8;
    std::uint32_t statuses=~0u,elements=0;
    std::uint32_t special=0xFFFF; // a bit that is clear holds
    bool hasElements=false;
};
struct Weapon {std::string name,help;int targets=0,rule=0,attack=0,critical=0,hit=0,element=0;std::uint32_t special=0xFFFF;};
struct Beast {
    std::string name;
    int level=0,dexterity=0,luck=0,evade=0,strength=0,defence=0,magic=0,magicDefence=0,mp=0,points=0,morphs=none16,backDamage=16;
    std::array<int,8> elements{},answers{};
    std::array<int,16> attacks{};
    std::array<int,4> chances{},items{};
    std::array<int,3> manipulated{};
    std::uint32_t hp=0,experience=0,gil=0,allowed=0;
    int silence=1; // bit 0 clear: silenced, it does nothing but its first attack for who manipulates it
};
struct Meeting {
    int next=none16,escapes=0,flags=0,kind=0,stage=-1;
    struct Place {int monster=0,x=0,y=0,z=0,row=0,cover=0;std::uint32_t flags=0;};
    std::vector<Place> places;
};
// Where the values a battle reads stand among those of the ruleset.
struct Places7 {std::size_t strength=0,dexterity=0,luck=0,attack=0,defence=0,magicAttack=0,magicDefence=0,hp=0,mp=0,cover=0,experience=0;};
struct Book {
    explicit Book(const Tables&);
    Places7 value;
    std::vector<Deal> attacks,things,breaks;
    std::map<int,Deal> own; // of monsters, by number
    std::vector<Weapon> weapons;
    std::vector<std::array<int,2>> armour; // evade, magic evade
    std::vector<int> accessories;          // what one does besides (255 nothing)
    std::vector<Beast> beasts;
    std::vector<Meeting> meetings;
    std::vector<int> aims;                 // of the commands
    std::vector<std::string> commands,commandHelp;
    std::vector<std::uint8_t> chances;     // the 256 numbers every throw is one of
    std::vector<std::vector<int>> stoneSteps; // by Materia: the AP of its levels, in hundreds
    std::map<std::string,std::vector<int>,std::less<>> forbidden; // by table of the bag: `not_allowed`
    std::vector<int> stoneKinds;
};
}
