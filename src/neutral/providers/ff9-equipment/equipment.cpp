// Final Fantasy IX: weapon, head, wrist, body and an extra, all of them rows
// of the one table `items`.
//
// Equal, case for case, to FFSentinel tools/ff9_rules.py (Rules.wear) and
// tools/ff9_use.py (Menus.may_wear), read from the main program (80032E84)
// and the menu of equipment (0/51: 801F2894, 801F31B0): what is worn lifts
// four values and gives the four of defence; its elements are laid on each
// other (0/11: 800BC0D0). A thing worn teaches abilities: that is the
// provider `ff9-abilities`.
#include "equipment.h"
#include <algorithm>
#include <array>
#include <stdexcept>

namespace seraph::neutral {
namespace {
constexpr std::string_view me="ff9-equipment";
constexpr std::array<int,5> kindOf{0x80,0x20,0x40,0x10,0x08}; // the bit of an item's `kind` for each place
constexpr std::array<std::string_view,4> four{"speed","strength","magic","spirit"};
constexpr std::array<std::string_view,4> guards{"defence","evade","magic_defence","magic_evade"};
constexpr int nothing=255,firstGuard=88; // the items 88 to 223 have a row of `defences`, those before one of `weapons`

class Ff9Equipment final:public Provider,public EquipmentDoor {
public:
    explicit Ff9Equipment(const Tables& t):
        items_(t.table("items").rows),weapons_(t.table("weapons").rows),defences_(t.table("defences").rows),starts_(t.table("starting_characters").rows),sets_(t.table("status_sets").rows),
        wornBy_(reads(t,me,"items","worn_by")),bonus_(reads(t,me,"items","bonus")),kind_(reads(t,me,"items","kind")),
        cancels_(reads(t,me,"bonuses","cancels")),absorbs_(reads(t,me,"bonuses","absorbs")),half_(reads(t,me,"bonuses","half")),weak_(reads(t,me,"bonuses","weak")),up_(reads(t,me,"bonuses","attack_up")),
        power_(reads(t,me,"weapons","power")),element_(reads(t,me,"weapons","element")),status_(reads(t,me,"weapons","statuses")),
        statuses_(reads(t,me,"status_sets","statuses")),who_(reads(t,me,"characters","worn_by")),worn_(reads(t,me,"starting_characters","worn")){
        for(std::size_t i=0;i<4;++i){lift_[i]=&reads(t,me,"bonuses",four[i]);guard_[i]=&reads(t,me,"defences",guards[i]);}
        const auto bonuses=t.table("bonuses").rows;
        for(std::size_t row=0;row<items_;++row)if(std::size_t(bonus_.number(row))>=bonuses)
            throw std::runtime_error("The module's table \"items\" names a row of \"bonuses\" that is not there (item "+std::to_string(row)+").");
        for(std::size_t row=0;row<starts_;++row){
            if(worn_.listSize(row)!=kindOf.size())throw std::runtime_error("The module's table \"starting_characters\" has a row whose \"worn\" is not 5 long.");
            for(std::size_t k=0;k<kindOf.size();++k)if(worn_.listValue(row,k)!=nothing&&std::size_t(worn_.listValue(row,k))>=items_)
                throw std::runtime_error("The module's table \"starting_characters\" has somebody wear an item that is not there.");
        }
    }
    void bring(ValueList& values) const override {
        ValueRule attack;attack.name="attack";attack.provider=me;attack.least=0;values.add(std::move(attack));
        for(const auto name:guards){ValueRule rule;rule.name=name;rule.provider=me;rule.least=0;rule.most=999;values.add(std::move(rule));}
    }
    void bind(const ValueList& values) override {
        for(std::size_t i=0;i<4;++i){fourAt_[i]=std::size_t(values.need(four[i],me));guardAt_[i]=std::size_t(values.need(guards[i],me));}
        attackAt_=std::size_t(values.need("attack",me));
    }
    void stage(const Character& c,Stage& s) const override {
        for(std::size_t place=0;place<c.worn.size();++place){
            if(c.worn[place]<0)continue;
            const auto item=row(c,place),b=std::size_t(bonus_.number(item));
            for(std::size_t i=0;i<4;++i)s.plain[fourAt_[i]]+=int(lift_[i]->number(b));
            s.nothingFrom|=std::uint32_t(cancels_.number(b));s.healedBy|=std::uint32_t(absorbs_.number(b));s.halves|=std::uint32_t(half_.number(b));
            s.weakTo|=std::uint32_t(weak_.number(b));s.strengthens|=std::uint32_t(up_.number(b));
            if(place==0){
                if(item>=weapons_)continue;
                s.base[attackAt_]=int(power_.number(item));
                s.hitsWith|=std::uint32_t(element_.number(item));
                if(const auto set=std::size_t(status_.number(item));set<sets_)s.gives|=std::uint32_t(statuses_.number(set));
            }else if(item>=firstGuard&&item-firstGuard<defences_)for(std::size_t i=0;i<4;++i)s.plain[guardAt_[i]]+=int(guard_[i]->number(item-firstGuard));
        }
    }
    void settle(const Character&,const Stage&,Worth& w) const override {for(const auto at:guardAt_)w.values[at]&=0xFF;} // the game keeps them in a byte
    void begin(Character& c) const override {
        if(c.row<0||std::size_t(c.row)>=starts_)throw std::logic_error("ff9-equipment: no such character");
        for(std::size_t place=0;place<kindOf.size();++place){const auto item=int(worn_.listValue(std::size_t(c.row),place));c.worn[place]=item==nothing?-1:item;}
    }
    const EquipmentDoor* equipment() const override {return this;}
    const std::vector<Place>& places() const override {
        static const std::vector<Place> list{{"weapon","items",false},{"head","items",true},{"wrist","items",true},{"body","items",true},{"add-on","items",true}};
        return list;
    }
    std::size_t count(std::size_t) const override {return std::min<std::size_t>(items_,nothing);}
    bool mayWear(int characterRow,std::size_t place,int item) const override {
        if(place>=kindOf.size()||characterRow<0||std::size_t(characterRow)>=who_.numbers.size())return false;
        if(item<0)return place!=0; // a weapon stays in the hand
        return std::size_t(item)<count(place)&&(kind_.number(std::size_t(item))&kindOf[place])!=0&&(wornBy_.number(std::size_t(item))&who_.number(std::size_t(characterRow)))!=0;
    }
    int lifts(const Character& c,int value) const override {
        int sum=0;
        for(std::size_t i=0;i<4;++i)if(int(fourAt_[i])==value)
            for(std::size_t place=0;place<c.worn.size();++place)if(c.worn[place]>=0)sum+=int(lift_[i]->number(std::size_t(bonus_.number(row(c,place)))));
        return sum;
    }
private:
    std::size_t row(const Character& c,std::size_t place) const {
        if(std::size_t(c.worn[place])>=items_)throw std::runtime_error("A character wears item "+std::to_string(c.worn[place])+", and the module has "+std::to_string(items_)+".");
        return std::size_t(c.worn[place]);
    }
    std::size_t items_,weapons_,defences_,starts_,sets_;
    const Column &wornBy_,&bonus_,&kind_,&cancels_,&absorbs_,&half_,&weak_,&up_,&power_,&element_,&status_,&statuses_,&who_,&worn_;
    std::array<const Column*,4> lift_{},guard_{};
    std::array<std::size_t,4> fourAt_{},guardAt_{};
    std::size_t attackAt_=0;
};
}
std::unique_ptr<Provider> makeFf9Equipment(const Tables& tables){return std::make_unique<Ff9Equipment>(tables);}
}
