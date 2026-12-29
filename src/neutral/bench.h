#pragma once
// A test bench for the rules of a game module (docs/MODULES.md, M4c): the
// characters as they join, what they wear and carry, and what the
// rules make of it after each change. It stands in for the module's two cheats
// until the real menu pages exist, and does what the card allows: with
// `cheat=party` every row of `characters` can be looked at, otherwise the
// party the module begins with; with `cheat=everything` every piece of
// equipment and every stone of the tables can be put on, otherwise nothing
// can be changed.
//
// Only the model is here: what is shown, as lines of text, and what a key
// does. The window draws the lines (play_sdl.cpp); the tests read them.
#include "module.h"
#include "rules.h"
#include <string>
#include <vector>

namespace seraph::neutral {
class Bench {
public:
    explicit Bench(const Module&); // the module must outlive the bench
    struct Line {std::string text;bool chosen=false;bool heading=false;};
    struct Screen {
        std::vector<Line> left,right;
        std::string note; // what the module's tables say of the thing the cursor is on (their column `help`)
        std::string keys;
    };
    Screen screen() const;
    void move(int by);   // the cursor, up or down
    void change(int by); // what the cursor is on: the next thing the character may wear there, or the next kind of stone
    void who(int by);    // the next character
    void level(int by);  // the stone the cursor is on: a level up or down
    void order(int by);  // the player's order of the magic menu
    const Character& character() const {return party_[who_];}
    Worth worth() const {return rules_.worth(party_[who_],choices_);}
    std::size_t cursor() const {return cursor_;}
    std::size_t rows() const; // what the cursor can stand on: the places of equipment, then the sockets there are
    std::size_t characters() const {return party_.size();}
    bool mayChange() const {return everything_;}
private:
    std::string name(std::string_view table,long long row,std::string_view otherwise) const;
    bool named(std::string_view table,long long row) const;
    std::string help(std::string_view table,long long row) const;
    std::vector<std::pair<int,Socket>> sockets() const;
    void tidy(); // a stone is carried only where a socket is; it waits for one to come back
    const Module& module_;
    Rules rules_;
    std::vector<Character> party_;
    std::vector<std::vector<Stone>> put_; // for each character: the stones put in, socket for socket, also where none is now
    Choices choices_;
    std::size_t who_=0,cursor_=0;
    bool everything_=false;
};
}
