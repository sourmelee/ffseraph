#pragma once
// The rules of a game module put together: the providers its ruleset names,
// as far as this FFSeraph has their code, and what a character is worth by
// them (docs/MODULES.md, rule 5). This is the one place of the neutral core
// that knows every provider; they know only the core.
#include "core/battle.h"
#include "core/provider.h"
#include "core/ruleset.h"
#include <functional>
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
    Rules(const Rules&)=delete; // the providers ask these very rules back
    Rules& operator=(const Rules&)=delete;
    const ValueList& values() const {return values_;}
    // The providers of the ruleset this FFSeraph has no code for yet.
    const std::vector<std::string>& waiting() const {return waiting_;}
    const LevelsDoor* levels() const {return doors_.levels;}
    const EquipmentDoor* equipment() const {return doors_.equipment;}
    const SocketsDoor* sockets() const {return doors_.sockets;}
    const StonesDoor* stones() const {return doors_.stones;}
    const BagDoor* bag() const {return doors_.bag;}
    const PointsDoor* points() const {return doors_.points;}
    const PartiesDoor* parties() const {return doors_.parties;}
    const UsesDoor* uses() const {return doors_.uses;}
    const JobsDoor* jobs() const {return doors_.jobs;}
    const CellsDoor* cells() const {return doors_.cells;}
    const StocksDoor* stocks() const {return doors_.stocks;}
    const GuardiansDoor* guardians() const {return doors_.guardians;}
    const JunctionDoor* junction() const {return doors_.junction;}
    const LimitDoor* limit() const {return doors_.limit;}
    const TranceDoor* trance() const {return doors_.trance;}
    const ShopsDoor* shops() const {return doors_.shops;}
    const AbilitiesDoor* abilities() const {return doors_.abilities;}
    const RefiningDoor* refining() const {return doors_.refining;}
    const RemodelDoor* remodel() const {return doors_.remodel;}
    const ActionsDoor* actions() const {return doors_.actions;}
    const EncountersDoor* encounters() const {return doors_.encounters;}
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

    // A new game: every character as their record has them, the party the
    // card begins with, and what each provider fills in (the bag, the
    // stock). The first of the party is as recorded; the others join them,
    // as anybody later does. `chance` begins the game's throws.
    Game newGame(std::uint32_t chance=1) const;
    // Of the party's places the first so many fight; who stands behind them goes along (door `parties`).
    std::size_t fighting(const Game&) const;
    // The door `parties`: another party is led (whom the player has not met
    // joins), another bag is carried; all bags become one; and something is
    // learned, or forgotten, by everybody who carries the bag in use: says
    // whether that was new. The first two are core/parties.h.
    void lead(Game&,std::size_t party) const;
    void carry(Game&,std::size_t bag) const;
    void unite(Game&) const;
    bool learnTogether(Game&,Lesson::Kind,int row,bool learned=true) const;
    // What a character of a game is worth, with the player's choices.
    Worth worth(const Game&,int character) const;
    // Something else in a place of equipment (-1: nothing), as the rules
    // allow it: the character may wear it; with a bag in the ruleset the
    // bag must hold it, and what was worn goes back there first, then the
    // new one is taken out; stones whose socket is gone go to the stock in
    // the order of the sockets [HIGH: Final Fantasy VII's EQIPMENU.MNU
    // 801D1908 to 801D1B40. When the stock is full or the bag holds the most
    // of a thing, that game loses a stone or the thing; here nothing is
    // changed]. An empty answer: done. Otherwise a sentence for the player,
    // and nothing has changed.
    std::string wear(Game&,int character,std::size_t place,int row) const;
    // Where the door `equipment` makes its changes itself: the strongest of the
    // bag in every place, or nothing at all. The answers as above.
    std::string strongest(Game&,int character) const;
    std::string undress(Game&,int character) const;
    // The stone of a place of the stock into a socket the character has
    // (`stone` among its stones); what sat there goes to that place. With
    // place -1 the stone is taken out, to the first free place of the stock.
    std::string put(Game&,int character,std::size_t stone,int stockPlace) const;
    // Something of the bag, by its number there, on a place of the party (door
    // `uses`); one of it is gone when it did something. The answer as above.
    std::string use(Game&,int number,std::size_t target) const;
    // The same on a guardian. What is for everybody is used on everybody the
    // player knows and, where the door says so, on every guardian they have,
    // whomever the hand stands on.
    std::string useOnGuardian(Game&,int number,int guardian) const;
    // A spell somebody of the party has, cast outside battle; `row` is its
    // number in the door `uses`. `everybody`: something lets it be spread,
    // and the player wants that.
    std::string cast(Game&,std::size_t caster,const Spell&,int row,std::size_t target,bool everybody) const;
    // Why this character cannot cast it now, whomever it is for; empty: they can.
    std::string stops(const Game&,int character,const Spell&,int row) const;
    // Another job for a character. What is worn goes back to the bag first, as
    // the job may not allow it; when the bag has no room for all of it nothing
    // is changed. The answer as above.
    std::string change(Game&,int character,int job) const;
    // An ability into a place of the door `cells` (-1: nothing): the place it
    // begins at now, -1 when it does not fit there or nearby.
    int place(Game&,int character,std::size_t place,int ability) const;
    // The character with nothing worn and nothing set: what a job by itself makes of them.
    Character bare(Character) const;
    // The doors `junction` and `stocks`, for a page. After each the HP are cut
    // to the new most; `before` is the character as the page was entered: the
    // HP begin again from what they had there, so that a guardian taken away
    // and given back costs nothing.
    std::string give(Game&,int character,int guardian,const Character& before) const; // a guardian goes with them, or, when it does already, no more
    std::string junction(Game&,int character,std::size_t place,int spell,const Character& before) const; // spell -1: what stands there is taken off
    std::string automatic(Game&,int character,std::size_t wish,const Character& before) const;
    std::string set(Game&,int character,std::size_t place,int ability,const Character& before) const;
    void leave(Game&,int character) const; // the page is left, or it is about somebody else now
    // What a place of their stocks holds changes hands; a place without a spell of its own there takes what comes.
    std::string exchange(Game&,int character,std::size_t place,int other,std::size_t there) const;
    std::string giveAll(Game&,int character,int other) const;
    std::string learn(Game&,int guardian,int ability) const;
    // Things or a stone from a shop, paid with gil, into the bag or the first
    // empty place of the stock; so many as the door `shops` lets be bought.
    std::string buy(Game&,const Good&,int count) const;
    // Things of the bag, or the stone at a place of the stock, to a shop. The gil never grows beyond what a game can count.
    std::string sell(Game&,int number,int count) const;
    std::string sellStone(Game&,int stockPlace) const;
    // A recipe of an ability the party has (door `refining`), so many times;
    // spells come from and go to the character. The answer as above.
    std::string refine(Game&,int ability,std::size_t recipe,int times,int character) const;
    // What a character wears is made into that row (door `remodel`), paid with things of the bag and gil.
    std::string remodel(Game&,int character,int row) const;
    // A magazine of the bag is read; it stays. What it shows can be made from
    // then on where there is everything for it. Says how much of it was new, -1 when it is no magazine.
    int read(Game&,int number) const;
    // An ability of the character (its place in the door `abilities`) is set, or taken off when it is. The answer as above.
    std::string turn(Game&,int character,int place) const;
    // The points of a battle for what the character wears; the places of what is learnt with them.
    std::vector<int> gather(Game&,int character,int points) const;
    // The cheat `everything`: an ability learnt at once, or forgotten.
    void teach(Game&,int character,int place,bool learnt) const;
    // The party goes into a battle of the module (a row of its table
    // `battles`), by the ruleset's own rules. Throws with a sentence when
    // nobody of the party can fight or nobody waits there. `speed` as the
    // player set it, 0 fast to 255. The rules must outlive the battle; what
    // it leaves and brings goes into the game with Battle::settle.
    std::unique_ptr<Battle> fight(Game&,const Met&,int speed=128) const;
    std::unique_ptr<Battle> fight(Game& game,std::size_t battle,int speed=128) const {return fight(game,Met{int(battle),false},speed);}
    // Somebody has walked onto a square of a map (a row of `maps`): the battle that comes, if one does (door `encounters`).
    // None comes while nobody of the party can fight, or with the cheat Game::peace.
    Met walked(Game&,int map,int x,int y) const;
    // Somebody whom the player did not know joins: with the level the rules
    // give them and full HP and MP. Says whether they were new.
    bool join(Game&,int character) const;
    // Everybody the player has met is made whole: 1 HP, 2 MP, 4 what ails them, added up (a spring, a bed).
    void heal(Game&,int what) const;
    // The cheat `everything`: of every thing the bag's tables name as many
    // as the bag holds, counting what is worn (so that whatever is taken
    // off fits back), and one of every kind of stone the stock does not
    // have yet. Rows without a name are no things of the game, and those it
    // never gives (column `unused`) are left out. Says how many
    // kinds of things and how many stones were added.
    std::pair<int,int> everything(Game&) const;
    // Of these rules' own, for the same cheat: every guardian comes, and
    // everybody holds as many of each spell as they can, each from another
    // place of the table on. And a cheat of its own: every guardian the
    // player has knows all it can come to. Each says how many.
    int everyGuardian(Game&) const;
    int everySpell(Game&) const;
    int everyAbility(Game&) const;
    // And one for a game with jobs: what all jobs of the character teach, and every spell there is to learn. Says how much was new.
    int teachAll(Game&,int character) const;
    // The cheat `everything`, for refining, remodelling and shops: every card, every design, every shop has been visited. Says how many cards there were none of.
    int everyCard(Game&) const;
    // Half of each thing of the bag, of each spell held and of each card is left, one at least.
    void leaveHalf(Game&) const;
    // The cheat's part for the limits: every break is known, every gauge is full. Says how many breaks were new.
    int everyLimit(Game&) const;
    // What a row of a table of the module is called; empty when it has no name.
    std::string name(std::string_view table,long long row) const;
    // Whether the module says of that row that the game has it and never gives it (column `unused`).
    bool leftBehind(std::string_view table,long long row) const;
private:
    std::vector<Someone> party(Game&,std::vector<Worth>&) const;
    std::vector<Someone> people(Game&,const std::vector<int>& characters,std::vector<Worth>&) const;
    std::string spend(Game&,int number,const std::function<Used(int row)>&) const; // one of a thing of the bag, when that did something
    Used onEverybody(Game&,int row) const;
    void cut(Game&,int character,int hp) const; // so many HP, but no more than they can have
    std::string dress(Game&,int character,const std::function<std::string(Game&)>&) const; // a change the door `equipment` makes itself
    void keepWithin(Character&,const Choices&) const; // HP and MP not above their most
    ValueList values_;
    std::vector<std::unique_ptr<Provider>> providers_; // in the order of their stages
    std::vector<std::string> waiting_;
    Doors doors_;
    const Look* look_=nullptr;
    const Tables* tables_;
    std::size_t active_=0,reserve_=0;
    std::vector<int> startParty_;
};
}
