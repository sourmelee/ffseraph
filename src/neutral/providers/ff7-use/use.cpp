// Final Fantasy VII: what items and spells do outside battle.
//
// Equal, case for case, to FFSentinel tools/ff7_use.py (use_item, cast), read
// from the game's own menu programs: ITEMMENU.MNU 801D1C08 to 801D2750 and
// MGICMENU.MNU 801D1A08 to 801D2728. The game knows these items and spells by
// their numbers there, not by a table, so this file does too. The books of
// the limits are read by the provider of the door `limit`, when the ruleset
// has one.
#include "use.h"
#include <algorithm>
#include <array>
#include <stdexcept>

namespace seraph::neutral {
namespace {
constexpr std::string_view me="ff7-use";
constexpr int fury=0x20,sadness=0x10; // of a character's mood
constexpr int all=10000;              // the game's "all of it"
enum Item {potion=0,hiPotion=1,xPotion=2,ether=3,turboEther=4,elixir=5,megalixir=6,phoenixDown=7,hyper=13,tranquilizer=14,tent=70,firstSource=71,lastSource=76};
enum Spell7 {cure=0,cure2=1,cure3=2,life=7,life2=8,fullCure=0x33};
constexpr std::array<std::string_view,6> lifted{"strength","vitality","magic","spirit","dexterity","luck"}; // what the six Sources add to, in their order
int lift(int number){return number==cure?110:number==cure2?660:1760;}
bool cures(int number){return number>=cure&&number<=cure3;}
bool lives(int number){return number==life||number==life2;}

void heal(const Someone& s,int much){s.who->hp=std::min(s.hpMost,s.who->hp+much);}
void fill(const Someone& s,int much){s.who->mp=std::min(s.mpMost,s.who->mp+much);}
bool whole(const Someone& s){return s.who->hp==s.hpMost;}
bool full(const Someone& s){return whole(s)&&s.who->mp==s.mpMost;}

class Ff7Use final:public Provider,public UsesDoor {
public:
    explicit Ff7Use(const Tables& tables):notAllowed_(reads(tables,me,"items","not_allowed")),mood_(reads(tables,me,"starting_characters","mood")),
        items_(tables.table("items").rows),characters_(tables.table("starting_characters").rows){}
    void bind(const ValueList& values) override {
        for(std::size_t i=0;i<lifted.size();++i)at_[i]=std::size_t(values.need(lifted[i],me));
        magicAttack_=std::size_t(values.need("magic_attack",me));
    }
    void meet(const Doors& doors) override {
        points_=doors.points;limit_=doors.limit;
        if(!points_)throw std::runtime_error("This game's rules do not fit together: ff7-use needs the door mp, which no provider of the ruleset offers.");
    }
    void begin(Character& c) const override {
        if(c.row<0||std::size_t(c.row)>=characters_)throw std::logic_error("ff7-use: no such character");
        c.mood=int(mood_.number(std::size_t(c.row)));
    }
    const UsesDoor* uses() const override {return this;}

    std::string_view table() const override {return "items";}
    bool offers(int row) const override {return row>=0&&std::size_t(row)<items_&&!(notAllowed_.number(std::size_t(row))&4);}
    bool forAll(int row) const override {return row==megalixir||row==tent;}
    bool wantsSavePoint(int row) const override {return row==tent;}
    bool casts(int number) const override {return cures(number)||lives(number)||number==fullCure;}
    bool spreads(int number) const override {return cures(number)||lives(number);} // Full Cure finds nobody when it is spread
    std::vector<std::string> moods(const Character& c) const override {
        std::vector<std::string> out;
        if(c.mood&fury)out.push_back("fury");
        if(c.mood&sadness)out.push_back("sadness");
        return out;
    }

