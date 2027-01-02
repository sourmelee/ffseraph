#pragma once
// A battle as the player sees and steers it (docs/MODULES.md, rule 5, "A
// battle"), as a model without a window: it lets the clock of the battle run,
// asks the player for orders the way the rules say an order is made up (a
// command, what of it, a second one, an amount, wheels, whom), hands them in,
// and shows what happens one after the other. It knows core/battle.h and
// names no game: a game without gauges, with other commands or with more
// places in its party needs nothing new here. battle_page.h lays it out.
#include "core/battle.h"
#include "menu.h"
#include "rules.h"
#include <deque>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace seraph::neutral {
class BattleScreen {
public:
    using Key=Menu::Key;
    // `speed` 0 (fast) to 255. `waits`: the clock stands still while a list, a target or a wheel is chosen.
    // `ends`: who loses it has lost the game, so nothing is said of how things were before.
    struct Setting {int speed=128;bool waits=true;bool ends=false;bool keepDefeat=false;};
    static constexpr int steps=60; // of the clock in a second
    // The rules and the game must outlive this. What the battle leaves goes into the game when it is over; after a
    // battle that is lost the game is the one it was before.
    BattleScreen(const Rules&,Game&,const Met&,Setting);
    BattleScreen(const Rules& rules,Game& game,std::size_t battle,Setting setting):BattleScreen(rules,game,Met{int(battle),false},setting){}

    void step(bool runs);      // a sixtieth of a second; `runs`: the keys to run away are held
    bool press(Key);           // false: the battle is over and was left
    bool stand(std::size_t line); // the cursor on a line of what is open, as a pointer puts it there
    Menu::Event event() const {return event_;} // what the last key did

    enum class Open {
        nothing,  // nobody is asked
        commands, // which command
        list,     // what of it: a spell, an item, a break
        sum,      // how much
        wheels,   // when they stop
        targets,  // whom
        results   // it is over: what it brought, a leaf at a time
    };
    Open open() const {return open_;}
    const Battle& battle() const {return *battle_;}
    const Rules& rules() const {return rules_;}
    const Game& game() const {return game_;}
    int who() const {return who_;}                     // the place that is asked, -1 nobody
    std::size_t cursor() const {return cursor_;}       // on the commands, the list, the wheels
    std::vector<Command> commands() const;             // of who is asked, without the empty places
    // Beside the menu lie what can be done besides: left of it the first, right of it the second. -1 the cursor is
    // on the menu, else which of `besides()` it is on.
    int beside() const {return beside_;}
    static constexpr int commandRows=4;                // of a column of the menu
    const Order& order() const {return order_;}        // as far as it is made up
    bool second() const {return second_;}              // the second of two is chosen
    const std::vector<Choice>& choices() const {return choices_;}
    const std::vector<Wheel>& wheels() const {return wheels_;}
    int face(std::size_t wheel) const;                 // what it shows now
    std::size_t stopped() const {return order_.stops.size();} // how many of them stand
    std::uint32_t aimed() const {return aimed_;}       // whom the hand is on, a bit for each place
    const Aims& aims() const {return aims_;}
    bool runs() const {return runs_;}
    bool stands() const {return !shows_.empty()||(setting_.waits&&open_!=Open::nothing&&open_!=Open::commands);} // the clock
    // Battle QoL (matching regular FFSeraph): Auto-battle repeats each ready member's last order (or Attack); Run toggle keeps running on.
    bool autoBattle() const {return autoBattle_;}
    void setAutoBattle(bool on){autoBattle_=on;}
    bool runToggle() const {return runToggle_;}
    void setRunToggle(bool on){runToggle_=on;}

    // Everybody as they are to be shown: while something is shown, as they were just before it.
    const std::vector<Standing>& standings() const {return shown_;}
    // What is being shown: things that belong together, as the blows of one deed on all.
    struct Show {std::vector<Happening> all;std::string text;int length=0;};
    const Show* show() const {return shows_.empty()?nullptr:&shows_.front();}
    int shownFor() const {return at_;}                 // steps
    // The deed the shown things belong to: who does it and its name, until the next.
    struct Deed {int who=-1,command=-1;std::string name;};
    const Deed& deed() const {return deed_;}
    long long pictures() const {return pictures_;}     // steps since it began, for what moves by itself

    // When it is over: its leaves of lines, and the one that is shown.
    struct Leaf {std::string title;std::vector<Menu::Line> lines;};
    const std::vector<Leaf>& leaves() const {return leaves_;}
    std::size_t leaf() const {return leaf_;}
    Battle::End end() const {return end_;}
    std::string itemName(int number) const;            // of the bag
private:
    void begin(const Met&);
    void ask();                // whoever is ready and not yet asked
    void autoAct();            // repeat the ready member's last chosen order (or Attack) when Auto-battle is on
    void drop();               // nobody is asked any more
    void choose();             // OK on what is open
    void after(Open);          // what comes after it
    void aim();
    void give();
    void back();
    void take();               // what has happened becomes shows
    void apply(const Show&);
    void look();               // everybody as they are
    void finish();
    bool move(Key);
    int columns() const;
    const Rules& rules_;
    Game& game_;
    Game before_;
    Setting setting_;
    std::unique_ptr<Battle> battle_;
    std::vector<Standing> shown_;
    std::deque<Show> shows_;
    Deed deed_;
    int at_=0;
    long long pictures_=0,turned_=0;
    Open open_=Open::nothing;
    int who_=-1,beside_=-1;
    std::size_t cursor_=0,command_=0,first_=0;
    bool second_=false,runs_=false,all_=false,left_=false;
    bool autoBattle_=false,runToggle_=false;
    Order order_;
    std::vector<Choice> choices_;
    std::vector<Wheel> wheels_;
    Aims aims_;
    std::uint32_t aimed_=0;
    Menu::Event event_=Menu::Event::none;
    std::vector<Leaf> leaves_;
    std::size_t leaf_=0;
    Battle::End end_=Battle::End::no;
    struct Last {std::size_t command=0,line=0;std::optional<Order> order;};
    std::vector<Last> last_;   // by place: where the hand was and the last order given
};
}
