// Final Fantasy Dimensions: the parties the story leads in turn, and their
// bags.
//
// The game has three parties of eight places and three bags: the Warriors of
// Light with one, those of Darkness with another, and a third of each for
// what somebody remembers. Five fight, whoever stands behind them goes along
// and is asked, healed and dressed like the rest. A bag has its own gil, and
// what is learned with it everybody knows who carries it. When the parties
// come together all of it goes into the first bag. The rules are in rules.h
// and equal the original's; here they are put on the core's game and the
// module's tables. Which party is led and which bag is carried is
// core/parties.h.
//
// The table `parties` has a row for each: what it is called, who stands
// where when both set out on the story's first chapter, who of them stands in the
// back row, and which bag goes with it.
//
// Not here: when any of this happens. That is the story's.
#include "parties.h"
#include "rules.h"
#include "../../core/parties.h"
#include <algorithm>
#include <stdexcept>
#include <string>

namespace seraph::neutral {
namespace {
constexpr std::string_view me="ffd-parties";
constexpr std::size_t bagCount=3;

class FfdParties final:public Provider,public PartiesDoor {
public:
    explicit FfdParties(const Tables& t):members_(reads(t,me,"parties","members")),back_(reads(t,me,"parties","back")),many_(t.table("parties").rows){
        reads(t,me,"parties","name"); // what each is called where a party can be chosen
        const auto people=t.table("characters").rows;
        if(!many_)throw std::runtime_error("The module's table \"parties\" is empty.");
        for(std::size_t row=0;row<many_;++row){
            std::vector<int> there;
            for(std::size_t i=0;i<members_.listSize(row);++i){
                const auto who=members_.listValue(row,i);
                if(who<-1||who>=std::int64_t(people)||(who>=0&&std::find(there.begin(),there.end(),int(who))!=there.end()))
                    throw std::runtime_error("The module's table \"parties\" has somebody twice, or who is no character, in row "+std::to_string(row)+".");
                there.push_back(int(who));
            }
            if(back_.listSize(row)!=there.size())throw std::runtime_error("The module's table \"parties\" does not say of everybody in which row they stand, in row "+std::to_string(row)+".");
        }
        things_.resize(t.table("items").rows);
        const auto fill=[&](std::string_view column,int ffdparty::Thing::* at){
            const auto& c=reads(t,me,"items",column);
            for(std::size_t i=0;i<things_.size();++i)things_[i].*at=int(c.number(i));
        };
        fill("item_type",&ffdparty::Thing::kind);fill("use_category",&ffdparty::Thing::use);fill("use_flags",&ffdparty::Thing::marks);
        fill("primary_stat",&ffdparty::Thing::first);fill("accuracy",&ffdparty::Thing::second);
    }
    void meet(const Doors& doors) override {
        bag_=doors.bag;
        if(!bag_)throw std::runtime_error("This game's rules do not fit together: ffd-parties needs the door items, which no provider of the ruleset offers.");
    }
    void begin(Game& game) const override {
        const auto places=game.party.size();
        game.parties.assign(many_,std::vector<int>(places,-1));
        for(std::size_t row=0;row<many_;++row)for(std::size_t i=0;i<members_.listSize(row);++i){
            if(i>=places)throw std::runtime_error("The module's table \"parties\" has more members in row "+std::to_string(row)+" than its party has places.");
            const int who=int(members_.listValue(row,i));
            game.parties[row][i]=who;
            if(who>=0&&std::size_t(who)<game.characters.size())game.characters[std::size_t(who)].back=back_.listValue(row,i)!=0;
        }
        game.led=game.carried=0;
        game.party=std::move(game.parties[0]);
        game.parties[0].clear();
        const auto known=[&]{Known k;if(!game.characters.empty()){k.abilities.assign(game.characters[0].abilities.size(),false);k.spells.assign(game.characters[0].spells.size(),false);}return k;};
        game.packs.assign(bagCount,Pack{});
        for(std::size_t i=1;i<bagCount;++i){game.packs[i].bag.assign(bag_->places(),BagPlace{});game.packs[i].together=known();}
        game.together=known();
        tell(game);
    }
    const PartiesDoor* parties() const override {return this;}

