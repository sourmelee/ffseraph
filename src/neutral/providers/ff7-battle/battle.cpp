// Final Fantasy VII: a battle.
//
// The rules are the game's own programs' (BATINI.X, BATTLE.X, BATRES.X), read
// function by function; each file beside this one says which. They throw the
// same chances in the same order: FFSentinel tools/ff7_battle_bench.py lets
// the game's program and these rules fight the same battles and compares them
// (docs/MODULES.md). What only pictures need of the original is not here: how
// long a movement takes, cameras, sounds.
#include "battle.h"
#include "fight.h"
#include <stdexcept>

namespace seraph::neutral {
namespace {
constexpr std::string_view me="ff7-battle";
class Ff7Battle final:public Provider,public ActionsDoor {
public:
    explicit Ff7Battle(const Tables& tables):book_(tables),row_(reads(tables,me,"starting_characters","row")),starts_(tables.table("starting_characters").rows){}
    void begin(Character& c) const override {if(c.row>=0&&std::size_t(c.row)<starts_)c.back=!(row_.number(std::size_t(c.row))&1);}
    void begin(Game& game) const override {game.shared.assign(256,0);} // what the scripts of battles leave each other, and maps will
    void bind(const ValueList& values) override {
        const auto at=[&](std::string_view name){return std::size_t(values.need(name,me));};
        book_.value={at("strength"),at("dexterity"),at("luck"),at("attack"),at("defence"),at("magic_attack"),at("magic_defence"),at("hp"),at("mp"),at("cover"),at("experience_more")};
    }
    void meet(const Doors& doors) override {
        doors_={doors.time,doors.minds,doors.limit,doors.bag,doors.levels,doors.stones};
        const auto need=[](const void* door,const char* name){if(!door)throw std::runtime_error("The battles of this ruleset need a provider for the door \""+std::string(name)+"\", and none is there.");};
        need(doors.time,"time");need(doors.bag,"items");
    }
    const ActionsDoor* actions() const override {return this;}

    std::size_t battles() const override {return book_.meetings.size();}
    std::string about(std::size_t battle) const override {
        std::string out;
        std::vector<std::pair<int,int>> who; // each once, with how many
        for(const auto& p:book_.meetings.at(battle).places){
            bool there=false;
            for(auto& w:who)if(w.first==p.monster){++w.second;there=true;}
            if(!there)who.push_back({p.monster,1});
        }
        for(const auto& [monster,many]:who)out+=(out.empty()?"":", ")+book_.beasts[std::size_t(monster)].name+(many>1?" x "+std::to_string(many):"");
        return out;
    }
    std::vector<int> waiting(std::size_t battle) const override {
        std::vector<int> out;
        for(const auto& p:book_.meetings.at(battle).places)out.push_back(p.monster);
        return out;
    }
    std::unique_ptr<Battle> begin(const Game& game,const std::vector<Worth>& worths,std::size_t battle,std::uint32_t chance,int speed) const override {
        if(battle>=book_.meetings.size()||book_.meetings[battle].places.empty())throw std::runtime_error("Nobody waits in battle "+std::to_string(battle)+".");
        return std::make_unique<ff7::Fight>(book_,doors_,game,worths,battle,chance,speed);
    }
private:
    ff7::Book book_;
    ff7::Doors7 doors_;
    const Column& row_;
    std::size_t starts_;
};
}
std::unique_ptr<Provider> makeFf7Battle(const Tables& tables){return std::make_unique<Ff7Battle>(tables);}
}
