// Final Fantasy VIII: spells held by number, in thirty-two places a
// character, up to a hundred of each; two characters exchange them.
//
// Equal, case for case, to FFSentinel tools/ff8_use.py (put_in, take_out,
// tidy, may_exchange, exchange, give_all), read from the menus' programs:
// 801F7454, 801F75EC, 801F1B4C, 801E5D64, 801E626C, 801E5E74.
#include "stocks.h"
#include "../../core/stock.h"
#include <algorithm>
#include <stdexcept>

namespace seraph::neutral {
namespace {
constexpr std::string_view me="ff8-stocks";
constexpr std::size_t held_=32;

class Ff8Stocks final:public Provider,public StockPile {
public:
    explicit Ff8Stocks(const Tables& tables):StockPile("magic",tables.table("magic").rows){
        const auto& column=reads(tables,me,"starting_characters","spells");
        for(std::size_t row=0;row<tables.table("characters").rows;++row){
            if(column.listSize(row)!=2*held_)throw std::runtime_error("The module's table \"starting_characters\" has a row whose \"spells\" is not 32 pairs.");
            std::vector<HeldSpell> all(held_);
            for(std::size_t k=0;k<held_;++k)if(const int spell=int(column.listValue(row,2*k)),many=int(column.listValue(row,2*k+1));spell&&many){ // number 0 is none
                if(std::size_t(spell)>=tables.table("magic").rows)throw std::runtime_error("The module's table \"starting_characters\" holds a spell that is not there.");
                all[k]={spell,many};
            }
            first_.push_back(std::move(all));
        }
    }
    void meet(const Doors& doors) override {connect(doors.junction);}
    void begin(Character& c) const override {
        if(c.row<0||std::size_t(c.row)>=first_.size())throw std::logic_error("ff8-stocks: no such character");
        c.heldSpells=first_[std::size_t(c.row)];
    }
    void stage(const Character& c,Stage& s) const override {
        SpellList list;
        list.name="magic";list.table=table();
        for(const auto& h:c.heldSpells){
            if(h.spell<0){list.places.emplace_back();continue;}
            Spell one;one.number=h.spell;one.held=h.count;
            list.places.emplace_back(one);
        }
        s.abilities.lists.push_back(std::move(list));
    }
    const StocksDoor* stocks() const override {return this;}

private:
    std::vector<std::vector<HeldSpell>> first_;
};
}
std::unique_ptr<Provider> makeFf8Stocks(const Tables& tables){return std::make_unique<Ff8Stocks>(tables);}
}
