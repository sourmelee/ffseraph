// Final Fantasy VII: what its shops sell and what they pay.
//
// Equal, case for case, to FFSentinel tools/ff7_shops.py, read from the
// game's own program (SHOPMENU.MNU 801D1CC4 and what it calls). Two things
// are not that game's: a stone sold with the purse full does not make the
// gil begin again at nothing, and ten more at a time may make it all that
// can be carried (there it stops one short of it).
#include "shops.h"
#include <algorithm>
#include <map>
#include <stdexcept>

namespace seraph::neutral {
namespace {
constexpr std::string_view me="ff7-shops";
constexpr int notSold=1;                // bit of `not_allowed`
constexpr std::uint32_t learned=0xFFFFFF; // the points of a Materia that has learned everything
constexpr int finished=70;              // how many times its price such a one fetches

class Ff7Shops final:public Provider,public ShopsDoor {
public:
    explicit Ff7Shops(const Tables& t):name_(reads(t,me,"shops","name")),place_(reads(t,me,"shops","place")),
        price_(reads(t,me,"prices","price")),stonePrice_(reads(t,me,"materia_prices","price")),gil_(reads(t,me,"new_game","gil")),
        prices_(t.table("prices").rows),stonePrices_(t.table("materia_prices").rows){
        const auto& stones=reads(t,me,"shops","stones");
        const auto& goods=reads(t,me,"shops","goods");
        for(const char* table:{"items","weapons","armour","accessories"})notAllowed_[table]=&reads(t,me,table,"not_allowed");
        for(std::size_t shop=0;shop<t.table("shops").rows;++shop){
            goods_.emplace_back();
            if(stones.listSize(shop)!=goods.listSize(shop))throw std::runtime_error("The module's table \"shops\" has a row whose lists are not equally long.");
            for(std::size_t k=0;k<goods.listSize(shop);++k){
                const Good good{stones.listValue(shop,k)!=0,int(goods.listValue(shop,k))};
                if(std::size_t(good.number)>=(good.stone?stonePrices_:prices_))throw std::runtime_error("The module's table \"shops\" sells something that has no price.");
                goods_.back().push_back(good);
            }
        }
    }
    void meet(const Doors& doors) override {
        bag_=doors.bag;equipment_=doors.equipment;
        if(!bag_)throw std::runtime_error("This game's rules do not fit together: ff7-shops needs the door items, which no provider of the ruleset offers.");
    }
    void begin(Game& game) const override {game.gil=std::uint32_t(gil_.number(0));}
    const ShopsDoor* shops() const override {return this;}

    std::size_t count() const override {return goods_.size();}
    std::string name(std::size_t shop) const override {return name_.text(shop);}
    std::string place(std::size_t shop) const override {return place_.text(shop);}
    const std::vector<Good>& goods(std::size_t shop) const override {return goods_.at(shop);}
    std::uint32_t price(const Good& good) const override {return std::uint32_t((good.stone?stonePrice_:price_).number(std::size_t(good.number)));}
    int most(const Game& game,const Good& good) const override {
        const auto each=price(good);
        if(good.stone)return each<=game.gil&&std::any_of(game.stock.begin(),game.stock.end(),[](const Stone& s){return s.kind<0;}); // one at a time
        const auto* kind=bag_->kindOf(good.number);
        if(!kind)return 0;
        int room=kind->most-bag_->count(game,good.number);
        // Those that the characters the player knows wear count as carried.
        if(equipment_)for(std::size_t place=0;place<equipment_->places().size();++place)if(equipment_->places()[place].table==kind->table)
            for(std::size_t who=0;who<game.characters.size();++who)
                if(game.known[who]&&game.characters[who].worn[place]==good.number-kind->first)--room;
        return each?int(std::min<std::int64_t>(std::max(0,room),game.gil/each)):std::max(0,room);
    }
    long long worth(int number) const override {
        const auto* kind=bag_->kindOf(number);
        if(!kind||std::size_t(number)>=prices_)return -1;
        const auto at=notAllowed_.find(kind->table);
        if(at!=notAllowed_.end()&&(at->second->number(std::size_t(number-kind->first))&notSold))return -1;
        return price_.number(std::size_t(number))/2;
    }
    long long worth(const Stone& stone) const override {
        const auto price=stonePrice_.number(std::size_t(stone.kind));
        return price==1?1:stone.points==learned?price*finished:(long long)stone.points;
    }
private:
    const Column &name_,&place_,&price_,&stonePrice_,&gil_;
    std::size_t prices_,stonePrices_;
    std::map<std::string,const Column*,std::less<>> notAllowed_;
    std::vector<std::vector<Good>> goods_;
    const BagDoor* bag_=nullptr;
    const EquipmentDoor* equipment_=nullptr;
};
}
std::unique_ptr<Provider> makeFf7Shops(const Tables& tables){return std::make_unique<Ff7Shops>(tables);}
}
