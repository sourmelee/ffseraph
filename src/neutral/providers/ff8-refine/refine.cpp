// Final Fantasy VIII: what the party can do from the menu by what its
// guardians have learned: nineteen abilities refine things, spells and cards
// into others, one calls a shop, one the junk shop, three work unasked. The
// cards are kept here, too, as far as refining asks for them.
//
// Equal, case for case, to FFSentinel tools/ff8_trade.py (has, best_level,
// find, room, times, refine), read from the game's own menuabl and menuext:
// 801F72C4, 801E5880, 801E5B88, 801E6338, 801E61B4 and 801E64B4.
#include "refine.h"
#include <algorithm>
#include <array>
#include <stdexcept>

namespace seraph::neutral {
namespace {
constexpr std::string_view me="ff8-refine";
constexpr int forTheParty=6;              // the kind of those rows of `abilities`
constexpr int callsShop=128,junkShop=129; // what the first of their three numbers says; under five it is a list of refining
constexpr int cardsMost=100;              // of one there can be more than one of
using Of=Stuff::Kind;
constexpr std::array<std::pair<Of,Of>,5> lists{{{Of::thing,Of::spell},{Of::thing,Of::thing},{Of::spell,Of::spell},{Of::thing,Of::thing},{Of::card,Of::thing}}};

class Ff8Refine final:public Provider,public RefiningDoor {
public:
    explicit Ff8Refine(const Tables& t):single_(reads(t,me,"cards","single")),cards_(t.table("cards").rows){
        reads(t,me,"cards","name");
        const auto &kind=reads(t,me,"abilities","kind"),&values=reads(t,me,"abilities","values");
        const auto &list=reads(t,me,"refining","list"),&takes=reads(t,me,"refining","takes"),&need=reads(t,me,"refining","need"),&makes=reads(t,me,"refining","makes"),
            &gives=reads(t,me,"refining","gives"),&level=reads(t,me,"refining","level");
        std::array<std::vector<Recipe>,lists.size()> rows;
        for(std::size_t row=0;row<t.table("refining").rows;++row){
            const auto which=std::size_t(list.number(row));
            if(which>=lists.size()||need.number(row)<1)throw std::runtime_error("The module's table \"refining\" has a row that refines nothing.");
            rows[which].push_back({{lists[which].first,int(takes.number(row))},{lists[which].second,int(makes.number(row))},int(need.number(row)),std::max(1,int(gives.number(row))),int(level.number(row))});
        }
        const auto abilities=t.table("abilities").rows;
        recipes_.resize(abilities);
        for(std::size_t row=0;row<abilities;++row){
            if(kind.number(row)!=forTheParty)continue;
            if(values.listSize(row)!=3)throw std::runtime_error("The module's table \"abilities\" has a row whose \"values\" are not three.");
            const auto what=int(values.listValue(row,0));
            const auto from=std::size_t(values.listValue(row,1)),to=std::size_t(values.listValue(row,2));
            services_.push_back({int(row),std::size_t(what)<lists.size()?Service::Kind::refines:what==callsShop?Service::Kind::callsShops:what==junkShop?Service::Kind::remodels:Service::Kind::itself});
            if(services_.back().kind!=Service::Kind::refines)continue;
            const auto& all=rows[std::size_t(what)];
            if(to<from||to>=all.size())throw std::runtime_error("The module's table \"abilities\" names rows of refining that are not there.");
            // Of two rows that take the same the first counts, always.
            auto& own=recipes_[row];
            for(auto i=from;i<=to;++i)if(std::none_of(own.begin(),own.end(),[&](const Recipe& r){return r.from.number==all[i].from.number;}))own.push_back(all[i]);
        }
    }
    void meet(const Doors& doors) override {
        bag_=doors.bag;stocks_=doors.stocks;guardians_=doors.guardians;
        if(!bag_||!stocks_||!guardians_)throw std::runtime_error("This game's rules do not fit together: ff8-refine needs a bag, spells held by number and guardians.");
        // The tables name an item by its row; the bag may count from elsewhere.
        for(auto& all:recipes_)for(auto& recipe:all)for(auto* stuff:{&recipe.from,&recipe.to}){
            if(stuff->kind==Of::thing)stuff->number=bag_->number("items",stuff->number);
            if(stuff->number<0||(stuff->kind==Of::card&&std::size_t(stuff->number)>=cards_))throw std::runtime_error("The module's table \"refining\" names something that is not there.");
        }
    }
    void begin(Game& game) const override {game.cards.assign(cards_,0);}
    const RefiningDoor* refining() const override {return this;}

