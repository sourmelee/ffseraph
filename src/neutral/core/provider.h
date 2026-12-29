#pragma once
// A provider: the code that fills one slot of a ruleset with one game's rule
// (docs/MODULES.md, rules 4 and 5). It lies in src/neutral/providers/NAME/,
// includes the core's headers and nothing of another provider, reads its
// tables by name, and reaches the rest of a ruleset only through the doors
// below.
//
// What a character is worth is put together in stages: each provider adds
// its part to a Stage in turn (growth first, then equipment, then the rest),
// the core reckons the values (core/values.h), and each provider may settle
// what its game does after that.
#include "character.h"
#include "tables.h"
#include "values.h"
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace seraph::neutral {
struct Stage {
    std::vector<int> base,percent,plain; // by value: what it starts from, hundredths added, a plain sum on top
    // What is worn says about elements and statuses, as bits of the ruleset's scale.
    std::uint32_t hitsWith=0,halves=0,nothingFrom=0,healedBy=0; // elements
    std::uint32_t gives=0,keepsOut=0;                           // statuses: with a hit; never suffered
};
struct Worth {
    std::vector<int> values; // by the ruleset's values
    int hp=0,mp=0;           // now, never above their most
    std::uint32_t hitsWith=0,halves=0,nothingFrom=0,healedBy=0,gives=0,keepsOut=0;
};

// Door "levels": experience and what a level brings.
struct LevelsDoor {
    virtual ~LevelsDoor()=default;
    virtual int topLevel() const=0;
    // All the experience a character needs to leave a level.
    virtual std::uint32_t experience(int characterRow,int level) const=0;
    virtual int levelAt(int characterRow,std::uint32_t experience) const=0;
    // A value (of the ruleset's list) after the step from `level` to the
    // next, when it was `now`; chance is the game's own throw (0 to 7 here).
    virtual int after(int characterRow,int value,int now,int level,int chance) const=0;
};
// Door "equipment": where a character wears something.
struct Place {std::string name,table;bool mayBeEmpty=false;};
struct EquipmentDoor {
    virtual ~EquipmentDoor()=default;
    virtual const std::vector<Place>& places() const=0;
};
// Door "sockets": the places for stones that what a character wears has.
struct Socket {
    int place=0;    // of equipment
    int partner=-1; // the socket it forms a pair with (an index of the same list), -1 none
    int growth=1;   // how many times the points of a battle a stone gains here
};
struct SocketsDoor {
    virtual ~SocketsDoor()=default;
    virtual std::size_t most() const=0; // sockets a character can have at all; `stones` is that long
    // The sockets there are now, each with its number among `stones`.
    virtual std::vector<std::pair<int,Socket>> sockets(const Character&) const=0;
};

class Provider {
public:
    virtual ~Provider()=default;
    virtual void bring(ValueList&) const {}       // the values it brings
    virtual void bind(const ValueList&) {}         // when all are there: find those it needs, by name
    virtual void stage(const Character&,Stage&) const {}
    virtual void settle(const Character&,const Stage&,Worth&) const {}
    virtual const LevelsDoor* levels() const {return nullptr;}
    virtual const EquipmentDoor* equipment() const {return nullptr;}
    virtual const SocketsDoor* sockets() const {return nullptr;}
};

// The column a provider reads. Throws with a sentence that names all three
// when providers.def does not list the column for that provider (a provider
// reads no other), or when the module's table has not got it in that kind.
const Column& reads(const Tables&,std::string_view provider,std::string_view table,std::string_view column);
// The columns providers.def lists, one a line: "provider table column kind".
std::string listColumns();
}
