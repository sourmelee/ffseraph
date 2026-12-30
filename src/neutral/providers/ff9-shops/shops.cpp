// Final Fantasy IX: its shops. Forty numbers: those below 32 sell what their
// row of `shops` names, from 32 on they make a thing out of two others
// (synthesis) and buy nothing. A thing sold fetches half its price, and there
// is nothing they do not take.
//
// Equal, case for case, to FFSentinel tools/ff9_shops.py, read from the
// game's shop program (0/60: 801F5D98, 801F57C8, 801F7250, 801F6F00, 801F8224,
// 801F51B8) and the bag of its main program (80027D84, 80027E5C).
#include "shops.h"
#include <algorithm>
#include <array>
#include <stdexcept>

namespace seraph::neutral {
namespace {
constexpr std::string_view me="ff9-shops";
constexpr std::size_t numbers=40,firstMade=32,mostLines=32;
constexpr int nothing=255;
constexpr std::uint32_t purseMost=9999999;
constexpr std::array<std::string_view,5> comparedBy{"attack","magic_defence","evade","defence",""}; // for weapon, head, wrist, body; an add-on is compared by nothing (801F42A8)
constexpr std::array<int,5> kindOf{0x80,0x20,0x40,0x10,0x08};                                       // the bit of an item's `kind` for each place (80028014)

class Ff9Shops final:public Provider,public ShopsDoor {
public:
    explicit Ff9Shops(const Tables& t):name_(reads(t,me,"shop_names","name")),place_(reads(t,me,"shop_names","place")),price_(reads(t,me,"items","price")),kind_(reads(t,me,"items","kind")),
        cost_(reads(t,me,"synthesis","price")),gil_(reads(t,me,"new_game","gil")),items_(t.table("items").rows){
        const auto& sells=reads(t,me,"shops","sells");
        const auto &from=reads(t,me,"synthesis","from"),&makes=reads(t,me,"synthesis","makes"),&shops=reads(t,me,"synthesis","shops");
        if(t.table("shop_names").rows!=numbers||t.table("shops").rows>firstMade||t.table("new_game").rows<1)
            throw std::runtime_error("The module's tables of shops are not as long as Final Fantasy IX has them: 40 names, at most 32 shops.");
        const auto item=[&](long long row){
            if(row<0||std::size_t(row)>=items_)throw std::runtime_error("The module's shops name item "+std::to_string(row)+", which is not in \"items\".");
            return int(row);
        };
        goods_.resize(numbers);
        for(std::size_t shop=0;shop<t.table("shops").rows;++shop)
            for(std::size_t k=0;k<sells.listSize(shop)&&k<mostLines&&sells.listValue(shop,k)!=nothing;++k)goods_[shop].push_back({false,item(sells.listValue(shop,k))});
        for(std::size_t row=0;row<t.table("synthesis").rows;++row){
            takes_.emplace_back();
            for(std::size_t k=0;k<from.listSize(row);++k){
                if(from.listValue(row,k)==nothing)continue;
                const int one=item(from.listValue(row,k));
                const auto same=std::find_if(takes_[row].begin(),takes_[row].end(),[&](const Part& p){return p.number==one;}); // the same twice is two of it
                if(same==takes_[row].end())takes_[row].push_back({one,1});else ++same->count;
            }
            if(makes.number(row)==nothing)continue;
            for(std::size_t shop=firstMade;shop<numbers;++shop)
                if((shops.number(row)>>(shop-firstMade)&1)&&goods_[shop].size()<mostLines)goods_[shop].push_back({false,item(makes.number(row)),int(row)});
        }
    }
    void bind(const ValueList& values) override {
        for(std::size_t i=0;i<comparedBy.size();++i)compares_[i]=comparedBy[i].empty()?-1:values.need(comparedBy[i],me);
    }
    void meet(const Doors& doors) override {
        bag_=doors.bag;
        if(!bag_)throw std::runtime_error("This game's rules do not fit together: ff9-shops needs the door items, which no provider of the ruleset offers.");
        for(auto& shop:goods_)for(auto& good:shop){
            const int row=good.number;
            good.number=bag_->number("items",row);
            if(good.number<0)throw std::runtime_error("The module's shops name item "+std::to_string(row)+", which does not lie in the bag.");
        }
    }
    void begin(Game& game) const override {game.gil=std::uint32_t(gil_.number(0));}
    const ShopsDoor* shops() const override {return this;}

    std::size_t count() const override {return numbers;}
    std::string name(std::size_t shop) const override {return name_.text(shop);}
    std::string place(std::size_t shop) const override {return place_.text(shop);}
    bool there(std::size_t shop) const override {return !goods_.at(shop).empty();} // nothing in the game opens the two that are empty
    bool makes(std::size_t shop) const override {return shop>=firstMade;}
    const std::vector<Good>& goods(std::size_t shop) const override {return goods_.at(shop);}
    std::uint32_t price(const Good& good) const override {return std::uint32_t(good.recipe>=0?cost_.number(std::size_t(good.recipe)):price_.number(item(good.number)));}
    std::vector<Part> takes(const Good& good) const override {
        if(good.recipe<0)return {};
        auto parts=takes_.at(std::size_t(good.recipe));
        for(auto& part:parts)part.number=bag_->number("items",part.number);
        return parts;
    }
    // Ninety-nine of a thing; what is worn is counted for itself. And as often as what it takes lies in the bag.
    int most(const Game& game,const Good& good) const override {
        const auto* kind=bag_->kindOf(good.number);
        const auto each=price(good);
        if(!kind||each>game.gil)return 0;
        std::int64_t many=std::max(0,kind->most-bag_->count(game,good.number));
        if(each)many=std::min<std::int64_t>(many,game.gil/each);
        for(const auto& part:takes(good))many=std::min<std::int64_t>(many,bag_->count(game,part.number)/part.count);
        return int(many);
    }
    bool ready(const Game& game,const Good& good) const override {return most(game,good)>0;}
    long long worth(int number) const override {return bag_->kindOf(number)?price_.number(item(number))/2:-1;}
    long long worth(const Stone&) const override {return -1;}
    std::uint32_t purse() const override {return purseMost;}
    int compares(const Good& good) const override {
        const auto kind=kind_.number(item(good.number));
        for(std::size_t i=0;i<kindOf.size();++i)if(kind&kindOf[i])return compares_[i];
        return -1;
    }
private:
    std::size_t item(int number) const {
        const auto* kind=bag_->kindOf(number);
        if(!kind||kind->table!="items")throw std::logic_error("ff9-shops: no item");
        return std::size_t(number-kind->first);
    }
    const Column &name_,&place_,&price_,&kind_,&cost_,&gil_;
    std::size_t items_;
    std::vector<std::vector<Good>> goods_;  // rows of `items` until the bag is met, then its numbers
    std::vector<std::vector<Part>> takes_;  // by row of `synthesis`, rows of `items`
    std::array<int,5> compares_{};
    const BagDoor* bag_=nullptr;
};
}
std::unique_ptr<Provider> makeFf9Shops(const Tables& tables){return std::make_unique<Ff9Shops>(tables);}
}