    std::string_view table() const override {return "parties";}
    std::size_t many() const override {return many_;}
    std::size_t bags() const override {return bagCount;}
    void lineUp(Game& game,const std::vector<Stand>& line) const override {
        auto members=those(game);
        std::vector<std::pair<int,int>> all;
        for(const auto& one:line)all.emplace_back(one.who,one.back>=0||one.who<0?std::max(0,one.back):members.at(std::size_t(one.who)).row);
        ffdparty::lineUp(game.party,members,all);
        keep(game,members);
    }
    bool join(Game& game,Stand one,int place,bool insists) const override {
        if(one.who<0||std::size_t(one.who)>=game.characters.size()||place>=int(game.party.size()))throw std::logic_error("join: nobody, or no such place");
        auto members=those(game);
        ffdparty::join(game.party,members,{one.who,true,one.back<0,one.back,place>=0,std::max(0,place),insists});
        keep(game,members);
        return ffdparty::placeOf(game.party,one.who)>=0;
    }
    void leave(Game& game,int who) const override {
        auto members=those(game);
        ffdparty::Coming goes;
        goes.who=who;goes.comes=false;
        ffdparty::join(game.party,members,goes);
        keep(game,members);
    }
    void unite(Game& game) const override {
        carry(game,0);
        std::array<ffdparty::Counts,bagCount> counts;
        const auto count=[&](const std::vector<BagPlace>& bag,ffdparty::Counts& to){
            to.assign(things_.size(),0);
            for(const auto& place:bag)if(place.number>=0)to.at(row(place.number))=place.count;
        };
        count(game.bag,counts[0]);
        for(std::size_t i=1;i<bagCount;++i)count(game.packs[i].bag,counts[i]);
        game.gil=std::uint32_t(ffdparty::together(int(game.gil),int(game.packs[1].gil),int(game.packs[2].gil)));
        ffdparty::merge(counts,things_);
        const auto order=ffdparty::arranged(counts[0],things_);
        std::fill(game.bag.begin(),game.bag.end(),BagPlace{});
        for(std::size_t i=0;i<order.size();++i)game.bag.at(i)={bag_->number("items",order[i]),counts[0][std::size_t(order[i])]};
        const auto add=[](std::vector<bool>& to,std::vector<bool>& from){
            for(std::size_t i=0;i<to.size()&&i<from.size();++i)if(from[i]){to[i]=true;from[i]=false;}
        };
        for(std::size_t i=1;i<bagCount;++i){
            auto& pack=game.packs[i];
            std::fill(pack.bag.begin(),pack.bag.end(),BagPlace{});
            pack.gil=0;
            add(game.together.abilities,pack.together.abilities);add(game.together.spells,pack.together.spells);
        }
        tell(game);
    }
private:
    std::size_t row(int number) const { // of the table `items`, of a thing in the bag
        const auto* kind=bag_->kindOf(number);
        if(!kind||kind->table!="items")throw std::runtime_error("The bag holds something that is no row of the module's table \"items\".");
        return std::size_t(number-kind->first);
    }
    // Who has no HP is down: the original's own mark for that is made from it and never kept.
    static ffdparty::Members those(const Game& game){
        ffdparty::Members out;
        for(const auto& c:game.characters)out.push_back({c.hp,(std::uint32_t(c.mood)&~std::uint32_t(ffdparty::down))|(c.hp?0U:std::uint32_t(ffdparty::down)),c.back?1:0});
        return out;
    }
    static void keep(Game& game,const ffdparty::Members& members){
        for(std::size_t i=0;i<members.size();++i){
            auto& c=game.characters[i];
            c.hp=members[i].hp;c.mood=int(members[i].states&~std::uint32_t(ffdparty::down));c.back=members[i].row!=0;
        }
    }
    const Column &members_,&back_;
    std::size_t many_;
    std::vector<ffdparty::Thing> things_;
    const BagDoor* bag_=nullptr;
};
}
std::unique_ptr<Provider> makeFfdParties(const Tables& tables){return std::make_unique<FfdParties>(tables);}
}