    std::string_view abilities() const override {return "abilities";}
    std::string_view cards() const override {return "cards";}
    int mostOf(int card) const override {return single_.number(std::size_t(card))?1:cardsMost;}
    std::vector<Service> services(const Game& game) const override {
        std::vector<Service> out;
        for(const auto& one:services_)if(level(game,one.ability)>0)out.push_back(one);
        return out;
    }
    const std::vector<Recipe>& recipes(int ability) const override {return recipes_.at(std::size_t(ability));}
    int level(const Game& game,int ability) const override {return levelOfKnowing(*guardians_,game,ability);}
    int held(const Game& game,const Stuff& stuff,int character) const override {
        return stuff.kind==Of::thing?bag_->count(game,stuff.number):stuff.kind==Of::spell?stocks_->held(game.characters.at(std::size_t(character)),stuff.number):game.cards.at(std::size_t(stuff.number));
    }
    bool room(const Game& game,const Stuff& stuff,int character) const override {
        if(stuff.kind!=Of::spell)return true;
        const auto& c=game.characters.at(std::size_t(character));
        return stocks_->held(c,stuff.number)>0||std::any_of(c.heldSpells.begin(),c.heldSpells.end(),[](const HeldSpell& h){return h.spell<0||h.count<1;});
    }
    // Until there would be the most of what comes out, rounded up: what goes over it is lost.
    int times(const Game& game,const Recipe& recipe,int character) const override {
        const int there=held(game,recipe.to,character),most=mostHeld(recipe.to);
        if(there>=most||!room(game,recipe.to,character))return 0;
        return std::min(held(game,recipe.from,character)/recipe.need,(most-there+recipe.gives-1)/recipe.gives);
    }
    // What is made comes first, then what it was made of goes.
    void refine(Game& game,const Recipe& recipe,int times,int character) const override {
        const int gives=recipe.gives*times,need=recipe.need*times;
        auto* c=recipe.from.kind==Of::spell||recipe.to.kind==Of::spell?&game.characters.at(std::size_t(character)):nullptr;
        if(recipe.to.kind==Of::spell)stocks_->add(*c,recipe.to.number,gives);
        else bag_->add(game,recipe.to.number,gives);
        if(recipe.from.kind==Of::spell)stocks_->take(*c,recipe.from.number,need);
        else if(recipe.from.kind==Of::card)game.cards.at(std::size_t(recipe.from.number))-=need;
        else bag_->take(game,recipe.from.number,need);
        if(c)stocks_->tidy(*c);
    }
private:
    int mostHeld(const Stuff& stuff) const {return stuff.kind==Of::spell?stocks_->most():stuff.kind==Of::card?mostOf(stuff.number):bag_->kindOf(stuff.number)->most;}
    const Column& single_;
    std::size_t cards_;
    std::vector<Service> services_;
    std::vector<std::vector<Recipe>> recipes_; // by ability
    const BagDoor* bag_=nullptr;
    const StocksDoor* stocks_=nullptr;
    const GuardiansDoor* guardians_=nullptr;
};
}
std::unique_ptr<Provider> makeFf8Refine(const Tables& tables){return std::make_unique<Ff8Refine>(tables);}
}
