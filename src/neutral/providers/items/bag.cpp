// The bag of a game module (provider `items`, door `items`): a place for
// every number the module's table `bag` names, and of one number as many as
// that table allows. Which tables' rows lie in the bag and under which
// numbers is the module's own: Final Fantasy VII counts items, weapons,
// armour and accessories in one row of numbers; another game brings another
// table. A new game's bag is the table `starting_bag`.
//
// Equal to FFSentinel's tools/module_vectors.py (Bag) on the vectors.
#include "bag.h"
#include <algorithm>
#include <stdexcept>

namespace seraph::neutral {
namespace {
constexpr std::string_view me="items";

class Items final:public Provider,public BagDoor {
public:
    explicit Items(const Tables& t):
        slot_(reads(t,me,"starting_bag","slot")),number_(reads(t,me,"starting_bag","number")),count_(reads(t,me,"starting_bag","count")),
        starts_(t.table("starting_bag").rows){
        const auto& table=reads(t,me,"bag","table");
        const auto& first=reads(t,me,"bag","first");
        const auto& many=reads(t,me,"bag","many");
        const auto& most=reads(t,me,"bag","most");
        for(std::size_t row=0;row<t.table("bag").rows;++row)
            kinds_.push_back({table.text(row),int(first.number(row)),int(many.number(row)),int(most.number(row))});
        auto sorted=kinds_;
        std::sort(sorted.begin(),sorted.end(),[](const BagKind& a,const BagKind& b){return a.first<b.first;});
        int at=0;
        for(const auto& kind:sorted){
            const auto* things=t.find(kind.table);
            if(!things||things->rows<std::size_t(kind.many))
                throw std::runtime_error("The bag names "+std::to_string(kind.many)+" rows of the table \""+kind.table+"\", which has not got them.");
            if(kind.first<at||kind.many<=0||kind.most<=0)
                throw std::runtime_error("The numbers of \""+kind.table+"\" in the bag overlap those before, or it has none, or none may be held.");
            at=kind.first+kind.many;
            places_+=std::size_t(kind.many);
        }
        // A new game's bag must be one this bag can hold.
        Game probe;
        fill(probe);
    }
    void begin(Game& game) const override {fill(game);}
    const BagDoor* bag() const override {return this;}

    const std::vector<BagKind>& kinds() const override {return kinds_;}
    std::size_t places() const override {return places_;}
    const BagKind* kindOf(int number) const override {
        for(const auto& kind:kinds_)if(number>=kind.first&&number<kind.first+kind.many)return &kind;
        return nullptr;
    }
    int number(std::string_view table,int row) const override {
        for(const auto& kind:kinds_)if(kind.table==table&&row>=0&&row<kind.many)return kind.first+row;
        return -1;
    }
    int count(const Game& game,int number) const override {
        for(const auto& place:game.bag)if(place.number==number)return place.count;
        return 0;
    }
    // Onto what is there of that number, else into the first empty place; never more than the most. Says how many went in.
    int add(Game& game,int number,int count) const override {
        const auto* kind=kindOf(number);
        if(!kind||count<=0)return 0;
        auto at=std::find_if(game.bag.begin(),game.bag.end(),[&](const BagPlace& p){return p.number==number;});
        if(at==game.bag.end()){
            at=std::find_if(game.bag.begin(),game.bag.end(),[](const BagPlace& p){return p.number<0;});
            if(at==game.bag.end())return 0;
            *at={number,0};
        }
        const int took=std::min(count,kind->most-at->count);
        at->count+=took;
        return took;
    }
    // All of them or none; a place left with nothing is empty.
    int take(Game& game,int number,int count) const override {
        const auto at=std::find_if(game.bag.begin(),game.bag.end(),[&](const BagPlace& p){return p.number==number;});
        if(at==game.bag.end()||count<=0||at->count<count)return 0;
        at->count-=count;
        if(at->count==0)*at=BagPlace{};
        return count;
    }
private:
    void fill(Game& game) const {
        game.bag.assign(places_,BagPlace{});
        for(std::size_t row=0;row<starts_;++row){
            const auto slot=std::size_t(slot_.number(row));
            const int number=int(number_.number(row)),count=int(count_.number(row));
            const auto* kind=kindOf(number);
            if(slot>=places_||game.bag[slot].number>=0||!kind||count<=0||count>kind->most||this->count(game,number)>0)
                throw std::runtime_error("The bag of a new game is wrong at place "+std::to_string(slot)+".");
            game.bag[slot]={number,count};
        }
    }
    const Column &slot_,&number_,&count_;
    std::size_t starts_,places_=0;
    std::vector<BagKind> kinds_;
};
}
std::unique_ptr<Provider> makeItems(const Tables& tables){return std::make_unique<Items>(tables);}
}
