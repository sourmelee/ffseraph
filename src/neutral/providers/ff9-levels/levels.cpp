// Final Fantasy IX: experience, levels and what a level brings.
//
// Equal, case for case, to FFSentinel tools/ff9_rules.py (Rules.level) and
// tools/ff9_use.py (Menus.join, earn), read from the main program: 80032C4C
// with 80034A64 to 80034FD4 (what a level is worth), 800333B0 (who joins),
// and from that of the spoils (0/101: 801F2560). A value
// is the character's own start, a share of the level, and a 32nd of what the
// levels won in battle have left: each of those leaves the bonuses of all
// that was worn then, and a fixed part. `added` keeps that, in 32nds.
#include "levels.h"
#include <algorithm>
#include <array>
#include <numeric>
#include <stdexcept>

namespace seraph::neutral {
namespace {
constexpr std::string_view me="ff9-levels";
constexpr int top=99;
constexpr std::uint32_t enough=9999999; // more experience than this nobody has
struct Growth {std::string_view name;int most,times,by,leaves;}; // name, the most, level*times/by, what each level won leaves by itself
constexpr std::array<Growth,5> five{{{"speed",50,1,10,0},{"strength",99,3,10,3},{"magic",99,3,10,3},{"spirit",50,3,20,1},{"stones",99,4,10,5}}};
enum {ofStrength=1,ofMagic=2,ofStones=4};

class Ff9Levels final:public Provider,public LevelsDoor {
public:
    explicit Ff9Levels(const Tables& t):
        hp_(reads(t,me,"levels","hp")),mp_(reads(t,me,"levels","mp")),need_(reads(t,me,"experience","experience")),
        level_(reads(t,me,"starting_characters","level")),average_(reads(t,me,"starting_characters","average")),characters_(t.table("characters").rows){
        for(std::size_t i=0;i<five.size();++i)own_[i]=&reads(t,me,"characters",five[i].name);
        if(t.table("levels").rows<top||t.table("experience").rows<top)throw std::runtime_error("The module's tables \"levels\" and \"experience\" need 99 rows.");
        if(t.table("starting_characters").rows<characters_)throw std::runtime_error("The module's table \"starting_characters\" has fewer rows than \"characters\".");
        for(std::size_t row=0;row<characters_;++row)if(level_.number(row)<1||level_.number(row)>top)
            throw std::runtime_error("The module's table \"starting_characters\" has somebody join at a level that is not 1 to 99.");
    }
    void bring(ValueList& values) const override {
        for(const auto& v:five){ValueRule rule;rule.name=v.name==five[ofStones].name?"magic_stones":v.name;rule.provider=me;rule.least=0;rule.most=v.most;values.add(std::move(rule));}
        ValueRule hp;hp.name="hp";hp.provider=me;hp.least=0;hp.most=9999;hp.holds=Holds::hp;values.add(std::move(hp));
        ValueRule mp;mp.name="mp";mp.provider=me;mp.least=0;mp.most=999;mp.holds=Holds::mp;values.add(std::move(mp));
    }
    void bind(const ValueList& values) override {
        for(std::size_t i=0;i<five.size();++i)at_[i]=std::size_t(values.need(i==ofStones?"magic_stones":five[i].name,me));
        hpAt_=std::size_t(values.need("hp",me));mpAt_=std::size_t(values.need("mp",me));
    }
    void meet(const Doors& doors) override {
        if(!doors.equipment)throw std::runtime_error("The rules \"ff9-levels\" need the door \"equipment\", and nothing of this ruleset offers it.");
        equipment_=doors.equipment;
    }
    void stage(const Character& c,Stage& s) const override {
        for(std::size_t i=0;i<five.size();++i)s.base[at_[i]]=own(c,i);
        const auto level=std::size_t(std::clamp(c.level,1,top)-1);
        s.base[hpAt_]=int(hp_.number(level))*own(c,ofStrength)/50;
        s.base[mpAt_]=int(mp_.number(level))*own(c,ofMagic)/100;
    }
    void begin(Character& c) const override {
        if(c.row<0||std::size_t(c.row)>=characters_)throw std::logic_error("ff9-levels: no such character");
        c.level=int(level_.number(std::size_t(c.row)));
        c.experience=std::uint32_t(need_.number(std::size_t(c.level-1)));
        c.hp=std::min(9999,int(hp_.number(std::size_t(c.level-1)))*own(c,ofStrength)/50);
        c.mp=std::min(999,int(mp_.number(std::size_t(c.level-1)))*own(c,ofMagic)/100);
    }
    const LevelsDoor* levels() const override {return this;}

    int topLevel() const override {return top;}
    std::uint32_t experience(int,int level) const override {return level<1||level>=top?0:std::uint32_t(need_.number(std::size_t(level)));} // nothing leads beyond the last
    int levelAt(int,std::uint32_t exp) const override {
        int level=1;
        while(level<top&&exp>=std::uint32_t(need_.number(std::size_t(level))))++level;
        return level;
    }
    int after(int row,int value,int now,int level,int) const override { // for who wore nothing that lifts it: the whole step is `gain`
        for(std::size_t i=0;i<five.size();++i)if(int(at_[i])==value)
            return std::max(now,std::min(five[i].most,int(own_[i]->number(std::size_t(row)))+(level+1)*five[i].times/five[i].by));
        return now;
    }
    void join(Character& c,const std::vector<int>& known,int,const std::function<int()>&) const override {
        const int average=known.empty()?1:std::accumulate(known.begin(),known.end(),0)/int(known.size());
        const int level=average_.number(std::size_t(c.row))?average:std::max(average,c.level);
        if(level!=c.level)c.experience=std::uint32_t(need_.number(std::size_t(level-1)));
        c.level=level;
    }
    bool gains() const override {return true;}
    int gain(Character& c,std::uint32_t much,const std::function<int()>&) const override {
        if(!much)return 0;
        if(c.experience>=enough){c.experience=enough;return 0;}
        c.experience=std::min(enough,c.experience+std::min(enough,much));
        const int was=c.level;
        while(c.level<top&&std::uint32_t(need_.number(std::size_t(c.level)))<=c.experience){ // each level keeps a trace of what is worn, and a fixed part
            ++c.level;
            for(std::size_t i=0;i<five.size();++i)c.added[at_[i]]=(c.added[at_[i]]+(i==ofStones?0:equipment_->lifts(c,int(at_[i])))+five[i].leaves)&0xFFFF;
        }
        return c.level-was;
    }
private:
    int own(const Character& c,std::size_t i) const { // without what is worn
        return std::min(five[i].most,int(own_[i]->number(std::size_t(c.row)))+c.level*five[i].times/five[i].by+(c.added[at_[i]]>>5));
    }
    const Column &hp_,&mp_,&need_,&level_,&average_;
    std::size_t characters_;
    std::array<const Column*,5> own_{};
    std::array<std::size_t,5> at_{};
    std::size_t hpAt_=0,mpAt_=0;
    const EquipmentDoor* equipment_=nullptr;
};
}
std::unique_ptr<Provider> makeFf9Levels(const Tables& tables){return std::make_unique<Ff9Levels>(tables);}
}
