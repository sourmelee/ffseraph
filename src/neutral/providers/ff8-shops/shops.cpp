// Final Fantasy VIII: what its shops sell and what they pay, and the three
// abilities of guardians that change it: Haggle, Sell-High and Familiar.
//
// Equal, case for case, to FFSentinel tools/ff8_trade.py (price, worth,
// on_sale, most_bought), read from the game's own menushop: 801E6ACC,
// 801E6C3C and case 0Bh of 801E5E90.
#include "shops.h"
#include <algorithm>
#include <stdexcept>

namespace seraph::neutral {
namespace {
constexpr std::string_view me="ff8-shops";
constexpr int haggle=92,sellHigh=93,familiar=94; // rows of the table `abilities`: the first three a guardian learns for the party
constexpr int shownFrom=0x80;                    // what stands in a shop has a mark above that; Familiar adds 256
constexpr std::uint32_t purseMost=99999999;
constexpr std::size_t gilAt=44;                  // of `new_game.rest`, four bytes

class Ff8Shops final:public Provider,public ShopsDoor {
public:
    explicit Ff8Shops(const Tables& t):name_(reads(t,me,"shops","name")),dream_(reads(t,me,"shops","dream")),price_(reads(t,me,"items","price")),worth_(reads(t,me,"items","worth")),
        rest_(reads(t,me,"new_game","rest")),items_(t.table("items").rows){
        const auto &goods=reads(t,me,"shops","goods"),&marks=reads(t,me,"shops","marks");
        for(std::size_t shop=0;shop<t.table("shops").rows;++shop){
            goods_.emplace_back();
            if(goods.listSize(shop)!=marks.listSize(shop))throw std::runtime_error("The module's table \"shops\" has a row whose lists are not equally long.");
            for(std::size_t k=0;k<goods.listSize(shop);++k){
                if(std::size_t(goods.listValue(shop,k))>=items_)throw std::runtime_error("The module's table \"shops\" sells something that is not in \"items\".");
                goods_.back().push_back({int(goods.listValue(shop,k)),int(marks.listValue(shop,k))});
            }
        }
        if(t.table("new_game").rows<1||rest_.listSize(0)<gilAt+4)throw std::runtime_error("The module's table \"new_game\" does not say how much gil there is.");
    }
    void meet(const Doors& doors) override {
        bag_=doors.bag;guardians_=doors.guardians;
        if(!bag_||!guardians_)throw std::runtime_error("This game's rules do not fit together: ff8-shops needs a bag and guardians.");
    }
    void begin(Game& game) const override {
        game.gil=0;
        for(std::size_t i=0;i<4;++i)game.gil|=std::uint32_t(rest_.listValue(0,gilAt+i))<<8*i;
    }
    const ShopsDoor* shops() const override {return this;}

    std::size_t count() const override {return goods_.size();}
    std::string name(std::size_t shop) const override {return name_.text(shop);}
    std::string place(std::size_t) const override {return {};} // the name says it
    // Without what only Familiar brings, and at the plain price.
    const std::vector<Good>& goods(std::size_t shop) const override {
        if(plain_.empty())for(std::size_t i=0;i<goods_.size();++i)plain_.push_back(shown(i,0));
        return plain_.at(shop);
    }
    std::uint32_t price(const Good& good) const override {return asked(good,false);}
    long long worth(int number) const override {return paid(number,false);}
    long long worth(const Stone&) const override {return -1;}
    std::vector<Good> goods(const Game& game,std::size_t shop) const override {return shown(shop,knows(game,familiar)?256:0);}
    std::uint32_t price(const Game& game,const Good& good) const override {return asked(good,knows(game,haggle));}
    long long worth(const Game& game,int number) const override {return paid(number,knows(game,sellHigh));}
    int most(const Game& game,const Good& good) const override {
        const auto* kind=bag_->kindOf(good.number);
        const auto each=price(game,good);
        if(!kind||game.gil<each)return 0;
        return int(std::min<std::int64_t>(game.gil/each,std::max(0,kind->most-bag_->count(game,good.number))));
    }
    // A shop of the dream comes only to the party of the dream, which this module does not have.
    bool calls(const Game& game,std::size_t shop) const override {return ShopsDoor::calls(game,shop)&&!dream_.number(shop);}
    std::uint32_t purse() const override {return purseMost;}
private:
    struct Marked {int item=0,mark=0;};
    bool knows(const Game& game,int ability) const {return levelOfKnowing(*guardians_,game,ability)>0;}
    std::vector<Good> shown(std::size_t shop,int more) const {
        std::vector<Good> out;
        for(const auto& [item,mark]:goods_.at(shop))if(item&&more+mark>shownFrom)out.push_back({false,bag_->number("items",item)});
        return out;
    }
    // The row of `items` a number of the bag is, -1 none.
    int item(int number) const {const auto* kind=bag_->kindOf(number);return kind&&kind->table=="items"&&std::size_t(number-kind->first)<items_?number-kind->first:-1;}
    std::uint32_t asked(const Good& good,bool less) const {
        const int row=item(good.number);
        if(row<0)throw std::logic_error("ff8-shops: no item");
        const auto word=std::uint32_t(price_.number(std::size_t(row)));
        return std::max<std::uint32_t>(1,less?word*15/2:word*10);
    }
    long long paid(int number,bool more) const {
        const int row=item(number);
        if(row<0)return -1;
        const auto whole=(long long)price_.number(std::size_t(row))*(worth_.number(std::size_t(row))&0xFF);
        return std::max(1LL,more?whole*30/40:whole*10/20);
    }
    const Column &name_,&dream_,&price_,&worth_,&rest_;
    std::size_t items_;
    std::vector<std::vector<Marked>> goods_;
    mutable std::vector<std::vector<Good>> plain_;
    const BagDoor* bag_=nullptr;
    const GuardiansDoor* guardians_=nullptr;
};
}
std::unique_ptr<Provider> makeFf8Shops(const Tables& tables){return std::make_unique<Ff8Shops>(tables);}
}