    Used use(int item,const std::vector<Someone>& party,std::size_t target,bool savePoint) const override {
        if(forAll(item)){
            if(item==tent&&!savePoint)return Used::nothing;
            // One who is down counts as somebody to heal, though nothing heals them.
            if(std::all_of(party.begin(),party.end(),[](const Someone& s){return !s.who||full(s);}))return Used::nothing;
            for(const auto& s:party)if(s.who&&s.who->hp){heal(s,all);fill(s,all);}
            return Used::done;
        }
        const auto& s=party.at(target);
        if(!s.who)return Used::nothing;
        auto& c=*s.who;
        const auto when=[&](bool can){return can?Used::done:Used::nothing;};
        switch(item){
        case potion:case hiPotion:case xPotion:
            if(!c.hp||whole(s))return Used::nothing;
            heal(s,item==potion?100:item==hiPotion?500:all);return Used::done;
        case ether:case turboEther:
            if(!c.hp||c.mp==s.mpMost)return Used::nothing;
            fill(s,item==ether?100:all);return Used::done;
        case elixir:
            if(!c.hp||full(s))return Used::nothing;
            heal(s,all);fill(s,all);return Used::done;
        case phoenixDown:
            if(c.hp)return Used::nothing;
            heal(s,s.hpMost/4);return Used::done;
        case hyper: // sadness goes, or else fury comes
            if(c.mood&fury)return Used::nothing;
            c.mood=c.mood&sadness?c.mood&~sadness:c.mood|fury;return Used::done;
        case tranquilizer:
            if(c.mood&fury){c.mood&=~fury;return Used::done;}
            if(c.mood&sadness)return Used::nothing;
            c.mood|=sadness;return Used::done;
        default:break;
        }
        if(limit_&&limit_->book(item))return when(limit_->read(c,item));
        if(item<firstSource||item>lastSource)return Used::unknown;
        auto& added=c.added[at_[std::size_t(item-firstSource)]];
        const bool can=added<255;
        if(can)++added;
        return when(can);
    }

    Used cast(int number,int cost,const std::vector<Someone>& party,std::size_t caster,const Worth& worth,std::size_t target,bool everybody) const override {
        const auto& from=party.at(caster);
        const auto& s=party.at(target);
        if(!from.who||!points_->enough(*from.who,cost))return Used::nothing;
        const int base=6*(from.who->level+worth.values[magicAttack_]);
        const auto pay=[&]{points_->pay(*from.who,cost);return Used::done;};
        if(!everybody){
            if(!s.who)return Used::nothing;
            if(cures(number)||number==fullCure){
                if(!s.who->hp||whole(s))return Used::nothing;
                heal(s,number==fullCure?all:base+lift(number));return pay();
            }
            if(lives(number)){
                if(s.who->hp)return Used::nothing;
                heal(s,number==life?s.hpMost/4:all);return pay();
            }
            return Used::unknown;
        }
        if(cures(number)){ // here too one who is down counts as somebody to heal
            if(std::all_of(party.begin(),party.end(),[](const Someone& p){return !p.who||whole(p);}))return Used::nothing;
            for(const auto& p:party)if(p.who&&p.who->hp)heal(p,(2*base+2*lift(number))/3);
            return pay();
        }
        if(lives(number)){
            if(std::none_of(party.begin(),party.end(),[](const Someone& p){return p.who&&!p.who->hp;}))return Used::nothing;
            const int much=number==life?(s.who?s.hpMost:0)/8:5000; // the most of the one the hand last stood on, for everybody: the game's own way
            for(const auto& p:party)if(p.who&&!p.who->hp)heal(p,much);
            return pay();
        }
        return Used::unknown;
    }
private:
    const Column &notAllowed_,&mood_;
    std::size_t items_,characters_,magicAttack_=0;
    std::array<std::size_t,6> at_{};
    const PointsDoor* points_=nullptr;
    const LimitDoor* limit_=nullptr;
};
}
std::unique_ptr<Provider> makeFf7Use(const Tables& tables){return std::make_unique<Ff7Use>(tables);}
}
