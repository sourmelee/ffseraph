// Final Fantasy Dimensions: two hands, head, body and an accessory, all of
// them rows of the one table `items`.
//
// Who may wear what hangs on the job, on what else is worn and on the
// abilities in use (one weapon in both hands, a weapon in each), so this
// provider answers for the character as they are now and changes what is worn
// itself: a weapon for two hands sends what the other hand holds back to the
// bag. The rules are in rules.h and equal the original's; here they are put
// on the core's characters and the module's tables.
//
// `attack` is the number the game's own menus show; a battle reckons with
// each hand's (rules.h, Totals). Where the original gives up half way because
// the bag is full, the other hand empty already, here nothing is changed.
// Not here: what worn things do in a battle besides (statuses that are always
// on, races, the 32 further effects), and a story that fixes or frees a place.
#include "equipment.h"
#include "rules.h"
#include <algorithm>
#include <stdexcept>
#include <string>

namespace seraph::neutral {
namespace {
constexpr std::string_view me="ffd-equipment";
constexpr std::array<std::string_view,5> five{"strength","speed","vitality","intellect","mind"},fiveMore{"str_bonus","spd_bonus","vit_bonus","int_bonus","mnd_bonus"};
constexpr std::array<std::string_view,ffdwear::parts> begins{"right_hand","left_hand","head","body","accessory"};
constexpr std::array<std::string_view,6> brought{"attack","accuracy","defence","evasion","magic_defence","magic_evasion"};
constexpr std::string_view bagFull="The bag has no room for what is worn now.";

class FfdEquipment final:public Provider,public EquipmentDoor {
public:
    explicit FfdEquipment(const Tables& t):kinds_(reads(t,me,"jobs","equip_type_mask")),class_(reads(t,me,"jobs","equip_class")),
        left_(reads(t,me,"characters","left_handed")),fixed_(reads(t,me,"characters","equipment_lock")),ability_(reads(t,me,"items","ability")){
        all_.resize(t.table("items").rows);
        const auto fill=[&](std::string_view column,auto&& at){
            const auto& c=reads(t,me,"items",column);
            for(std::size_t i=0;i<all_.size();++i){auto& to=at(all_[i]);to=std::remove_reference_t<decltype(to)>(c.number(i));}
        };
        using ffdwear::Item;
        fill("item_type",[](Item& i)->int&{return i.kind;});fill("item_flags",[](Item& i)->int&{return i.marks;});fill("job_mask",[](Item& i)->std::uint32_t&{return i.jobs;});
        constexpr std::array<std::string_view,4> strength{"primary_stat","accuracy","mdef","mevade"};
        for(std::size_t k=0;k<4;++k)fill(strength[k],[k](Item& i)->int&{return i.strength[k];});
        for(std::size_t k=0;k<5;++k)fill(fiveMore[k],[k](Item& i)->int&{return i.lifts[k];});
        fill("element",[](Item& i)->int&{return i.element;});fill("elem_half",[](Item& i)->int&{return i.half;});fill("elem_null",[](Item& i)->int&{return i.none;});fill("elem_absorb",[](Item& i)->int&{return i.absorbed;});
        fill("race",[](Item& i)->int&{return i.race;});fill("status_mask",[](Item& i)->int&{return i.status;});fill("auto_status",[](Item& i)->std::uint32_t&{return i.always;});
        fill("mod_type",[](Item& i)->int&{return i.effect;});fill("mod_value",[](Item& i)->int&{return i.much;});
        for(std::size_t k=0;k<begins.size();++k){
            begins_[k]=&reads(t,me,"characters",begins[k]);
            for(const auto item:begins_[k]->numbers)if(item>=0&&std::size_t(item)>=all_.size())throw std::runtime_error("The module's table \"characters\" has somebody wear an item that is not there.");
        }
    }
    void bring(ValueList& values) const override {for(const auto name:brought){ValueRule rule;rule.name=name;rule.provider=me;rule.least=0;values.add(std::move(rule));}}
    void bind(const ValueList& values) override {
        for(std::size_t i=0;i<five.size();++i)fiveAt_[i]=std::size_t(values.need(five[i],me));
        for(std::size_t i=0;i<brought.size();++i)at_[i]=std::size_t(values.need(brought[i],me));
    }
    void meet(const Doors& doors) override {
        bag_=doors.bag;cells_=doors.cells;
        if(!bag_)throw std::runtime_error("This game's rules do not fit together: ffd-equipment needs the door items, which no provider of the ruleset offers.");
    }
    void begin(Character& c) const override {
        for(std::size_t k=0;k<begins_.size();++k){const auto item=begins_[k]->number(std::size_t(c.row));c.worn[k]=item>0?int(item):-1;}
    }
    // What is worn lifts the five values one after the other, each time kept between 1 and 255, after the abilities had their say.
    void settle(const Character& c,const Stage& s,Worth& w) const override {
        std::array<int,5> values{};
        for(std::size_t i=0;i<values.size();++i){const auto v=fiveAt_[i];values[i]=s.base[v]+share(s.base[v],s.percent[v])+s.plain[v];}
        const auto t=ffdwear::totals(values,c.level,wearer(c),worn(c),all_);
        for(std::size_t i=0;i<values.size();++i)w.values[fiveAt_[i]]=t.values[i];
        w.weaponAttack=t.attack;
        w.values[at_[0]]=ffdwear::shownAttack(t.attack,t.values[0],c.level);
        w.values[at_[1]]=t.accuracy;
        for(std::size_t i=0;i<t.guards.size();++i)w.values[at_[2+i]]=t.guards[i];
        w.hitsWith|=std::uint32_t(t.hitsWith);w.weakTo|=std::uint32_t(t.weakTo);w.halves|=std::uint32_t(t.halves);w.nothingFrom|=std::uint32_t(t.nothingFrom);w.healedBy|=std::uint32_t(t.healedBy);
        w.gives|=t.gives;w.keepsOut|=t.keepsOut;
    }
    const EquipmentDoor* equipment() const override {return this;}

