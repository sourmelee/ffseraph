// Final Fantasy VIII: the junk shop, where a character's weapon is made into
// another from things of the bag and gil, and the magazines that show how.
//
// Equal, case for case, to FFSentinel tools/ff8_trade.py (weapons_for,
// remodel, magazines), read from the game's own menushop: 801E7E98, 801E7F4C
// and case 0Bh of 801E81A4, and menuitem 801E8AF0.
#include "remodel.h"
#include <algorithm>
#include <stdexcept>

namespace seraph::neutral {
namespace {
constexpr std::string_view me="ff8-remodel";
constexpr int haggle=92;                 // a row of the table `abilities`
constexpr std::size_t designsAt=24;      // of `new_game.rest`, four bytes: a bit for each weapon

class Ff8Remodel final:public Provider,public RemodelDoor {
public:
    explicit Ff8Remodel(const Tables& t):gil_(reads(t,me,"remodel","gil")),whose_(reads(t,me,"weapons","character")),rest_(reads(t,me,"new_game","rest")),
        item_(reads(t,me,"magazines","item")),shown_(reads(t,me,"magazines","weapons")),rows_(t.table("remodel").rows),magazines_(t.table("magazines").rows){
        const auto &items=reads(t,me,"remodel","items"),&counts=reads(t,me,"remodel","counts");
        if(rows_>t.table("weapons").rows)throw std::runtime_error("The module's table \"remodel\" makes weapons that are not there.");
        for(std::size_t row=0;row<rows_;++row){
            if(items.listSize(row)!=counts.listSize(row))throw std::runtime_error("The module's table \"remodel\" has a row whose lists are not equally long.");
            parts_.emplace_back();
            for(std::size_t k=0;k<items.listSize(row);++k)parts_.back().push_back({int(items.listValue(row,k)),int(counts.listValue(row,k))});
        }
        for(std::size_t row=0;row<magazines_;++row)for(std::size_t k=0;k<shown_.listSize(row);++k)
            if(std::size_t(shown_.listValue(row,k))>=rows_)throw std::runtime_error("The module's table \"magazines\" shows a weapon that nobody makes.");
        if(t.table("new_game").rows<1||rest_.listSize(0)<designsAt+4)throw std::runtime_error("The module's table \"new_game\" does not say which weapons are known.");
    }
    void meet(const Doors& doors) override {
        bag_=doors.bag;guardians_=doors.guardians;
        if(!bag_||!guardians_||!doors.equipment)throw std::runtime_error("This game's rules do not fit together: ff8-remodel needs a bag, guardians and something to wear.");
        const auto& places=doors.equipment->places();
        place_=std::size_t(std::find_if(places.begin(),places.end(),[](const Place& p){return p.table=="weapons";})-places.begin());
        if(place_==places.size())throw std::runtime_error("This game's rules do not fit together: ff8-remodel needs weapons to be worn.");
        for(auto& all:parts_)for(auto& part:all)if((part.number=bag_->number("items",part.number))<0)throw std::runtime_error("The module's table \"remodel\" asks for something that is in no bag.");
    }
    void begin(Game& game) const override {
        game.designs.assign(rows_,false);
        for(std::size_t row=0;row<std::min<std::size_t>(rows_,32);++row)game.designs[row]=rest_.listValue(0,designsAt+row/8)>>row%8&1;
    }
    const RemodelDoor* remodel() const override {return this;}

    std::size_t place() const override {return place_;}
    bool serves(int characterRow) const override {
        for(std::size_t row=0;row<rows_;++row)if(whose_.number(row)==characterRow)return true;
        return false;
    }
    const std::vector<Part>& parts(int row) const override {return parts_.at(std::size_t(row));}
    std::uint32_t gil(int row) const override {return std::uint32_t(gil_.number(std::size_t(row)));}
    // The whole price must be there, also when a quarter of it is left off.
    std::uint32_t cost(const Game& game,int row) const override {return levelOfKnowing(*guardians_,game,haggle)>0?std::uint32_t(std::uint64_t(gil(row))*750/1000):gil(row);}
    std::vector<Offer> offers(const Game& game,int character) const override {
        std::vector<Offer> out;
        for(std::size_t row=0;row<rows_;++row)if(whose_.number(row)==game.characters.at(std::size_t(character)).row){
            const bool now=can(game,int(row));
            if(now||game.designs[row])out.push_back({int(row),now});
        }
        return out;
    }
    void learn(Game& game) const override {
        for(std::size_t row=0;row<rows_;++row)for(std::size_t who=0;who<game.characters.size();++who)
            if(game.known[who]&&whose_.number(row)==game.characters[who].row&&can(game,int(row)))game.designs[row]=true;
    }
    std::vector<int> shows(int itemRow) const override {
        std::vector<int> out;
        for(std::size_t row=0;row<magazines_;++row)if(item_.number(row)==itemRow)for(std::size_t k=0;k<shown_.listSize(row);++k)out.push_back(int(shown_.listValue(row,k)));
        return out;
    }
private:
    bool can(const Game& game,int row) const {
        return game.gil>=gil(row)&&std::all_of(parts(row).begin(),parts(row).end(),[&](const Part& part){return bag_->count(game,part.number)>=part.count;});
    }
    const Column &gil_,&whose_,&rest_,&item_,&shown_;
    std::size_t rows_,magazines_,place_=0;
    std::vector<std::vector<Part>> parts_;
    const BagDoor* bag_=nullptr;
    const GuardiansDoor* guardians_=nullptr;
};
}
std::unique_ptr<Provider> makeFf8Remodel(const Tables& tables){return std::make_unique<Ff8Remodel>(tables);}
}
