#pragma once
// The rules of a game module put together: the providers its ruleset names,
// as far as this FFSeraph has their code, and what a character is worth by
// them (docs/MODULES.md, rule 5). This is the one place of the neutral core
// that knows every provider; they know only the core.
#include "core/provider.h"
#include "core/ruleset.h"
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace seraph::neutral {
// Whether this FFSeraph has the code of a provider. Equal to `built` in
// providers.def (the tests compare).
bool hasProvider(std::string_view name);

class Rules {
public:
    // The tables must outlive the rules. Throws with a sentence for the
    // player when a table or a column a provider reads is not there, or a
    // provider needs a value that none of the ruleset brings.
    Rules(const Ruleset&,const Tables&);
    const ValueList& values() const {return values_;}
    // The providers of the ruleset this FFSeraph has no code for yet.
    const std::vector<std::string>& waiting() const {return waiting_;}
    const LevelsDoor* levels() const {return doors_.levels;}
    const EquipmentDoor* equipment() const {return doors_.equipment;}
    const SocketsDoor* sockets() const {return doors_.sockets;}
    const StonesDoor* stones() const {return doors_.stones;}
    // A character of the sizes these rules ask for, with nothing in it.
    Character blank() const;
    // A row of the table `characters` as that character joins: every
    // provider fills in its part.
    Character begin(int row) const;
    // Of each of the player's choices, how many there are to choose from (0: these rules have no such choice).
    Choices choices() const;
    // What the character is worth: every provider's stage in turn, the
    // numbers, then what each settles.
    Worth worth(const Character&,const Choices& ={}) const;
private:
    ValueList values_;
    std::vector<std::unique_ptr<Provider>> providers_; // in the order of their stages
    std::vector<std::string> waiting_;
    Doors doors_;
};
}
