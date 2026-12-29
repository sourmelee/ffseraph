// Final Fantasy VII: the limit gauge, its four levels, and how a break is
// learned: by enemies beaten, by using the level's first break, from a book.
//
// Equal, case for case, to FFSentinel tools/ff7_limits.py, read from the
// game's programs of battle, of its results, of the menu's page and of the
// items (BATTLE.X 800AD0FC, BATRES.X 801B17CC, LIMTMENU.MNU 801D042C,
// ITEMMENU.MNU 801D0D24).
#include "limits.h"
#include <algorithm>
#include <array>
#include <stdexcept>

namespace seraph::neutral {
namespace {
constexpr std::string_view me="ff7-limits";
constexpr int levelCount=4,placeCount=3,gaugeFull=255,countMost=0xFFFF;
constexpr int noBreak=255,firstBreak=128;  // `characters.limits` counts the breaks on from the attacks
constexpr int fury=0x20,sadness=0x10;      // of a character's mood
constexpr int firstBook=87,lastPlace=9;    // the books are items; each teaches the only break of the last level
constexpr std::array<int,8> whose{0,1,2,3,4,5,7,8}; // to whom, in their order
constexpr int bitOf(int level,int place){return placeCount*(level-1)+place;}

class Ff7Limits final:public Provider,public LimitDoor {
public:
    explicit Ff7Limits(const Tables& t):
        limits_(reads(t,me,"characters","limits")),kills_(reads(t,me,"characters","kills")),uses_(reads(t,me,"characters","uses")),divisor_(reads(t,me,"characters","limit_divisor")),
        startLevel_(reads(t,me,"starting_characters","limit_level")),startGauge_(reads(t,me,"starting_characters","limit_gauge")),startKnown_(reads(t,me,"starting_characters","limits")),
        startKills_(reads(t,me,"starting_characters","kills")),startUses_(reads(t,me,"starting_characters","uses")),starts_(t.table("starting_characters").rows){
        reads(t,me,"limits","name");
        const auto& characters=t.table("characters");
        const auto breaks=t.table("limits").rows;
        for(std::size_t row=0;row<characters.rows;++row){
            if(limits_.listSize(row)!=levelCount*placeCount||kills_.listSize(row)!=2||uses_.listSize(row)!=6||divisor_.listSize(row)!=levelCount)
                throw std::runtime_error("The module's table \"characters\" has a row whose limits are not as many as this game's rules need.");
            for(std::size_t k=0;k<levelCount*placeCount;++k)if(const auto n=limits_.listValue(row,k);n!=noBreak&&(n<firstBreak||std::size_t(n-firstBreak)>=breaks))
                throw std::runtime_error("The module's table \"characters\" names a limit break the table \"limits\" has not got.");
            for(std::size_t k=0;k<levelCount;++k)if(divisor_.listValue(row,k)<=0)throw std::runtime_error("The module's table \"characters\" has a limit gauge that divides by zero.");
        }
        for(std::size_t row=0;row<starts_;++row)if(startUses_.listSize(row)!=placeCount||startLevel_.number(row)<1||startLevel_.number(row)>levelCount)
            throw std::runtime_error("The module's table \"starting_characters\" has a row whose limits do not fit.");
    }
    void begin(Character& c) const override {
        if(c.row<0||std::size_t(c.row)>=starts_)throw std::logic_error("ff7-limits: no such character");
        const auto row=std::size_t(c.row);
        c.limits={int(startLevel_.number(row)),int(startGauge_.number(row)),std::uint32_t(startKnown_.number(row)),int(startKills_.number(row)),{}};
        for(std::size_t k=0;k<placeCount;++k)c.limits.used.push_back(int(startUses_.listValue(row,k)));
    }
    const LimitDoor* limit() const override {return this;}

    int tiers() const override {return levelCount;}
    int places() const override {return placeCount;}
    int full() const override {return gaugeFull;}
    std::string_view table() const override {return "limits";}
    int at(int character,int level,int place) const override {
        if(level<1||level>levelCount||place<0||place>=placeCount)return -1;
        const auto n=limits_.listValue(std::size_t(character),std::size_t(bitOf(level,place)));
        return n==noBreak?-1:int(n)-firstBreak;
    }
    bool knows(const Character& c,int level,int place) const override {return at(c.row,level,place)>=0&&(c.limits.known>>bitOf(level,place)&1);}
    void teach(Character& c,int level,int place,bool knows) const override {
        if(at(c.row,level,place)<0)return;
        const auto bit=1u<<bitOf(level,place);
        c.limits.known=knows?c.limits.known|bit:c.limits.known&~bit;
    }
    bool choose(Character& c,int level) const override {
        if(level<1||level>levelCount||!(c.limits.known>>bitOf(level,0)&7))return false;
        c.limits.level=level;c.limits.gauge=0; // empty also when it is the level it was
        return true;
    }
    void struck(Character& c,int damage,int hpMost) const override {
        const std::int64_t share=c.mood&fury?512:c.mood&sadness?128:256;
        const auto more=std::int64_t(damage)*300/std::max(1,hpMost)*share/divisor_.listValue(std::size_t(c.row),std::size_t(c.limits.level-1));
        c.limits.gauge=int(std::min<std::int64_t>(gaugeFull,c.limits.gauge+more));
    }
    void fought(Character& c,int beaten,int uses) const override {
        const auto row=std::size_t(c.row);
        auto& l=c.limits;
        l.beaten=std::min(countMost,l.beaten+beaten);
        for(std::size_t k=0;k<2;++k)if(const auto need=kills_.listValue(row,k);need!=countMost&&need<=l.beaten)l.known|=1u<<bitOf(int(k)+2,0);
        const int level=l.level;
        if(level>=levelCount)return;
        auto& used=l.used.at(std::size_t(level-1));
        used=std::min(countMost,used+uses);
        for(int k=0;k<2;++k)if(const auto need=uses_.listValue(row,std::size_t(2*(level-1)+k));need!=countMost&&need<=used)l.known|=1u<<bitOf(level,k+1);
    }
    bool book(int item) const override {return item>=firstBook&&item<firstBook+int(whose.size());}
    bool read(Character& c,int item) const override { // for whom it is, once they know all their others
        std::uint32_t others=0;
        for(int k=0;k<lastPlace;++k)if(limits_.listValue(std::size_t(c.row),std::size_t(k))!=noBreak)others|=1u<<k;
        if(!book(item)||whose[std::size_t(item-firstBook)]!=c.row||c.limits.known!=others)return false;
        c.limits.known|=1u<<lastPlace;
        return true;
    }
private:
    const Column &limits_,&kills_,&uses_,&divisor_;
    const Column &startLevel_,&startGauge_,&startKnown_,&startKills_,&startUses_;
    std::size_t starts_;
};
}
std::unique_ptr<Provider> makeFf7Limits(const Tables& tables){return std::make_unique<Ff7Limits>(tables);}
}
