#pragma once
// A battle of Final Fantasy VII while it is fought.
//
// Ten places: 0 to 2 the party's, 3 nobody's (the battle itself, for its
// scripts), 4 to 9 the monsters'. What goes on there: gauges fill; whose
// gauge is full gives an order or lets a script give one; orders wait in
// seven rows, the last blow of the fallen before counters before the rest;
// one after the other they are carried out, and after each the statuses that
// came or went do what they do. fight.cpp has the course of it, deed.cpp how
// an order is carried out, blow.cpp what it does to one of those it hits.
#include "book.h"

namespace seraph::neutral::ff7 {
inline constexpr int placesAll=10,partySize=3,firstBeast=4,nobody=-1;
inline constexpr std::uint32_t partySide=0xF,beastSide=0x3F0;
constexpr std::uint32_t bit(int place){return 1u<<place;}

// What is known of somebody besides their statuses.
namespace mark {
inline constexpr std::uint32_t second=1u<<1,  // of two groups that stand apart
    there=1u<<3,byItself=1u<<4,               // a script or a status gives the orders
    defending=1u<<5,backRow=1u<<6,turned=1u<<7,
    noBlow=1u<<8,noMagic=1u<<9,free=1u<<10,   // blows, magic do nothing to them; their magic costs nothing
    behindOther=1u<<11,undying=1u<<12,        // stands behind another; cannot be killed by a status
    fallen=1u<<13,untouched=1u<<14;           // has done what is done on falling; nothing hits
}
// The slots of what wears off, each with its status (clock of `wear`).
enum Wear {stop,paralysis,sentence,numbness,barrierGone,magicBarrierGone,poison,sleep,regeneration,drain,shield,peerlessness,wearing=16};

struct Fighter {
    int who=nobody;           // a character's or a monster's row, -1: nobody stands there
    std::uint32_t statuses=0,before=0,marks=0,keepsOut=0;
    std::uint32_t lastOrder=0,lastBy=0,lastBlow=0,lastMagic=0; // masks: whom they aimed at last, who acted on them, struck them, used magic on them
    int level=0,strength=0,magic=0,evade=0,magicEvade=0,dexterity=0,luck=0,defence=0,magicDefence=0;
    int backDamage=16,answer=3,row=0,figure=255,idle=0,hurt=0,size=16;
    long long hp=0,hpMost=0;
    int mp=0,mpMost=0;
    int hpBound=9999,mpBound=999;
    int shownHp=0,shownMp=0;  // as they were when the last order ended
    std::uint32_t experience=0,gil=0;
    std::uint32_t nothingFrom=0,takesIn=0; // elements a script has made harmless, or healing
    // --- the clock
    int pace=0,step=0,beat=0,gauge=0,drift=0;
    std::array<std::uint8_t,wearing> wear{};
    long long driftLeft=0;int paceLeft=0,beatLeft=0;    // what has gone by and has not been counted yet
    long long paceGone=0,beatGone=0;
    bool swift=false;         // a full limit gauge: the turn gauge goes four times as fast
    // --- what is remembered
    std::array<int,8> lifted{}; // hundredths on strength, magic, defence, magic defence, evade, dexterity
    int mirror=0,besides=255,orders=0,letter=-1,uses=0;
    int standsFor=0;          // who has taken their place, -1 nobody; where nobody ever stood it is the first: the game's own way of aiming at such a place
    bool robbed=false,counters=false,changed=false,emptied=false,counted=false,sevens=false,longArm=false;
    std::uint32_t hidden=0;   // of gil taken from the party
    int taken=-1;             // and a thing
    long long hpDrained=0;int mpDrained=0;
};
// One of the party: what only a character has.
struct Member {
    Worth worth;
    Weapon weapon;
    int limitUses=0,beaten=0,controls=0;
    bool broke=false,noLimit=false; // has just used a break; the gauge fills no more
    int gaugeShown=0,bar=0;         // of the limit: as the last order left it, and as far as its bar has come
    std::uint32_t weaponGives=0,weaponElements=0;
    long long hpBorn=0;int mpBorn=0; // the most of HP and MP as they came
    std::uint32_t kills=0;
    std::vector<Stone> stones;
    std::array<int,16> menuAll{};
    int skillStone=-1;        // the stone that learns the skills of enemies
    std::uint32_t learned=0,knew=0; // enemy skills: now, and as the battle began
    std::array<int,2> echo{-1,-1};
};
// An order that waits. `row`: 0 the last deed of who falls, 1 counters and
// what is due at once, 2 those of a script, 3 what a status does, 5 limits,
// 6 the rest.
struct Waiting {int row=0,who=0,command=0,what=none16;std::uint32_t at=0;bool again=false;std::array<std::uint8_t,7> dealt{};bool wheels=false;}; // wheels: `dealt` says where they stopped; they stand there until they are turned again

// An order while it is carried out.
struct Deed {
    int row=0,who=0,level=0,beast=-1,command=0,as=0,what=none16,entry=-1,attack=0,named=0;
    std::uint32_t at=0,first=0,kept=0;
    bool idle=false,fated=false; // nothing comes of it; it is a sentence that is carried out
    int message=-1,costs=0;
    std::string list;     // of spells, when it was chosen in one
    int show=none8;       // how it is shown: none8, as a plain blow
    int hit=0,rule=0,high=0,low=0,power=0,powerFirst=0,value=0,targets=none8;
    std::uint32_t elements=0,special=~0u,statuses=0; // statuses: of who acts, as the deed began
    std::uint32_t gives=0,heals=0,turns=0;
    int chance=none8,extra=-1,extraValue=0;
    // What it carries besides, from its command, from a stone beside it, from what it is.
    bool silent=false,steals=false,anyReach=false,morphs=false,several=false,spreadThin=false; // spreadThin: aimed at more than it is made for
    bool drainsHp=false,drainsMp=false,cutsAfter=false,again=false,throughRows=false,fallenToo=false,oneSide=false,noneFallen=false,saysMiss=false,reels=false;
    int dearer=0,four=0,times=0,timesFirst=0,rounds=1,aimed=0,wave=0,thrown=0,fourUp=0,support=0;
    int struckNow=0; // how many this wave has struck
    std::uint32_t hitThem=0,felled=0,struck=0;
    std::array<int,8> queue{none8,none8,none8,none8,none8,none8,none8,none8}; // attacks that follow in the same order
    bool force(std::uint32_t which) const {return !(special&which);} // a bit of `special` that is clear holds
};
// Bits of `special`.
namespace special {
inline constexpr std::uint32_t onMp=1,blow=4,drains=16,drainsBoth=32,ignoresAnswers=128,alsoFallen=256,mirrored=512,ignoresDefence=1024,noCover=2048,critical=8192;
}
// What it does to one of those it hits.
struct Hit {
    int whom=0,defence=0,level=0,chance=0;
    long long damage=0,shown=-1; // shown: the damage; -1 a miss, -2 death, -3 all is healed
    std::uint32_t before=0,out=0,gives=0,heals=0,turns=0,all=0;
    bool missed=false,silent=false,steal=false,covered=false,walled=false,saysMiss=false,unchanged=false;
    bool healing=false,critical=false,onMp=false,fromBehind=false,turnsRound=false;
    int answers=0;
    long long hpWas=0;int mpWas=0;
};
// A bit of what somebody answers to elements and statuses.
namespace answer {inline constexpr int dies=1,surely=2,twice=4,half=16,nothing=32,takesIn=64,wholly=128;}

// How the two sides stand, by the kind a battle names (BATINI.X 801B0044): 0 face to face, 1 from behind them, 2 from behind us, 3 around them or at their side, 4 between them, 5 the arena.
inline int rowsOf(int kind){constexpr std::array<int,9> how{0,1,2,3,4,3,3,3,5};return how[std::size_t(kind<0?0:kind>8?8:kind)];}

class Dice { // the game's own: eight places in a row of 256 numbers, one after the other
public:
    Dice(const std::vector<std::uint8_t>& numbers,std::uint32_t chance):numbers_(&numbers){for(auto& p:places_){chance=chance*1664525u+1013904223u;p=std::uint8_t(chance>>24);}}
    std::array<int,10> where() const {std::array<int,10> out{};for(std::size_t i=0;i<8;++i)out[i]=places_[i];out[8]=int(which_);out[9]=count_&7;return out;}
    int next(){return (*numbers_)[places_[which_]++];}
    void turn(){which_=(which_+1)&7;}
    int below(int n){return next()*n>>8&255;}
    int wide(){const int low=next();if(count_++&7)turn();return low|next()<<8;}
    int hundredth(){return wide()*99/0xFFFF+1;} // 1 to 100
    std::uint32_t oneOf(std::uint32_t mask);     // the bit at a share of the way
    std::uint32_t oneByRest(std::uint32_t mask); // the bit at what is left over
private:
    const std::vector<std::uint8_t>* numbers_;
    std::array<std::uint8_t,8> places_{};
    std::size_t which_=0;
    int count_=0;
};
int bitsOf(std::uint32_t);

struct Doors7 {
    const TimeDoor* time=nullptr;
    const MindsDoor* minds=nullptr;
    const LimitDoor* limit=nullptr;
    const BagDoor* bag=nullptr;
    const LevelsDoor* levels=nullptr;
    const StonesDoor* stones=nullptr;
    const AbilitiesDoor* abilities=nullptr;
    const JobsDoor* jobs=nullptr;
};

class Fight final:public Battle,public MindScene {
public:
    Fight(const Book&,const Doors7&,const Game&,const std::vector<Worth>&,std::size_t battle,std::uint32_t chance,int speed,bool surprise=false); // surprise: the party has the first strike where the battle lets it

