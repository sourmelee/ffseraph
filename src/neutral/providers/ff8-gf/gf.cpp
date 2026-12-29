// Final Fantasy VIII: the Guardian Forces, their levels and HP, what they
// know and can learn, and with whom they go.
//
// Equal, case for case, to FFSentinel tools/ff8_junction.py (gf_level,
// gf_hp) and tools/ff8_use.py (gf_most, learnable, teach), read from the main
// program: 800216B0, 8002172C, 8002363C, 800369CC, and the menu of items,
// 801E3C1C.
#include "gf.h"
#include <algorithm>
#include <array>
#include <map>
#include <stdexcept>

namespace seraph::neutral {
namespace {
constexpr std::string_view me="ff8-gf";
constexpr int top=100;
constexpr std::size_t listed=21;      // places of a guardian's list
constexpr std::size_t mostKnown=22;   // abilities a page shows, and the most a guardian comes to
constexpr int byPlace=101,never=255;  // what opens a place: a level up to 100, or from 101 on the ability of another place
constexpr int guardianKind=5;         // of the table of abilities: those that lift a guardian
int divided(int a,int b){return b?a/b:a<0?1:-1;}

class Ff8Gf final:public Provider,public GuardiansDoor {
public:
    explicit Ff8Gf(const Tables& tables){
        const std::size_t many=tables.table("gfs").rows,abilities=tables.table("abilities").rows,characters=tables.table("characters").rows;
        if(!many||many>32||tables.table("starting_gfs").rows!=many)throw std::runtime_error("The module's tables \"gfs\" and \"starting_gfs\" must have the same rows, 1 to 32.");
        if(abilities>AbilitySet().size())throw std::runtime_error("The module's table \"abilities\" has more rows than a guardian can know.");
        const auto &a=reads(tables,me,"gfs","experience_level"),&b=reads(tables,me,"gfs","experience_curve"),&list=reads(tables,me,"gfs","abilities");
        const std::array<const Column*,3> hp{&reads(tables,me,"gfs","hp_level"),&reads(tables,me,"gfs","hp_curve"),&reads(tables,me,"gfs","hp_base")};
        for(std::size_t row=0;row<many;++row){
            Kind k;
            k.experience={int(a.number(row)),int(b.number(row))};
            for(std::size_t i=0;i<3;++i)k.hp[i]=int(hp[i]->number(row));
            if(list.listSize(row)!=4*listed)throw std::runtime_error("The module's table \"gfs\" has a list of abilities that is not 21 long.");
            for(std::size_t i=0;i<listed;++i){
                k.places[i]={int(list.listValue(row,4*i)),int(list.listValue(row,4*i+1)),int(list.listValue(row,4*i+2))};
                if(std::size_t(k.places[i].ability)>=abilities)throw std::runtime_error("The module's table \"gfs\" names an ability that is not there.");
            }
            kinds_.push_back(k);
        }
        const auto &kind=reads(tables,me,"abilities","kind"),&ap=reads(tables,me,"abilities","ap"),&values=reads(tables,me,"abilities","values");
        for(std::size_t row=0;row<abilities;++row){
            if(values.listSize(row)!=3)throw std::runtime_error("The module's table \"abilities\" has a row whose \"values\" is not three long.");
            prices_.push_back(int(ap.number(row)));
            lifts_.push_back(kind.number(row)==guardianKind&&values.listValue(row,1)==1?int(values.listValue(row,2)):0);
        }
        // How a new game begins.
        const auto &with=reads(tables,me,"starting_gfs","with_party"),&experience=reads(tables,me,"starting_gfs","experience"),&now=reads(tables,me,"starting_gfs","hp"),
            &known=reads(tables,me,"starting_gfs","known"),&points=reads(tables,me,"starting_gfs","points"),&learning=reads(tables,me,"starting_gfs","learning"),
            &gone=reads(tables,me,"starting_gfs","forgotten");
        for(std::size_t row=0;row<many;++row){
            if(known.listSize(row)!=16||points.listSize(row)!=listed||gone.listSize(row)!=3)throw std::runtime_error("The module's table \"starting_gfs\" has a row of another size.");
            Guardian g;
            g.here=with.number(row)!=0;g.experience=std::uint32_t(experience.number(row));g.hp=int(now.number(row));
            for(std::size_t i=0;i<abilities;++i)g.knows[i]=known.listValue(row,i/8)>>(i%8)&1;
            for(std::size_t i=0;i<listed;++i)g.points.push_back(int(points.listValue(row,i)));
            if(learning.number(row)>0&&std::size_t(learning.number(row))<abilities)g.learning=int(learning.number(row));
            for(std::size_t i=0;i<3;++i)g.forgotten|=std::uint32_t(gone.listValue(row,i))<<8*i;
            first_.push_back(std::move(g));
        }
        const auto &mine=reads(tables,me,"starting_characters","gfs"),&bonds=reads(tables,me,"starting_characters","fondness");
        for(std::size_t row=0;row<characters;++row){
            with_.push_back(std::uint32_t(mine.number(row)));
            std::vector<int> all(many,0);
            for(std::size_t i=0;i<std::min(many,bonds.listSize(row));++i)all[i]=int(bonds.listValue(row,i));
            bonds_.push_back(std::move(all));
        }
    }
    void begin(Character& c) const override {
        if(c.row<0||std::size_t(c.row)>=with_.size())throw std::logic_error("ff8-gf: no such character");
        c.guardians=with_[std::size_t(c.row)];c.bonds=bonds_[std::size_t(c.row)];
    }
    void begin(Game& game) const override {
        game.guardians=first_;
        for(std::size_t i=0;i<count();++i)game.guardians[i].hp=std::min(game.guardians[i].hp,hpMost(game,int(i)));
    }
    const GuardiansDoor* guardians() const override {return this;}

