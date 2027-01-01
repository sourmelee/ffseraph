#pragma once
// Final Fantasy IX: what a deed does to one of those it is aimed at.
//
// The routine 800B44C0 of the battle program with its helpers, 98 rules under
// the numbers the tables give them. Equal case by case, chance included, to
// FFSentinel tools/ff9_rules.py, which runs beside the program itself
// (docs/games/ff9-psx-rules.md). Chance is one byte at a time; where the
// program wants more it takes the same byte twice.
#include "book.h"

namespace seraph::neutral::ff9 {
inline constexpr int placesAll=8,partySize=4,nobody=-1;
constexpr std::uint32_t bit(int place){return 1u<<place;}
constexpr int bitsOf(std::uint32_t v){int n=0;for(;v;v&=v-1)++n;return n;}
constexpr int firstOf(std::uint32_t v){int n=0;for(;n<32&&!(v>>n&1);++n){}return n;}
inline constexpr std::uint32_t partySide=0x0F,beastSide=0xF0;

struct Fighter {
    bool here=false,aimable=false,ours=false; // one of the battle; a deed can be aimed at them
    int who=nobody,number=0;        // a row of `characters` or `monsters`; the number of their record: of us the same, of them which of the four
    int speed=0,strength=0,magic=0,spirit=0,guard=0,evade=0,magicGuard=0,magicEvade=0;
    int none=0,absorbs=0,half=0,weak=0,stronger=0; // elements
    int trance=0,level=0,tempo=10;  // the gauge of Trance; what time adds to everything of theirs in a tick
    std::uint32_t never=0,always=0,now=0; // statuses
    int hp=0,mp=0,hpMost=1,mpMost=1;
    int shown=0,lostHp=0,lostMp=0;  // what the last deed did, as it is shown: 1 HP, 2 they rose, 4 critical, 8 MP, 10h MP rose, 20h missed, 40h dead at once, 80h nothing, 100h trouble
    std::array<std::uint32_t,2> support{};
    Weapon weapon;
    int wand=Book::nothing;         // the item in the hand
    bool stance=false;              // the second of the two ways a figure stands: of us who are poisoned, asleep or nearly beaten; a monster's deeds change it (the third Black Waltz takes wing)
    int body=0;                     // the figure they fight in, by its number
    int row=1,firstRow=1,turned=0;  // 1 in front, 0 behind; the way they look (800h: away from us)
    int family=0,person=0;          // of a monster; of a character: the byte that says what kind of person they are
    bool still=false;               // stands apart while another takes the blow
    std::array<int,4> items{Book::nothing,Book::nothing,Book::nothing,Book::nothing}; // what can be stolen, the rarest last
    int blue=0;                     // the action who eats it learns
    std::array<int,3> ticks{};      // until venom, poison, regeneration work again
    std::array<int,16> last{};      // how long the statuses from the sixteenth on still last
    // The course of the battle.
    int gauge=0;
    bool goes=false,waiting=false,ready=false; // their time runs; an order of theirs is on its way; the player can give one
    bool hidden=false,falling=false,gone=false;
    int join=1;                     // 0 stands outside, 1 inside, 2 goes out, 3 comes in, at the next round

    bool can(int ability) const {return (support[std::size_t(ability>>5)]>>(ability&31)&1)!=0;}
    bool of(int kind) const {return !ours&&(family&kind)!=0;}
    bool has(std::uint32_t bits) const {return ((now|always)&bits)!=0;}
    bool undead() const {return (now&status::zombie)||of(0x10);}
};

// What is being done.
struct Deed {
    Action row;
    int command=0,number=0;
    bool spread=false;              // at a whole side
    bool shortened=false,failed=false; // its long show is left out, and it is weaker; the sword or star has missed
    int thrown=0;                   // by Reflect: 0 not, 1 it has come back, 2 it comes back when this is done
    int reflections=1;              // how often it comes back to the same one
    std::uint32_t at=0;
};
// The program's sheet of a deed on one target.
struct Sheet {
    int power=0,guard=0,evade=0,factor=0,hit=0,marks=0,own=0,their=0,ownHp=0,hp=0,ownMp=0,mp=0;
};
namespace sheet {inline constexpr int missed=1,dodged=2,paysMp=4,absorbed=8,nothing=0x40,leavesFew=0x80,weaponStatuses=0x100;}

class Blows {
public:
    explicit Blows(const Book& book):book_(book){}
    virtual ~Blows()=default;
    Blows(const Blows&)=delete;
    Blows& operator=(const Blows&)=delete;

    std::array<Fighter,placesAll> f{};
    std::vector<int> stock=std::vector<int>(256,0); // the bag, by item
    long long gil=0;
    int frogs=0,thefts=0,dragons=0,combo=10,surge=0;
    std::uint32_t marks=0;          // of the battle: bits 0 and 1 who has surprised whom, from bit 2 on its own (800C972C)
    bool surprised=false;           // the party runs, and shows its back
    Boosts boosts_;                 // player gameplay boosts (original by default)

