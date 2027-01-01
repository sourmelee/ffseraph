// Final Fantasy Dimensions: what its shops sell and what they pay.
//
// Equal, case for case, to FFOracle's reference (ffd/shops/model.py, checked
// against the original program; docs/formats/shops.md). There are shops for
// things and shops for magic: a spell that is bought is known to everybody
// who carries the bag in use, once and for good. A shop has no number in the
// game, only a list in the script that opens it; the table `shops` has every
// such list once.
#include "shops.h"
#include <algorithm>
#include <stdexcept>

namespace seraph::neutral {
namespace {
constexpr std::string_view me="ffd-shops";
constexpr std::uint32_t mostGil=99999999;

class FfdShops final:public Provider,public ShopsDoor {
public:
    explicit FfdShops(const Tables& t):name_(reads(t,me,"shops","name")),place_(reads(t,me,"shops","place")),
        price_(reads(t,me,"items","price")),flags_(reads(t,me,"items","item_flags")),spellPrice_(reads(t,me,"magic","price")) {
        const auto& magic=reads(t,me,"shops","magic");
        const auto& goods=reads(t,me,"shops","goods");
        for(std::size_t shop=0;shop<t.table("shops").rows;++shop){
            goods_.emplace_back();
            const bool spells=magic.number(shop)!=0;
            for(std::size_t k=0;k<goods.listSize(shop);++k){
                const int number=int(goods.listValue(shop,k));
                if(std::size_t(number)>=(spells?t.table("magic").rows:t.table("items").rows))throw std::runtime_error("The module's table \"shops\" sells something that is not there.");
                goods_.back().push_back({false,number,-1,spells});
            }
        }
    }
    void meet(const Doors& doors) override {
        bag_=doors.bag;
        if(!bag_)throw std::runtime_error("This game's rules do not fit together: ffd-shops needs the door items, which no provider of the ruleset offers.");
    }
    const ShopsDoor* shops() const override {return this;}

    std::size_t count() const override {return goods_.size();}
    std::string name(std::size_t shop) const override {return name_.text(shop);}
    std::string place(std::size_t shop) const override {return place_.text(shop);}
    const std::vector<Good>& goods(std::size_t shop) const override {return goods_.at(shop);}
    std::uint32_t price(const Good& good) const override {return std::uint32_t((good.spell?spellPrice_:price_).number(std::size_t(good.number)));}
    int most(const Game& game,const Good& good) const override {
        const auto each=price(good);
        int room=0;
        if(good.spell)room=std::size_t(good.number)<game.together.spells.size()&&!game.together.spells[std::size_t(good.number)]?1:0;
        else if(const auto* kind=bag_->kindOf(good.number))room=std::max(0,kind->most-bag_->count(game,good.number));
        return each?int(std::min<std::int64_t>(room,game.gil/each)):room;
    }
    long long worth(int number) const override {
        if(!bag_->kindOf(number)||std::size_t(number)>=price_.numbers.size())return -1;
        return ffd::shopPays(int(price_.number(std::size_t(number))),unsigned(flags_.number(std::size_t(number))));
    }
    long long worth(const Stone&) const override {return -1;}
    std::uint32_t purse() const override {return mostGil;}
private:
    const Column &name_,&place_,&price_,&flags_,&spellPrice_;
    std::vector<std::vector<Good>> goods_;
    const BagDoor* bag_=nullptr;
};
}
std::unique_ptr<Provider> makeFfdShops(const Tables& tables){return std::make_unique<FfdShops>(tables);}
}
