// Final Fantasy VIII: experience, levels and what a level is worth.
//
// Equal, case for case, to FFSentinel tools/ff8_junction.py (level_of,
// to_next, hp_of, value_of, gain_experience), read from the main program:
// 80021628 and 800217F4 (experience), 80021A64 (HP), 80021C10 (values),
// 8002257C (what a battle gives). A value follows from the level alone, by
// numbers of the character's own; what was won for good stands beside it.
#include "levels.h"
#include <algorithm>
#include <array>
#include <stdexcept>

namespace seraph::neutral {
namespace {
constexpr std::string_view me="ff8-levels";
constexpr int top=100;
constexpr std::array<std::string_view,6> names{"strength","vitality","magic","spirit","speed","luck"}; // as a record has them
enum {speedValue=4,luckValue=5};
constexpr std::uint32_t bonusHp=0x80; // of a character's abilities: HP, then strength to spirit, each a bit further
// Division as the game's processor does it, also by nothing.
int divided(int a,int b){return b?a/b:a<0?1:-1;}

class Ff8Levels final:public Provider,public LevelsDoor {
public:
    explicit Ff8Levels(const Tables& tables){
        const std::size_t many=tables.table("characters").rows;
        if(tables.table("starting_characters").rows<many)throw std::runtime_error("The module's table \"starting_characters\" has fewer rows than \"characters\".");
        const auto &a=reads(tables,me,"characters","experience_level"),&b=reads(tables,me,"characters","experience_curve"),&hp=reads(tables,me,"characters","hp");
        people_.resize(many);
        for(std::size_t row=0;row<many;++row){
            people_[row].experience={int(a.number(row)),int(b.number(row))};
            if(hp.listSize(row)!=3)throw std::runtime_error("The module's table \"characters\" has a row whose \"hp\" is not three long.");
            for(std::size_t k=0;k<3;++k)people_[row].hp[k]=int(hp.listValue(row,k));
        }
        for(std::size_t v=0;v<names.size();++v){
            const auto& column=reads(tables,me,"characters",names[v]);
            for(std::size_t row=0;row<many;++row){
                if(column.listSize(row)!=4)throw std::runtime_error("The module's table \"characters\" has a row whose \""+std::string(names[v])+"\" is not four long.");
                for(std::size_t k=0;k<4;++k)people_[row].values[v][k]=int(column.listValue(row,k));
            }
        }
        hp_=&reads(tables,me,"starting_characters","hp");hpAdded_=&reads(tables,me,"starting_characters","hp_added");
        experience_=&reads(tables,me,"starting_characters","experience");added_=&reads(tables,me,"starting_characters","added");
        for(std::size_t row=0;row<many;++row)if(added_->listSize(row)!=names.size())
            throw std::runtime_error("The module's table \"starting_characters\" has a row whose \"added\" is not six long.");
    }
    void bring(ValueList& values) const override {
        const auto add=[&](std::string_view name,int most,Holds holds=Holds::nothing){
            ValueRule rule;rule.name=name;rule.provider=me;rule.least=0;rule.most=most;rule.holds=holds;values.add(std::move(rule));
        };
        add("hp",9999,Holds::hp);
        for(std::size_t v=0;v<luckValue;++v)add(names[v],255);
        add("evade",255);add(names[luckValue],255);
    }
    void bind(const ValueList& values) override {
        hpAt_=std::size_t(values.need("hp",me));evadeAt_=std::size_t(values.need("evade",me));
        for(std::size_t v=0;v<names.size();++v)at_[v]=std::size_t(values.need(names[v],me));
    }
    void meet(const Doors& doors) override {worth_=doors.worth;}
    void begin(Character& c) const override {
        const auto row=known(c.row);
        c.experience=std::uint32_t(experience_->number(row));c.level=levelAt(c.row,c.experience);
        c.hp=int(hp_->number(row));c.added[hpAt_]=int(hpAdded_->number(row));
        for(std::size_t v=0;v<names.size();++v)c.added[at_[v]]=int(added_->listValue(row,v));
    }
    void stage(const Character& c,Stage& s) const override {
        const auto& who=people_[known(c.row)];
        const int level=c.level;
        s.base[hpAt_]+=level*who.hp[0]-divided(level*level*10,who.hp[1])+who.hp[2]+c.added[hpAt_];
        for(std::size_t v=0;v<names.size();++v){
            const auto& n=who.values[v];
            s.base[at_[v]]+=c.added[at_[v]]+(v==speedValue||v==luckValue?level*n[0]+divided(level,n[1])+n[2]-divided(level,n[3]):
                (level*n[0]/10+divided(level,n[1])+n[2]-divided(level*level,n[3])/2)/4);
        }
    }
    // To evade is a quarter of the finished speed and what the stages gave.
    void settle(const Character&,const Stage& s,Worth& w) const override {
        w.values[evadeAt_]=std::min(255,std::min(255,(w.values[at_[speedValue]]>>2)+s.base[evadeAt_])*(100+s.percent[evadeAt_])/100);
    }
    const LevelsDoor* levels() const override {return this;}

    int topLevel() const override {return top;}
    std::uint32_t experience(int row,int level) const override {
        const auto [a,b]=people_[known(row)].experience;
        return std::uint32_t(a*level*10+(level*level*b>>8));
    }
    int levelAt(int row,std::uint32_t experience) const override {
        int level=1;
        while(level<top&&experience>=this->experience(row,level))++level;
        return level;
    }
    int after(int,int,int now,int,int) const override {return now;} // nothing is kept: the values follow from the level
    void join(Character&,const std::vector<int>&,int,const std::function<int()>&) const override {} // as their record has them
    // What a level gives for good is said by the abilities the character has set.
    bool gains() const override {return true;}
    int gain(Character& c,std::uint32_t won,const std::function<int()>&) const override {
        const int before=c.level;
        const auto marks=worth_(c).abilities.marks;
        c.experience+=won&0xFFFF;c.level=levelAt(c.row,c.experience);
        if(c.level==top)c.experience=experience(c.row,top-1);
        for(int level=before;level<c.level;++level){
            if(marks&bonusHp)c.added[hpAt_]=std::min(9999,c.added[hpAt_]+30);
            for(std::size_t v=0;v<speedValue;++v)if(marks&bonusHp<<(v+1))c.added[at_[v]]=std::min(255,c.added[at_[v]]+1);
        }
        return c.level-before;
    }
private:
    struct Person {std::pair<int,int> experience;std::array<int,3> hp{};std::array<std::array<int,4>,6> values{};};
    std::size_t known(int row) const {
        if(row<0||std::size_t(row)>=people_.size())throw std::logic_error("ff8-levels: no such character");
        return std::size_t(row);
    }
    std::vector<Person> people_;
    std::function<Worth(const Character&)> worth_;
    std::size_t hpAt_=0,evadeAt_=0;
    std::array<std::size_t,6> at_{};
    const Column *hp_=nullptr,*hpAdded_=nullptr,*experience_=nullptr,*added_=nullptr;
};
}
std::unique_ptr<Provider> makeFf8Levels(const Tables& tables){return std::make_unique<Ff8Levels>(tables);}
}