    void does(int rule,int by,int on,Deed&);           // 800B44C0
    int add(int whom,std::uint32_t status);            // 800BEDBC: 0 it cannot come, 1 it changes nothing, 2 it is there
    int give(int whom,std::uint32_t statuses);         // 800C0ACC: the best answer of several
    int remove(int whom,std::uint32_t status);         // 800BF558: 2 it was there and is gone
    int lift(int whom,std::uint32_t statuses);         // 800C0B6C
    virtual int byte()=0;                              // of chance
    int two(){const int b=byte();return b*257;}        // the same byte twice
    int upto(int n){return two()%n;}
    int percent(){return two()%100;}

protected:
    // What a rule cannot do alone. The battle listens; a test notes it down.
    enum class Told {stone,falls,says,used,gets,loses,row,weak,scan,detect,eaten,leaves,flees,tries,dragon,counter,returns,struck,trance,charges};
    virtual void told(Told,int /*whom*/,int /*number*/){}
    virtual void came(int /*whom*/,std::uint32_t /*status*/){} // a status is there, or gone: what the course of the battle does about it
    virtual void went(int /*whom*/,std::uint32_t /*status*/){}
    virtual bool turnsToStone(int /*whom*/) const {return false;} // it is on its way
    virtual bool comes(int /*whom*/,std::uint32_t /*status*/){return true;} // false: the course of the battle brings it later
    virtual bool stays(int /*whom*/,std::uint32_t /*status*/) const {return false;} // it is there for good now
    virtual void struck(int /*by*/,int /*on*/,const Deed&,const Sheet&,bool /*answered*/){} // the target was hurt, or left with few HP
    virtual void after(int /*by*/,int /*on*/,const Deed&){}    // whatever came of it
    int owned(int item) const {return item>=0&&item<256?stock[std::size_t(item)]:0;}
    int standing(bool ours) const;                     // how many of a side can be aimed at and live
    void fall(int whom);                               // 800B97A0
    void bite(int whom);                               // 800BDD24, 800BDE78: venom and poison
    void dry(int whom);
    void heals(int whom);                              // 800BDDA0
    int every(int which,int spirit) const;             // until venom (0), poison (1), regeneration (2) work again
    int lasting(int status,int spirit) const;

    const Book& book_;
private:
    bool work(int rule,int by,int on,Deed&,Sheet&);    // false: it has applied its results itself
    void apply(int by,int on,Deed&,Sheet&);            // 800B7954
    bool answer(int by,int on,const Deed&);            // 800B065C
    void hurt(int whom,int n);
    void mend(int whom,int n);
    void points(int whom,int n,bool up);

    void bySpell(const Fighter& by,const Fighter& on,const Deed&,Sheet&);
    void bySkill(const Fighter& by,const Fighter& on,const Deed&,Sheet&);
    void byStrength(const Fighter& by,const Fighter& on,const Deed&,Sheet&);
    void byWeapon(const Fighter& by,const Fighter& on,Sheet&,int kind);
    void raging(const Fighter& by,Sheet&) const;
    void gambled(const Fighter& on,Sheet&);
    void sheltered(const Fighter& on,Sheet&) const;
    void places(const Fighter& by,const Fighter& on,Sheet&) const;
    void killers(const Fighter& by,const Fighter& on,Sheet&) const;
    void critical(const Fighter& by,Sheet&);
    void dearer(const Fighter& by,int element,Sheet&) const;
    bool element(int on,int element,Sheet&);
    bool spellElement(int by,int on,const Deed&,Sheet&);
    bool onGround(const Fighter& on,const Deed&,Sheet&) const;
    void thin(const Deed&,Sheet&) const;               // half against several
    void turnedOver(Sheet&) const;
    long long product(Sheet&) const;
    void damage(const Deed&,Sheet&) const;
    void blow(int by,int on,Sheet&);
    void portion(const Fighter& on,const Deed&,Sheet&) const;
    void cure(const Fighter& on,Sheet&) const;
    void swap(const Fighter& on,Sheet&) const;
    static bool miss(Sheet& w,int n=sheet::missed){w.marks|=n;return false;}
    static bool notUnmoved(const Fighter& on,Sheet& w,int n=sheet::missed){return on.now&status::unmoved?miss(w,n):true;}
    static bool lives(const Fighter& on,Sheet& w){return on.now&(status::petrified|status::dead)?miss(w):true;}
    static bool canRise(const Fighter& on,Sheet& w){return on.now&status::petrified||(on.now&(status::dead|status::zombie))==(status::dead|status::zombie)?miss(w):true;}
    bool awake(int on);                                // false: it was frozen, and breaks
    void aimed(const Fighter& on,Sheet&) const;
    void cast(const Fighter& by,const Fighter& on,const Deed&,Sheet&) const;
    bool hits(int by,int on,Sheet&);
    bool lands(Sheet&);
    void bring(int on,const Deed&,Sheet&);
    void maybe(int on,const Deed&);
    void heal(int on,std::uint32_t statuses,Sheet&);
    void kill(int on,const Deed&,Sheet&);
    void spell(int by,int on,const Deed&,Sheet&);
    void trouble(int on){if(f[std::size_t(on)].now&status::trouble)f[std::size_t(on)].shown|=0x100;}
    void pay(int by,const Sheet&);
    void otherRow(int on);
    void robs(int on,const Deed&);
    void steal(int by,int on,Sheet&);
    void eat(int by,int on,const Deed&,Sheet&);
    std::uint32_t set(int row) const {return std::size_t(row)<book_.sets.size()?book_.sets[std::size_t(row)]:0;}
    const Effect& effect(int item) const {return book_.effects.at(std::size_t(item-Book::firstThing));}
};
}
