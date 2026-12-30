#pragma once
// Final Fantasy IX: what a battle reads of the module's tables, in the form
// the rules use it. Rows and bits are the game's own (FFSentinel
// docs/games/ff9-psx-tables.md).
#include "../../core/battle.h"
#include <array>
#include <map>

namespace seraph::neutral::ff9 {
// The statuses, bit by bit.
namespace status {
inline constexpr std::uint32_t petrified=1u<<0,venom=1u<<1,virus=1u<<2,silence=1u<<3,darkness=1u<<4,trouble=1u<<5,zombie=1u<<6,
    unmoved=1u<<7, // no status: whom the strongest deeds cannot touch
    dead=1u<<8,few=1u<<9,confused=1u<<10,berserk=1u<<11,stopped=1u<<12,autoLife=1u<<13,trance=1u<<14,defending=1u<<15,
    poison=1u<<16,asleep=1u<<17,regen=1u<<18,haste=1u<<19,slow=1u<<20,floats=1u<<21,shell=1u<<22,protect=1u<<23,heat=1u<<24,freeze=1u<<25,
    vanish=1u<<26,doom=1u<<27,mini=1u<<28,reflect=1u<<29,jumping=1u<<30,petrifying=1u<<31;
inline constexpr std::uint32_t stands=jumping|stopped|dead|petrified, // the gauge stands still
    waits=venom|asleep|freeze,                                         // it fills, and no turn comes
    out=stopped|dead|petrified|venom,                                  // counts as beaten when everybody of a side is so
    dumb=petrified|venom|stopped|freeze;                               // carries out nothing
}
// Support abilities, by their row.
namespace ability {
inline constexpr int accuracy=9,distract=10,longReach=11,mpAttack=12,firstKiller=13,highJump=21,masterThief=22,stealGil=23,healer=24,addStatus=25,gamble=26,chemist=27,
    powerThrow=28,powerUp=29,noReflect=30,reflectTwice=31,noElement=32,concentrate=33,halfMp=34,highTide=35,counter=36,cover=37,protectGirls=38,eyeForEye=39,bodyTemperature=40,alert=41,initiative=42,
    levelUp=43,abilityUp=44,millionaire=45,fleeGil=46,guardianMog=47,insomniac=48,antibody=49,brightEyes=50,loudmouth=51,restoreHp=52,jelly=53,returnMagic=54,absorbMp=55,autoPotion=56,
    locomotion=57,clearHeaded=58,boost=59,odinsSword=60,mug=61,bandit=62;
}
struct Action {
    std::uint32_t aim=0;
    int rule=0,power=0,element=0,rate=0,how=0,statuses=0,mp=0,use=0;
    int stands=-1;                                           // of a monster's: the way its figure stands from then on
    std::string name,help;
    int whom() const {return int(aim&15);}                   // 0 anybody, 1 one of us, 2 one of them, 3 to 5 one or a side, 7 all of us, 8 all of them, 12 everybody, 13 oneself
    bool oneOrAll() const {return whom()>=3&&whom()<=5;}
    bool several() const {return whom()>=6&&whom()<=12;}
    bool oursFirst() const {return (aim>>4&1)!=0;}
    bool fallenToo() const {return (aim>>29&1)!=0;}          // it finds those who have fallen, too
    bool shown(int way) const {return int(aim>>8&0x1FF)==way;}
};
struct Effect {std::uint32_t aim=0,statuses=0;int rule=0,power=0,element=0,rate=0;}; // of an item
struct Weapon {int marks=0,statuses=0,rule=1,power=0,element=0,rate=0;};
struct State {int every=0,lasts=0;std::uint32_t ends=0,prevents=0;};
struct Beast { // a monster
    std::string name;
    std::uint32_t never=0,always=0,atFirst=0;
    int hp=0,mp=0,gil=0,experience=0,marks=0,speed=0,strength=0,magic=0,spirit=0,cancels=0,absorbs=0,half=0,weak=0,level=0,family=0,defence=0,evade=0,magicDefence=0,magicEvade=0,blueMagic=0,card=0,confused=0; // confused: which attack it uses when it no longer knows what it does
    std::array<int,4> leaves{255,255,255,255},stolen{255,255,255,255};
    bool scriptEnds() const {return (marks&1)!=0;}           // it does not fall of itself: its script says when
};
struct Place {int kind=0,marks=0,x=0,y=0,z=0;};
struct Group {int weight=0,many=0,points=0;std::array<Place,4> places{};};
struct Meeting {int ground=-1,marks=0;std::vector<int> kinds;std::size_t firstAttack=0,attacks=0;std::vector<Group> groups;};
struct Kind {std::string name,help;int kind=0,many=0,first=0;}; // a command; kind 0 one action, 1 a list, 2 items, 3 items to throw
struct Set {std::array<int,2> commands{};int changes=255;};     // the two commands of somebody, and which of them Trance changes

struct Book {
    explicit Book(const Tables&);
    std::vector<Action> actions,attacks;
    std::vector<Effect> effects;
    std::vector<Weapon> weapons;
    std::vector<State> states;
    std::vector<std::uint32_t> sets;  // of statuses
    std::vector<Beast> beasts;
    std::vector<Meeting> meetings;
    std::vector<Kind> commands;
    std::vector<int> lists;           // the actions of the commands, one behind the other
    std::vector<Set> own,inTrance;
    std::vector<int> setOf,kindOf;    // by character: their set of commands, the byte that says what kind of person they are
    std::vector<std::string> things;  // names of the items
    std::vector<std::string> thingHelps;
    std::vector<int> looks;           // and the figure each of them has: 1 a dagger, 7 a flute
    std::map<std::pair<int,int>,std::string> lines; // what the scripts say: battle, number
    bool dearEidolons=false;
    struct Values {std::size_t speed=0,strength=0,magic=0,spirit=0,attack=0,defence=0,evade=0,magicDefence=0,magicEvade=0,hp=0,mp=0;} value;
    static constexpr int firstThing=224,nothing=255;
};
}