    const std::vector<Place>& places() const override {
        static const std::vector<Place> list{{"right hand","items",true},{"left hand","items",true},{"head","items",true},{"body","items",true},{"accessory","items",true}};
        return list;
    }
    std::size_t count(std::size_t) const override {return all_.size();}
    // By who it is alone, nobody can say: the job decides, and what else is worn.
    bool mayWear(int,std::size_t,int row) const override {return row<0;}
    bool mayWearNow(const Character& c,std::size_t place,int row) const override {
        if(place>=ffdwear::parts)return false;
        if(row>=0)return ffdwear::mayWear(all_,wearer(c),worn(c),int(place),row);
        return closed(c,place).empty()&&(c.worn[place]<0||all_[std::size_t(c.worn[place])].kind!=ffdwear::keepsake);
    }
    std::vector<int> among(const Character& c,std::size_t place,const std::vector<int>& rows) const override {
        std::vector<int> out;
        const auto who=wearer(c);
        const auto now=worn(c);
        for(const int row:rows)if(row>=0&&ffdwear::mayWear(all_,who,now,int(place),row))out.push_back(row);
        return out;
    }
    std::string closed(const Character& c,std::size_t place) const override {
        const auto who=wearer(c);
        if(ffdwear::open(all_,who,worn(c),int(place)))return {};
        return who.fixed>>place&1U?"This place cannot be changed.":"The weapon in the other hand takes both.";
    }
    std::vector<std::string_view> orders(std::size_t place) const override {
        if(place<ffdwear::hands)return {"Attack","Shields first","Type"};
        return {"Defence","Magic defence","Type"};
    }
    void sort(std::vector<int>& rows,std::size_t place,int order) const override {ffdwear::sort(rows,ffdwear::listOrder(int(place),order),all_);}
    std::vector<int> grants(const Character& c) const override {
        std::vector<int> out;
        for(const int item:worn(c))if(item)if(const auto ability=ability_.number(std::size_t(item)))out.push_back(int(ability));
        return out;
    }
    bool changes() const override {return true;}
    std::string wear(Game& game,int character,std::size_t place,int row) const override {
        auto& c=game.characters.at(std::size_t(character));
        if(auto why=closed(c,place);!why.empty())return why;
        auto now=worn(c);
        auto bag=bagOf(game);
        if(row<0){
            if(!mayWearNow(c,place,row))return "This cannot be taken off.";
            if(now[place]&&!ffdwear::takeOff(all_,now,bag,int(place)))return std::string(bagFull);
        }else{
            const auto who=wearer(c);
            if(!ffdwear::mayWear(all_,who,now,int(place),row))return "That cannot be worn there by this character.";
            if(bag.count(row)<1)return "The bag holds none of it.";
            if(ffdwear::wear(all_,who,now,bag,int(place),row)!=ffdwear::Done::yes)return std::string(bagFull);
        }
        put(c,now);
        return {};
    }
    std::string strongest(Game& game,int character) const override {
        auto& c=game.characters.at(std::size_t(character));
        auto now=worn(c);
        auto bag=bagOf(game);
        const auto again=[&](const ffdwear::Worn& then){auto changed=c;put(changed,then);return wearer(changed);};
        if(!ffdwear::strongest(all_,again,now,bag))return std::string(bagFull);
        put(c,now);
        return {};
    }
    std::string undress(Game& game,int character) const override {
        auto& c=game.characters.at(std::size_t(character));
        auto now=worn(c);
        auto bag=bagOf(game);
        if(!ffdwear::takeAllOff(all_,wearer(c),now,bag))return std::string(bagFull);
        put(c,now);
        return {};
    }
    bool canHoldAll(const Game& game,int character) const override {
        auto& any=const_cast<Game&>(game); // it is only asked how many there are
        return ffdwear::canTakeAllOff(worn(game.characters.at(std::size_t(character))),bagOf(any));
    }
private:
    ffdwear::Worn worn(const Character& c) const {
        ffdwear::Worn out{};
        for(std::size_t k=0;k<out.size()&&k<c.worn.size();++k)if(c.worn[k]>=0){
            if(std::size_t(c.worn[k])>=all_.size())throw std::runtime_error("A character wears item "+std::to_string(c.worn[k])+", and the module has "+std::to_string(all_.size())+".");
            out[k]=c.worn[k];
        }
        return out;
    }
    static void put(Character& c,const ffdwear::Worn& now){for(std::size_t k=0;k<now.size();++k)c.worn[k]=now[k]>0?now[k]:-1;}
    ffdwear::Wearer wearer(const Character& c) const {
        ffdwear::Wearer out;
        if(c.job>=0&&std::size_t(c.job)<kinds_.numbers.size()){out.kinds=std::uint32_t(kinds_.number(std::size_t(c.job)));out.jobClass=int(class_.number(std::size_t(c.job)));}
        if(cells_){const auto lets=cells_->lets(c);out.kinds|=lets.kinds;out.bothHands=lets.bothHands;out.twoWeapons=lets.twoWeapons;}
        out.fixed=unsigned(fixed_.number(std::size_t(c.row)));out.leftHanded=left_.number(std::size_t(c.row))==1;
        return out;
    }
    ffdwear::Bag bagOf(Game& game) const {
        const auto number=[this](int item){return bag_->number("items",item);};
        return {[this,&game,number](int item){const int n=number(item);return n<0?0:bag_->count(game,n);},
            [this,&game,number](int item){const int n=number(item);return n>=0&&all_[std::size_t(item)].kind!=ffdwear::keepsake&&bag_->add(game,n,1)==1;},
            [this,&game,number](int item){if(const int n=number(item);n>=0)bag_->take(game,n,1);},
            [this,&game]{
                std::vector<int> out;
                for(const auto& place:game.bag)if(place.number>=0)if(const auto* kind=bag_->kindOf(place.number);kind&&kind->table=="items")out.push_back(place.number-kind->first);
                return out;
            }};
    }
    ffdwear::Items all_;
    const Column &kinds_,&class_,&left_,&fixed_,&ability_;
    std::array<const Column*,ffdwear::parts> begins_{};
    std::array<std::size_t,5> fiveAt_{};
    std::array<std::size_t,6> at_{};
    const BagDoor* bag_=nullptr;
    const CellsDoor* cells_=nullptr;
};
}
std::unique_ptr<Provider> makeFfdEquipment(const Tables& tables){return std::make_unique<FfdEquipment>(tables);}
}
