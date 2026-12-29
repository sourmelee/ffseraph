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
// Whether this FFSeraph has the code of a provider of a slot. Equal to
// `built` in providers.def (the tests compare).
bool hasProvider(std::string_view slot,std::string_view name);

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
    const BagDoor* bag() const {return doors_.bag;}
    // The module's own look of the menus; nullptr when its look has no code here or is FFSeraph's.
    const Look* look() const {return look_;}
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

    // A new game: every character as they join, the party the card begins
    // with, and what each provider fills in (the bag, the stock).
    Game newGame() const;
    // What a character of a game is worth, with the player's choices.
    Worth worth(const Game&,int character) const;
    // Something else in a place of equipment (-1: nothing), as the rules
    // allow it: the character may wear it; with a bag in the ruleset the
    // bag must hold it, and what was worn goes back there; stones whose
    // socket is gone go to the stock [MEDIUM: as the game is played; its
    // menu program is not read for this]. An empty answer: done. Otherwise
    // a sentence for the player, and nothing has changed.
    std::string wear(Game&,int character,std::size_t place,int row) const;
    // The stone of a place of the stock into a socket the character has
    // (`stone` among its stones); what sat there goes to that place. With
    // place -1 the stone is taken out, to the first free place of the stock.
    std::string put(Game&,int character,std::size_t stone,int stockPlace) const;
    // The cheat `everything`: of every thing the bag's tables name as many
    // as the bag holds, counting what is worn (so that whatever is taken
    // off fits back), and one of every kind of stone the stock does not
    // have yet. Rows without a name are no things of the game. Says how many
    // kinds of things and how many stones were added.
    std::pair<int,int> everything(Game&) const;
    // What a row of a table of the module is called; empty when it has no name.
    std::string name(std::string_view table,long long row) const;
private:
    ValueList values_;
    std::vector<std::unique_ptr<Provider>> providers_; // in the order of their stages
    std::vector<std::string> waiting_;
    Doors doors_;
    const Look* look_=nullptr;
    const Tables* tables_;
    std::size_t active_=0;
    std::vector<int> startParty_;
};
}
