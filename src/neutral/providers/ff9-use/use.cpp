// Final Fantasy IX: what items and spells do outside battle, and the statuses
// a character carries from one to the next.
//
// Equal, case for case, throw for throw, to FFSentinel tools/ff9_use.py
// (Menus.work, cast), read from the one routine of the main program that the
// menus of items (0/55) and abilities (0/51) both ask: 800654F8. Its rules
// have the numbers of the rules of battle.
#include "use.h"
#include <algorithm>
#include <array>
#include <stdexcept>

namespace seraph::neutral {
namespace {
constexpr std::string_view me="ff9-use";
constexpr int petrified=1,silent=8,zombie=0x40;
constexpr int firstEffect=224,greens=0x121; // the first item with a row of `effects`; the show of the Gysahl Greens, which call a chocobo on the world map and do nothing elsewhere
constexpr int fromMenu=1,concentrate=0xE1;
constexpr std::array<int,6> cured{0,0,0,2,1,24}; // 80012798: which statuses a spell takes away, by the number of its set
constexpr std::array<std::string_view,7> names{"Petrify","Venom","Virus","Silence","Darkness","Trouble","Zombie"};
int s16(int v){return int(std::int16_t(std::uint16_t(v)));}

class Ff9Use final:public Provider,public UsesDoor {
public:
    explicit Ff9Use(const Tables& t):items_(t.table("items").rows),effects_(t.table("effects").rows),actions_(t.table("actions").rows),kind_(reads(t,me,"items","kind")),
        effect_{reads(t,me,"effects","aim"),reads(t,me,"effects","rule"),reads(t,me,"effects","power"),reads(t,me,"effects","statuses")},
        action_{reads(t,me,"actions","aim"),reads(t,me,"actions","rule"),reads(t,me,"actions","power"),reads(t,me,"actions","statuses")},use_(reads(t,me,"actions","use")){}
    void bind(const ValueList& values) override {magic_=std::size_t(values.need("magic",me));spirit_=std::size_t(values.need("spirit",me));}
    const UsesDoor* uses() const override {return this;}

    std::string_view table() const override {return "items";}
    bool offers(int row) const override {return row>=firstEffect&&std::size_t(row)<items_&&std::size_t(row-firstEffect)<effects_&&(kind_.number(std::size_t(row))&1);}
    bool forAll(int) const override {return false;}
    bool wantsSavePoint(int) const override {return false;} // tents are for the moogles, not for the bag
    bool casts(int number) const override {return number>=0&&std::size_t(number)<actions_&&(use_.number(std::size_t(number))&fromMenu);}
    bool spreads(int number) const override {return casts(number)&&side(action_.aim.number(std::size_t(number)));}
    std::vector<std::string> moods(const Character& c) const override {
        std::vector<std::string> out;
        for(std::size_t i=0;i<names.size();++i)if(c.mood>>i&1)out.emplace_back(names[i]);
        return out;
    }
    std::string hindered(const Character& c) const override {return c.mood&petrified?"Who is petrified cannot cast.":c.mood&silent?"Who is silenced cannot cast.":"";}
    Used use(int row,const std::vector<Someone>& party,std::size_t target,bool savePoint) const override {return use(row,party,target,savePoint,[]{return 0;});}
    Used cast(int number,int cost,const std::vector<Someone>& party,std::size_t caster,const Worth& worth,std::size_t target,bool everybody) const override {
        return cast(number,cost,party,caster,worth,target,everybody,[]{return 0;});
    }
    Used use(int row,const std::vector<Someone>& party,std::size_t target,bool,const Throws& next) const override {
        if(!offers(row))return Used::unknown;
        const auto& on=party.at(target);
        if(!on.who)return Used::nothing;
        const auto r=std::size_t(row-firstEffect);
        return work(effect_,r,int(effect_.statuses.number(r)&0xFF),on,on,false,next)?Used::done:Used::nothing;
    }
    Used cast(int number,int cost,const std::vector<Someone>& party,std::size_t caster,const Worth&,std::size_t target,bool everybody,const Throws& next) const override {
        if(!casts(number))return Used::unknown;
        const auto& by=party.at(caster);
        const auto r=std::size_t(number);
        const auto set=std::size_t(action_.statuses.number(r));
        bool done=false;
        for(std::size_t i=0;i<party.size();++i)if(party[i].who&&(everybody||i==target))done|=work(action_,r,set<cured.size()?cured[set]:0,by,party[i],everybody,next);
        if(done)by.who->mp-=cost; // once, if anybody had something of it
        return done?Used::done:Used::nothing;
    }
private:
    struct Rows {const Column &aim,&rule,&power,&statuses;};
    static bool side(std::int64_t aim){return (aim&15)>=3&&(aim&15)<=5;} // one or a whole side
    static bool clear(Character& c,int bits){const bool had=(c.mood&bits)!=0;c.mood&=~bits;return had;}
    static bool concentrates(const Someone& by){return by.worth&&std::find(by.worth->abilities.support.begin(),by.worth->abilities.support.end(),concentrate)!=by.worth->abilities.support.end();}
    bool work(const Rows& rows,std::size_t row,int bits,const Someone& by,const Someone& on,bool everybody,const Throws& next) const {
        auto& c=*on.who;
        const auto aim=rows.aim.number(row);
        const int power=int(rows.power.number(row));
        const bool well=!(c.mood&(petrified|zombie))&&c.hp!=0,down=!(c.mood&(petrified|zombie))&&c.hp==0;
        int hp=0,mp=0;
        switch(rows.rule.number(row)){
        case 10:{ // a cure by magic
            if(!well||c.hp==on.hpMost)return false;
            const int magic=by.worth->values[magic_];
            int much=magic+next()*257%(((by.who->level+magic)>>3)+1);
            if(concentrates(by))much=s16(s16(much)*3>>1);
            if(everybody&&side(aim))much=s16(much)/2;
            hp=std::min(9999,s16(power*much));
            break;}
        case 12:return clear(c,bits);
        case 13:if(!down)return false;hp=std::min(9999,on.hpMost*(on.worth->values[spirit_]+power)/(concentrates(by)?50:100));break;
        case 62:case 73:return (aim>>8&0x1FF)!=greens&&clear(c,bits);
        case 69:if(!well||c.hp==on.hpMost)return false;hp=std::min(9999,power*10);break;
        case 70:if(!well||c.mp==on.mpMost)return false;mp=std::min(9999,power*10);break;
        case 71:if(!well||(c.hp==on.hpMost&&c.mp==on.mpMost))return false;c.hp=on.hpMost;c.mp=on.mpMost;break;
        case 72:if(!down)return false;c.hp=next()%10+1;break;
        case 76:if(!well)return false;hp=on.hpMost/2;mp=on.mpMost/2;break;
        default:break; // the routine knows no other, and says that it was done
        }
        if(!(c.mood&petrified)){
            if(hp>0)c.hp=std::min(on.hpMost,c.hp+hp);
            if(mp>0)c.mp=std::min(on.mpMost,c.mp+mp);
        }
        return true;
    }
    std::size_t items_,effects_,actions_;
    const Column& kind_;
    Rows effect_,action_;
    const Column& use_;
    std::size_t magic_=0,spirit_=0;
};
}
std::unique_ptr<Provider> makeFf9Use(const Tables& tables){return std::make_unique<Ff9Use>(tables);}
}
