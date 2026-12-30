// Final Fantasy IX: a battle.
//
// The rules are the battle program's (folder 0, file 11), read routine by
// routine; each file beside this one says which. FFSentinel's reference rules
// run beside the program itself and are equal case by case, and
// tools/ff9_battle_bench.py lets the program fight whole battles that these
// rules fight again (docs/MODULES.md). What only pictures need of the original
// is not here: how long a movement takes, cameras, sounds, how large a
// monster stands there.
#include "battle.h"
#include "fight.h"
#include <algorithm>
#include <stdexcept>

namespace seraph::neutral {
namespace {
constexpr std::string_view me="ff9-battle";
class Ff9Battle final:public Provider,public ActionsDoor {
public:
    explicit Ff9Battle(const Tables& tables):book_(tables),row_(reads(tables,me,"starting_characters","row")),starts_(tables.table("starting_characters").rows){}
    void begin(Character& c) const override {if(c.row>=0&&std::size_t(c.row)<starts_)c.back=!row_.number(std::size_t(c.row));}
    void begin(Game& game) const override {game.shared.assign(2048,0);} // what the scripts of battles leave each other, and maps will
    void bind(const ValueList& values) override {
        const auto at=[&](std::string_view name){return std::size_t(values.need(name,me));};
        book_.value={at("speed"),at("strength"),at("magic"),at("spirit"),at("attack"),at("defence"),at("evade"),at("magic_defence"),at("magic_evade"),at("hp"),at("mp")};
    }
    void meet(const Doors& doors) override {
        doors_={doors.time,doors.minds,doors.trance,doors.bag,doors.levels,doors.abilities};
        const auto need=[](const void* door,const char* name){if(!door)throw std::runtime_error("The battles of this ruleset need a provider for the door \""+std::string(name)+"\", and none is there.");};
        need(doors.time,"time");need(doors.minds,"minds");need(doors.bag,"items");
    }
    const ActionsDoor* actions() const override {return this;}

    std::size_t battles() const override {return book_.meetings.size();}
    std::string about(std::size_t battle) const override { // everybody who can wait there, each name once
        std::string out;
        for(const int row:book_.meetings.at(battle).kinds){
            const auto& name=book_.beasts[std::size_t(row)].name;
            if(name.empty()||(", "+out+", ").find(", "+name+", ")!=std::string::npos)continue;
            if(!out.empty())out+=", ";
            out+=name;
        }
        return out;
    }
    std::vector<int> waiting(std::size_t battle) const override {return book_.meetings.at(battle).kinds;}
    bool rows() const override {return true;}
    int ground(std::size_t battle) const override {return book_.meetings.at(battle).ground;}
    std::unique_ptr<Battle> begin(const Game& game,const std::vector<Worth>& worths,std::size_t battle,std::uint32_t chance,int speed) const override {
        if(battle>=book_.meetings.size()||book_.meetings[battle].groups.empty())throw std::runtime_error("Nobody waits in battle "+std::to_string(battle)+".");
        if(!doors_.minds->beside(int(battle),{}))throw std::runtime_error("The module has no script for battle "+std::to_string(battle)+".");
        return std::make_unique<ff9::Fight>(book_,doors_,game,worths,battle,chance,speed);
    }
private:
    ff9::Book book_;
    ff9::Doors9 doors_;
    const Column& row_;
    std::size_t starts_;
};
}
std::unique_ptr<Provider> makeFf9Battle(const Tables& tables){return std::make_unique<Ff9Battle>(tables);}
}