    std::size_t count() const override {return kinds_.size();}
    std::string_view table() const override {return "starting_gfs";} // where they have their names; "gfs" names what they do
    std::string_view abilities() const override {return "abilities";}
    int topLevel() const override {return top;}
    std::uint32_t experience(int guardian,int level) const override {
        const auto [a,b]=kinds_.at(std::size_t(guardian)).experience;
        return std::uint32_t(a*level*10+(level*level*b>>8));
    }
    int level(int guardian,std::uint32_t experience) const override {
        int level=1;
        while(level<top&&experience>=this->experience(guardian,level))++level;
        return level;
    }
    int hpMost(const Game& game,int guardian) const override {
        const auto& g=game.guardians.at(std::size_t(guardian));
        const auto& hp=kinds_[std::size_t(guardian)].hp;
        int share=100;
        for(std::size_t a=0;a<lifts_.size();++a)if(g.knows[a])share=share+lifts_[a]&0xFF;
        const int at=level(guardian,g.experience);
        return std::min(9999,share*std::int16_t(hp[2]+at*hp[0]+divided(at*at*10,hp[1]))/100);
    }
    std::vector<Learnable> list(const Game& game,int guardian,bool offered) const override {
        const auto& g=game.guardians.at(std::size_t(guardian));
        const auto& own=kinds_[std::size_t(guardian)].places;
        std::map<int,Learnable> all;
        for(std::size_t a=0;a<prices_.size()&&all.size()<mostKnown;++a)if(g.knows[a])all[int(a)]={int(a),-1,true};
        const auto offer=[&](std::size_t place){
            const int ability=own[place].ability;
            if(!all.count(ability)&&!(g.forgotten>>place&1))all[ability]={ability,int(place),false};
        };
        if(offered){
            const int at=level(guardian,g.experience);
            // First what a level opens, then what another ability does.
            for(std::size_t i=0;i<listed&&all.size()<mostKnown;++i)if(own[i].opens<byPlace&&own[i].opens<=at)offer(i);
            const auto knows=[&](int ability){const auto found=all.find(ability);return found!=all.end()&&found->second.known;};
            for(std::size_t i=0;i<listed;++i){
                const int from=own[i].opens-byPlace;
                if(from<0||std::size_t(from)>=listed)continue;
                if(all.size()>=mostKnown)break;
                const int never_=own[i].without==never?never:own[std::size_t(own[i].without)%listed].ability;
                if(knows(own[std::size_t(from)].ability)&&(never_==never||!knows(never_)))offer(i);
            }
        }
        std::vector<Learnable> out;
        for(const auto& [_,one]:all)out.push_back(one);
        return out;
    }
    std::vector<int> own(int guardian) const override {
        std::vector<int> out;
        for(const auto& place:kinds_.at(std::size_t(guardian)).places)if(place.ability)out.push_back(place.ability);
        return out;
    }
    int price(int ability) const override {return prices_.at(std::size_t(ability));}
    int gathered(const Game& game,int guardian,int ability) const override {
        const int place=placeOf(guardian,ability);
        return place<0?0:game.guardians.at(std::size_t(guardian)).points[std::size_t(place)];
    }
    int with(const Game& game,int guardian) const override {
        for(std::size_t i=0;i<game.characters.size();++i)if(game.characters[i].guardians>>guardian&1)return int(i);
        return -1;
    }
    bool learn(Game& game,int guardian,int ability) const override {
        const auto all=list(game,guardian,true);
        if(std::none_of(all.begin(),all.end(),[&](const Learnable& l){return l.ability==ability&&!l.known;}))return false;
        game.guardians[std::size_t(guardian)].learning=ability;
        return true;
    }
    bool teach(Game& game,int guardian,int ability) const override {
        const auto all=list(game,guardian,true);
        const auto found=std::find_if(all.begin(),all.end(),[&](const Learnable& l){return l.ability==ability;});
        if(found!=all.end()?found->known:all.size()>=mostKnown)return false;
        auto& g=game.guardians[std::size_t(guardian)];
        g.knows.set(std::size_t(ability));
        if(const int place=placeOf(guardian,ability);place>=0)g.forgotten&=~(1u<<place);
        return true;
    }
private:
    struct Entry {int opens=never,without=never,ability=0;};
    struct Kind {std::pair<int,int> experience;std::array<int,3> hp{};std::array<Entry,listed> places{};};
    int placeOf(int guardian,int ability) const {
        const auto& own=kinds_.at(std::size_t(guardian)).places;
        for(std::size_t i=0;i<listed;++i)if(own[i].ability==ability)return int(i);
        return -1;
    }
    std::vector<Kind> kinds_;
    std::vector<int> prices_,lifts_; // by ability: the points it takes; hundredths of HP it adds to a guardian
    std::vector<Guardian> first_;
    std::vector<std::uint32_t> with_;
    std::vector<std::vector<int>> bonds_;
};
}
std::unique_ptr<Provider> makeFf8Gf(const Tables& tables){return std::make_unique<Ff8Gf>(tables);}
}
