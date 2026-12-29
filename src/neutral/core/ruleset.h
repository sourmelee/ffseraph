#pragma once
// The ruleset of a game module: which provider fills which slot, how large
// the party is, which cheats the module offers (docs/MODULES.md, rules 4, 5).
//
// A provider reaches the rest of a ruleset only through doors: what it needs,
// another provider of the same ruleset must offer. Slots, doors and providers
// are listed in src/neutral/providers.def.
//
// The lines of a module on its card (ffseraph-game.txt), beside the card's own:
//
//   content=module/1
//   party=3 6 1            how many fight, reserves, parties
//   slot.turns=ff7-atb     one line a provider; a slot that takes several
//   slot.menus=items       keeps their order (the order of the menu's pages)
//   cheat=everything       a cheat the module's menu offers
//   start.party=0 1        rows of the table `characters` a new game begins with
#include <cstddef>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace seraph::neutral {
inline constexpr char moduleContent[]="module/1";

struct SlotInfo {std::string_view name;bool required,many;};
struct ProviderInfo {
    std::string_view slot,name;
    std::string_view offers,needs; // doors, separated by spaces
    std::string_view scale;        // "ff7", "ff8", ...; "any": none of its own
    bool built;                    // this FFSeraph can run it
};
const std::vector<SlotInfo>& slots();
const std::vector<std::string_view>& doors();
const std::vector<ProviderInfo>& providers();
const std::vector<std::string_view>& cheats();
const ProviderInfo* findProvider(std::string_view slot,std::string_view name);
// The doors of `offers` or `needs`, one by one.
std::vector<std::string_view> doorList(std::string_view text);
// Slots, doors and providers as text, one a line, for comparing with
// FFSentinel's list.
std::string listProviders();

struct Ruleset {
    std::string name;                  // the card's `ruleset`
    int active=0,reserve=0,parties=0;  // the party
    std::vector<std::pair<std::string,std::string>> chosen; // slot, provider; in the card's order
    std::vector<std::string> cheats;
    std::vector<int> startParty;
    bool hasStartParty=false;

    std::vector<std::string_view> of(std::string_view slot) const;
    bool offers(std::string_view door) const;
};
// The module's lines of a card. Throws with a sentence for the player when a
// line is damaged. Does not judge the ruleset: checkRuleset does.
Ruleset readRuleset(const std::string& cardText);
// Throws with a sentence for the player: an unknown slot or provider, a slot
// left empty or filled twice, a need that nothing offers, two scales.
void checkRuleset(const Ruleset&);
// The providers of the ruleset this FFSeraph cannot run yet.
std::vector<std::string_view> notBuilt(const Ruleset&);
}