    std::size_t places() const override {return placesAll;}
    int ground() const override {return meeting_.stage;}
    Standing at(std::size_t) const override;
    void tick(bool away) override;
    bool act() override;
    std::vector<Happening> take() override {auto out=std::move(news_);news_.clear();return out;}
    const std::vector<int>& ready() const override {return ready_;}
    const Abilities& abilities(std::size_t place) const override;
    std::vector<Command> besides(std::size_t place) const override;
    bool can(std::size_t place,const Command&) const override;
    std::string called(std::size_t place,const Order&) const override;
    std::string help(std::size_t place,const Command&) const override;
    std::vector<Choice> choices(std::size_t place,const Order&) const override;
    bool twice(std::size_t place,const Order&) const override;
    long long sum(std::size_t place,const Order&) const override;
    std::vector<Wheel> wheels(std::size_t place,const Order&) const override;
    int targetsOf(std::size_t place,const Order&) const; // the game's own bits
    Aims aims(std::size_t place,const Order&) const override;
    bool order(const Order&) override;
    End end() const override {return end_;}
    int next() const override;
    Spoils settle(Game&) override;

    // act() in its two halves: an order is carried out; what comes of it. Between them the game's clock goes on,
    // and there FFSentinel's bench stops the game's own program to compare (tests/neutral_battle_trace.cpp).
    bool takes();              // true: no order waited
    void finishes(bool idle);
    void catchUp();            // what waits for the clock
    std::vector<BagPlace> bag() const {return bag_;}
    void holdOther(int v){heldOther_=v;} // the throws the game takes from elsewhere stand still
    struct State {             // as the bench writes it
        std::array<std::vector<long long>,placesAll> fighters;
        std::vector<std::array<long long,5>> waiting; // row by row
        std::vector<long long> rest;
    };
    State state() const;
private:
    std::string deedName() const; // ask.cpp: of what is carried out, empty for a plain blow
    // --- fight.cpp
    void carryOut(const Waiting&);
    void put(const Waiting&);
    void settleStatuses();
    void count();              // whom one can aim at now
    std::string textOf(const std::vector<std::uint8_t>&) const;
    void standsThere();        // tells who came and who went
    void stand(const Game&,const std::vector<Worth>&);
    void meet(std::size_t battle);
    void begin();
    void quicken(int place);   // the pace of their clock, after a status came or went
    void wearOff();            // what has gone by since the last order
    void due(int place,int slot);
    void came(int place,int status);
    void went(int place,int status);
    void falls(int place);
    void drifts(int place);
    void rises(int place);
    void resume(int place);    // they can act again
    void afterwards(int what,int place);
    void given(const Waiting& w){hand_.push_back(w);} // goes to those that wait at the end of the picture
    void handOver();
    void leaves(int place);
    int leader(int place) const;
    int puppet(std::size_t place) const; // whom one of the party leads, when it is their turn that comes; nobody: none
    void emptyGauge(int place);
    void noGauge(int place);   // of the limit
    void dropOrders(int place,int fromRow);
    void script(int place,int event,int row);
    void battleScripts();
    void beaten(int by,int place,bool late);
    void react(int place,int moment);
    bool takeOrder(int rows);
    void full(int place);
    std::int64_t lift(int place,std::int64_t value,int which) const {return value+value*f_[std::size_t(place)].lifted[std::size_t(which)]/100;}
    void lifts(int place,int by,std::uint32_t which);
    void tell(Happening h){news_.push_back(std::move(h));}
    bool ours(int place) const {return place<4;}
    std::uint32_t sideOf(int place) const {return ours(place)?partySide:beastSide;}
    const Beast& beast(int place) const {return book_.beasts[std::size_t(f_[std::size_t(place)].who)];}
    bool give(int thing);      // into the bag of this battle; false: no room
    bool spend(int thing);
    int throwAway();
    int dealt(const Order&,std::size_t wheel);
    int otherThrow(int below); // the game takes these from elsewhere than the row of chances
    const Deal* deal(int attack) const;

