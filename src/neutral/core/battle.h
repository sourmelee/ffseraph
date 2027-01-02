#pragma once
// A battle as the neutral core knows it (docs/MODULES.md, rule 5): who stands
// there, what they are told to do, what happens, and how it ends. Whose turn
// it is, how a blow is worked out and what a monster does of itself are the
// providers' (doors `time`, `actions`, `minds`). A battle has no window: a
// screen lets its clock run, shows what happens and hands in the orders.
#include "provider.h"
#include <array>
#include <memory>

namespace seraph::neutral {
// What somebody shall do. Places of a battle are counted from 0: the party's
// first, then those on the other side.
struct Order {
    int who=-1;
    int command=0;      // a number of the table that names the commands
    int what=-1;        // which spell, item or limit break; -1 none
    std::uint32_t at=0; // a bit for each place it is aimed at; 0: whom the rules choose
    int second=-1;             // for a command that does two things in one turn: what the other one is, -1 none,
    std::uint32_t secondAt=0;  // and whom it is aimed at
    std::vector<int> stops{}; // where wheels the player stopped stand, for a command that has them; empty: the rules throw them; a first one below 0: they are left as they stand
};
// One who stands in a battle, as a screen shows them.
struct Standing {
    bool there=false,foe=false,down=false;
    int character=-1,monster=-1; // a row of the table `characters` or `monsters`
    std::string name;
    int level=0;
    long long hp=0,hpMost=0;
    int mp=0,mpMost=0;
    std::uint32_t statuses=0;    // of the ruleset's scale
    std::vector<std::string> ailments{}; // the same in words, as the player is told them
    bool backRow=false,ready=false;
    int gauge=0,limit=0;         // of 1,000
    int across=0,away=0;         // where one of the other side stands, in thousandths: -1,000 to 1,000 from one side to the other, 0 to 1,000 away from the party
    bool behind=false;           // on the party's other side
};
// A line of the list a command opens: what can be chosen before it is aimed.
struct Choice {
    int number=0;            // Order::what
    std::string name,help;
    int cost=0,held=-1;      // MP it takes; how many there are (or how often it can still be done), -1 where that is no matter
    bool can=true;
};
// A wheel the player stops: what it is for, and the faces it shows one after
// the other. Where they stand when they are stopped goes into Order::stops.
struct Wheel {std::string name;std::vector<std::string> faces;};
// How an order is aimed.
struct Aims {
    bool hand=false;     // the player points at somebody; without it the order goes where it always goes
    bool foes=false;     // the hand begins on the other side
    bool all=false;      // it begins on everybody of a side at once
    bool either=false;   // one or all of a side is the player's choice
    bool everybody=false;// both sides at once
    bool lot=false;      // whom it meets, or whom each of several blows meets, is thrown for
    std::uint32_t at=0;  // whom the hand can stand on; without a hand, whom to put into Order::at
};
// Something a screen shows, in the order it happened.
struct Happening {
    enum class Kind {
        acts,     // `who` does `command` with `what` at `at`; `text` is its name, empty for a plain blow
        hurts,    // `whom` loses `number` HP (or MP)
        heals,    // gains it
        misses,
        falls,rises,
        statuses, // `whom` has other statuses now: `number` of them
        words,    // `text`
        takes,    // `who` has the item `what` of the bag now
        leaves,   // `whom` stands there no longer
        joins,    // or stands there now
        ends
    } kind=Kind::acts;
    int who=-1,whom=-1,command=-1,what=-1;
    std::uint32_t at=0;
    long long number=0;
    bool magic=false;    // MP, not HP
    bool critical=false;
    bool wholly=false;   // all of it at once: dead at a blow, or as good as new
    std::string text{};
};
struct Spoils { // what a battle that was won brings
    std::uint32_t experience=0,points=0,gil=0; // points: for the Materia (AP)
    std::vector<int> items;                    // numbers of the bag, one each
    struct Grown {int character=-1,from=0,to=0;std::vector<int> stones,born,breaks,learnt;}; // levels; rows of Materia that rose or were born; breaks learned, by row; what the points have taught, by the places of the door `abilities`
    std::vector<Grown> grown;
};
class Battle {
public:
    virtual ~Battle()=default;
    enum class End {no,won,lost,escaped,stopped}; // stopped: a script ended the fight without rewards
    virtual std::size_t places() const=0;       // the party's and the others'
    virtual int ground() const=0;               // where it is fought: a number the module's table `backdrops` has a picture for, -1 nothing
    virtual Standing at(std::size_t place) const=0;
    // A picture of the clock goes by. `away`: the player holds the keys to run away.
    virtual void tick(bool away)=0;
    // The next order that waits is carried out; false when none does.
    virtual bool act()=0;
    virtual std::vector<Happening> take()=0;    // what has happened since it was last asked
    virtual const std::vector<int>& ready() const=0; // the party's places that can be given an order, whose gauge was full first
    virtual const Abilities& abilities(std::size_t place) const=0; // now: what is used up is no longer there
    virtual std::vector<Command> besides(std::size_t place) const=0; // what can be ordered that stands in no menu: to change the row, to defend
    virtual bool can(std::size_t place,const Command&) const=0;    // the command can be chosen now
    virtual std::string called(std::size_t place,const Order&) const=0; // the name of what it orders: the command's while nothing is chosen
    virtual std::string help(std::size_t place,const Command&) const=0; // a command in a line of words
    // What the command opens; nothing: it is aimed at once. Of a command that does two things, with `what` chosen, what is left for the second.
    virtual std::vector<Choice> choices(std::size_t place,const Order&) const=0;
    virtual bool twice(std::size_t place,const Order&) const=0;   // it does two things in one turn
    virtual long long sum(std::size_t place,const Order&) const=0; // the command takes an amount instead: at most so much, 0 when it does not
    virtual std::vector<Wheel> wheels(std::size_t place,const Order&) const=0; // to be stopped before it is given; none: it has no wheels
    virtual Aims aims(std::size_t place,const Order&) const=0;     // how it is aimed, and at whom it can be
    virtual bool order(const Order&)=0;         // false: that cannot be done now
    virtual End end() const=0;
    virtual int next() const=0;                 // the battle that follows this one at once, -1 none
    // What is left of it goes back into the game, once: HP, MP, moods, what
    // was used up; and, when it was won, what it brings.
    virtual Spoils settle(Game&)=0;
};
// Door "time": who acts when.
struct Runner {int quickness=0;bool ours=false;std::uint32_t statuses=0;};
struct TimeDoor {
    virtual ~TimeDoor()=default;
    virtual int clock(int speed) const=0;                                // a picture's step; speed 0 (fast) to 255
    virtual int middle(const std::vector<int>& quickness) const=0;       // what the party's quickness is measured by
    virtual int pace(int clock,std::uint32_t statuses) const=0;          // of what goes on at somebody: their gauge, a wound that closes
    virtual int gain(int pace,int middle,const Runner&) const=0;         // of the gauge in a picture
    virtual int beat(std::uint32_t statuses) const=0;                    // of what a status lasts
    virtual int full() const=0;
    virtual int full(const Runner&) const {return full();}               // for a game in which not everybody's is as long
    // Games with a variable threshold can keep the clock in native ticks.
    virtual int threshold(int,int,const Runner& runner) const {return full(runner);}
    // Where the gauges stand at first. `kind` is the module's word for how the sides meet.
    virtual std::vector<int> begin(int kind,const std::vector<bool>& there,const std::function<int()>& wide) const=0;
};
// Door "minds": what a monster (or a battle, or a character) does of itself.
struct MindScene { // what a script sees and does
    virtual ~MindScene()=default;
    virtual std::int64_t read(int who,int place,int width) const=0;      // a place of the script's language, width 0 to 3: bit, byte, word, long
    virtual void write(int who,int place,int width,std::int64_t)=0;
    virtual int dice()=0;                                                // 0 to 255
    virtual int wide()=0;                                                // 0 to 65,535
    virtual void order(int who,int command,int what)=0;                  // at those the script has chosen
    virtual int costs(int attack) const=0;
    virtual void say(int who,const std::vector<std::uint8_t>& words,const std::vector<std::int64_t>& numbers)=0;
    virtual void stands(int newcomer,int old)=0;                         // one takes the place of another
    virtual void answers(std::uint32_t who,std::uint32_t elements)=0;    // looks up how those take these elements
    virtual void shared(bool store,int place)=0;                         // the byte that outlives the battle
    virtual void figure(int character,int number)=0;
};
// For a game whose monsters think all the time: a script that goes on beside
// the battle, round by round, as long as it lasts. What it sees and does; the
// numbers of values are those of the script's language.
struct MindHost {
    virtual ~MindHost()=default;
    virtual std::int64_t value(int place,int what) const=0;             // of somebody
    virtual void value(int place,int what,std::int64_t)=0;
    virtual std::int64_t battle(int what) const=0;                      // of the battle
    virtual void battle(int what,std::int64_t)=0;
    virtual std::uint32_t side(int which) const=0;                      // who is still of the battle: 0 the party, 1 the others, 2 everybody
    virtual int dice()=0;                                               // 0 to 255
    virtual void orders(int place,int moment,int attack,std::uint32_t at)=0; // moment: 0 in their turn, 1 as an answer, 2 as the last thing they do
    virtual void shows(int place,int attack)=0;                         // a movement and no deed
    virtual void says(int line,const std::array<std::int64_t,8>& numbers)=0; // numbers: what the script has put in for [number 0] and so on
    virtual std::vector<std::uint8_t>& shared()=0;                      // bytes that outlive the battle
};
struct Mind {
    virtual ~Mind()=default;
    virtual void round(MindHost&)=0;                                    // everybody's script goes on until it waits
    virtual bool turn(int place)=0;                                     // it is their turn; false: they have no script
    virtual bool happens(int place,int moment,std::uint32_t by,int with)=0; // moment: 1 they were struck, 2 they fall, 0 whatever was done to them; false: the script is busy with something that matters more
};
struct MindsDoor {
    virtual ~MindsDoor()=default;
    enum class Whose {monster,battle,character};
    virtual bool has(Whose,int /*row*/,int /*event*/) const {return false;}
    virtual void run(MindScene&,int /*who*/,Whose,int /*row*/,int /*event*/) const {}
    // The script of a battle that goes on beside it; nothing for a game whose scripts are asked when something happens. `party`: rows of `characters` by place.
    virtual std::unique_ptr<Mind> beside(int /*battle*/,const std::vector<int>& /*party*/) const {return nullptr;}
};
// Door "trance": a gauge that anger fills, and what somebody can do while it lasts.
struct TranceDoor {
    virtual ~TranceDoor()=default;
    virtual int full() const=0;
    // What the gauge is after a blow. `most`: it always grows by as much as it can. `below` gives a throw from 0 to a number, that one not reached.
    virtual int struck(int gauge,int spirit,bool most,const std::function<int(int)>& below) const=0;
    virtual int costs(int level,int spirit,bool half) const=0;          // of the gauge, for a deed while it lasts
};
// Door "actions": a battle by this game's rules.
struct ActionsDoor {
    virtual ~ActionsDoor()=default;
    virtual std::size_t battles() const=0;
    virtual std::string about(std::size_t battle) const=0;              // who waits there, in words; empty: nobody
    virtual std::vector<int> waiting(std::size_t battle) const=0;       // the same as rows of the table `monsters`, one for each
    virtual int ground(std::size_t battle) const=0;                     // where it is fought, as Battle::ground
    virtual bool roams() const {return true;}                           // whether what comes on the way can be fought; false: a story keeps it away
    virtual bool rows() const {return false;}                           // its party stands in two rows (Character::back): the page Order lets the player choose
    // Everything handed in must outlive the battle. `worths` by the party's places.
    virtual std::unique_ptr<Battle> begin(const Game&,const std::vector<Worth>& worths,std::size_t battle,std::uint32_t chance,int speed) const=0;
    // The same for a battle that was met on a map: a game that knows a first strike says here what it changes.
    virtual std::unique_ptr<Battle> met(const Game& game,const std::vector<Worth>& worths,const Met& what,std::uint32_t chance,int speed) const {return begin(game,worths,std::size_t(what.battle),chance,speed);}
};
}