    // --- spoils.cpp
    long long whole(bool magic) const; // HP or MP of those who have become one

    // --- deed.cpp
    void menuEntry();
    void aim();
    void reach();
    void load();
    void loadThing();
    void loadWeapon();
    void change(int how,std::uint32_t statuses); // which statuses it gives, heals or turns, and how likely
    void extraOf(int extra,int value);
    bool pays();
    void perform();
    void wave(int from,std::uint32_t whom);
    void coins();
    void mime();
    void sense();
    void support(int bits);
    void refused(const char* why);
    void message(int what);    // something a script has said
    void luckySevens();
    int reactionOf(int kind,int number,int& command,int& what);

    // --- blow.cpp
    void strengthOf();         // the rule of the damage in its parts, and what it starts from
    void strike(int from,int first);
    int covers(int whom);
    void look(int whom);       // the target's part of the deed, set up
    bool statusHolds();
    bool sealed(int whom) const;   // a script has made this kind of deed harmless
    bool untouched(int whom) const;
    std::uint32_t immune(int whom,bool notAThing,bool healsDeath) const;
    std::array<std::uint32_t,16> answersOf(int whom,std::uint32_t elements,std::uint32_t statuses,bool notAThing,bool healsDeath) const;
    int answerTo(int whom);    // the bits of what the target answers to this deed
    void answered();           // what the answer does before and after the reckoning
    void answeredThen();
    void blowHits();
    void magicHits();
    void criticals();
    void manipulates();
    void positions();
    int nimble(int place) const;
    void reckon();
    void damageOf(int low);
    void blowDamage();
    long long spread(long long,bool all) const;
    long long behindWalls(long long);
    long long byChance(long long);
    long long saddened(long long v) const {return h_.before&status::sad?v-v*3/10:v;}
    void newStatuses();
    void deduct();
    void show();
    void steal();
    int spoilOf(const Beast&,int kind,bool any,int share);
    void drains(int from,int whom,long long much,int which);
    void drink(int place,bool magic);
    void clear(){h_.gives=h_.heals=h_.turns=h_.all=0;h_.answers=0;h_.damage=0;}
    void extra(int moment);
    void follow(int attack){for(auto& q:d_.queue)if(q==none8){q=attack;return;}}
    void slots();
    void reels();
    void dicesDamage();
    void transform();
    void beastForm();
    void robbed();             // of a thing of the bag
    void morph();
    void learn();

    // MindScene
    std::int64_t read(int who,int place,int width) const override;
    void write(int who,int place,int width,std::int64_t) override;
    int dice() override {return dice_.next();}
    int wide() override {return dice_.wide();}
    void order(int who,int command,int what) override;
    int costs(int attack) const override;
    void say(int who,const std::vector<std::uint8_t>&,const std::vector<std::int64_t>&) override;
    void stands(int newcomer,int old) override;
    void answers(std::uint32_t who,std::uint32_t elements) override;
    void shared(bool store,int place) override;
    void figure(int,int) override {}
    void words(int who);       // the battle's words as a script finds them
    void wordsThatLive();
    void heard();              // and what it has changed there
    std::array<std::uint8_t,0x68> picture(int place) const; // a fighter as the scripts see it
    void changed(int place,const std::array<std::uint8_t,0x68>& before,const std::array<std::uint8_t,0x68>& now);

    const Book& book_;
    Doors7 doors_;
    Boosts boosts_;
    std::uint32_t untouchable_=0,taken_=0; // masks: who is gone for good, who leaves without falling
    std::array<Fighter,placesAll> f_{};
    std::array<Member,partySize> party_{};
    std::array<int,partySize> seat_{};          // of the game's party, by place here
    Dice dice_;
    Meeting meeting_;
    int battle_=0,clock_=0,middle_=1,sharedByte_=0,scriptRow_=0;
    std::uint32_t told_=0,present_=0,aimable_=0,thereNow_=0,deadNow_=0,front_=0,actors_=0,petrified_=0;
    std::uint32_t chosen_=0;                    // of a script
    std::array<std::uint32_t,3> sides_{};       // the groups as they stand: two sides, or one between two
    std::uint32_t transformed_=0;
    std::array<Character,partySize> people_{};  // for the rules of the limits: gauge, level, what has been used
    std::uint32_t done_=0;                      // of what a change of statuses does, what has been done already
    std::vector<std::pair<int,int>> overdue_;
    struct Later {enum {acted,stopped,led,byItself,freed,readies,pocket};int what,place;};
    std::vector<Waiting> hand_;
    std::vector<int> pocket_,arrives_;
    std::uint32_t leaving_=0;
    std::vector<Later> later_;                  // for when the clock goes on
    long long pictures_=0;
    mutable std::array<Abilities,partySize> shown_{};
    int imprisonKind_=0,form_=0,flags_=0;
    int fled_=0;long long played_=0;            // of the whole game: battles run from, seconds played
    std::array<std::uint8_t,64> words_{};       // of the battle, for its scripts, as the game keeps them
    std::array<std::array<std::uint8_t,128>,placesAll> own_{}; // each script's own
    std::array<std::array<std::uint8_t,0x68>,placesAll> rest_{}; // what scripts have written of a fighter that no rule here reads
    std::vector<std::string> texts_;            // what the scripts have said
    std::vector<std::uint8_t> shared_;          // bytes that outlive the battle
    std::vector<Waiting> orders_;
    bool queued_=false;                         // one came since the last was taken
    std::array<Waiting,placesAll> held_{};      // an order that waits until its owner can move
    std::array<bool,placesAll> isHeld_{};
    std::vector<int> ready_;
    std::uint32_t still_=0,byThemselves_=0,given_=0,full_=0;
    int acting_=nobody,ended_=0,lastEvents_=0;
    std::array<long long,2> timeGone_{};int timeSide_=0;
    int awayPictures_=0,awayHeld_=0;long long awayClock_=0;
    int escapes_=0,escapesSeen_=0,sevensLeft_=64;
    std::vector<BagPlace> bag_;
    std::vector<std::pair<int,int>> promised_;  // who, which thing: chosen and not used yet
    std::uint32_t gil_=0;
    int lastCommand_=0,lastWhat_=0;
    int heldOther_=-1;
    std::uint32_t otherChance_=1;               // throws the game takes from elsewhere
    std::array<std::uint8_t,7> dealt_{};        // where the wheels stand
    struct Echo {int who=nobody,order=0,command=0,what=0;std::uint32_t at=0;int support=0;};
    std::array<Echo,2> echoes_{};               // what was done last, for a Mime: two when two were done in one
    int mimed_=0;
    std::uint32_t passed_=0,lastSpecial_=0,lastElements_=0;int lastAttack_=0;
    Deed d_;
    Hit h_;
    std::array<std::uint32_t,placesAll> waves_{};
    std::array<int,placesAll> mirrors_{};
    std::uint32_t mirroredNow_=0;
    bool bounced_=false;
    std::vector<Happening> news_;
    End end_=End::no;
    bool settled_=false;
};
}
