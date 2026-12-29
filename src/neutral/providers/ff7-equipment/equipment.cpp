// Final Fantasy VII: weapon, armour and accessory, and the Materia slots of
// weapon and armour.
//
// Equal, case for case, to the part "person and equipment" of FFSentinel
// tools/ff7_materia.py (work_out), read from the game's routine at 80020058:
// what is worn lifts the six values, says with which elements and statuses a
// blow comes and which are kept out, and gives attack and defence their
// start. The numbers themselves are reckoned by the core (core/values.h) as
// the routine at 8001786C reckons them.
#include "equipment.h"
#include <algorithm>
#include <array>
#include <stdexcept>

namespace seraph::neutral {
namespace {
constexpr std::string_view me="ff7-equipment";
enum {weapon,armour,accessory};
constexpr std::array<std::string_view,6> six{"strength","vitality","magic","spirit","dexterity","luck"};
constexpr int allRound=25; // the accessory that lifts all six, known to the routine by its number
constexpr int noStatus=0x41;

class Ff7Equipment final:public Provider,public EquipmentDoor,public SocketsDoor {
public:
    explicit Ff7Equipment(const Tables& t):
        weapons_(t.table("weapons").rows),armours_(t.table("armour").rows),accessories_(t.table("accessories").rows),
        wAttack_(reads(t,me,"weapons","attack")),wStatus_(reads(t,me,"weapons","status")),wGrowth_(reads(t,me,"weapons","growth")),
        wElements_(reads(t,me,"weapons","elements")),wAttributes_(reads(t,me,"weapons","attributes")),wGains_(reads(t,me,"weapons","gains")),
        wSlots_(reads(t,me,"weapons","slots")),
        aAnswer_(reads(t,me,"armour","element_effect")),aDefence_(reads(t,me,"armour","defence")),aStatus_(reads(t,me,"armour","status")),
        aGrowth_(reads(t,me,"armour","growth")),aElements_(reads(t,me,"armour","elements")),aAttributes_(reads(t,me,"armour","attributes")),
        aGains_(reads(t,me,"armour","gains")),aSlots_(reads(t,me,"armour","slots")),
        cAttributes_(reads(t,me,"accessories","attributes")),cGains_(reads(t,me,"accessories","gains")),cAnswer_(reads(t,me,"accessories","element_effect")),
        cElements_(reads(t,me,"accessories","elements")),cStatuses_(reads(t,me,"accessories","statuses")),
        who_{&reads(t,me,"weapons","characters"),&reads(t,me,"armour","characters"),&reads(t,me,"accessories","characters")},
        start_{&reads(t,me,"starting_characters","weapon"),&reads(t,me,"starting_characters","armour"),&reads(t,me,"starting_characters","accessory")},
        starts_(t.table("starting_characters").rows){
        const auto each=[](const Column& column,std::size_t rows,std::size_t many,const char* table){
            for(std::size_t row=0;row<rows;++row)if(column.listSize(row)!=many)
                throw std::runtime_error(std::string("The module's table \"")+table+"\" has a row whose \""+column.name+"\" is not "+std::to_string(many)+" long.");
        };
        each(wAttributes_,weapons_,4,"weapons");each(wGains_,weapons_,4,"weapons");each(wSlots_,weapons_,8,"weapons");
        each(aAttributes_,armours_,4,"armour");each(aGains_,armours_,4,"armour");each(aSlots_,armours_,8,"armour");
        each(cAttributes_,accessories_,2,"accessories");each(cGains_,accessories_,2,"accessories");
    }
    void bring(ValueList& values) const override {
        const std::array<std::pair<std::string_view,std::string_view>,4> mine{{{"attack","strength"},{"defence","vitality"},
                                                                              {"magic_attack","magic"},{"magic_defence","spirit"}}};
        for(std::size_t i=0;i<mine.size();++i){
            ValueRule rule;rule.name=mine[i].first;rule.provider=me;rule.plus=values.need(mine[i].second,me);
            if(i<2)rule.most=255;
            values.add(std::move(rule));
        }
    }
    void bind(const ValueList& values) override {
        for(std::size_t i=0;i<six.size();++i)six_[i]=std::size_t(values.need(six[i],me));
        attack_=std::size_t(values.need("attack",me));defence_=std::size_t(values.need("defence",me));
    }
    void stage(const Character& c,Stage& s) const override {
        const auto w=row(c,weapon,weapons_),a=row(c,armour,armours_);
        std::array<int,6> more{};
        const auto lift=[&](std::int64_t which,std::int64_t much){if(which<6)more[std::size_t(which)]=int((more[std::size_t(which)]+much)&0xFF);};
        // What an element does to who wears this: 0 heals, 1 nothing, 2 half.
        const auto take=[&](std::int64_t answer,std::int64_t bits){
            if(answer==0)s.healedBy|=std::uint32_t(bits);else if(answer==1)s.nothingFrom|=std::uint32_t(bits);else if(answer==2)s.halves|=std::uint32_t(bits);
        };
        for(std::size_t i=0;i<4;++i)lift(wAttributes_.listValue(w,i),wGains_.listValue(w,i));
        for(std::size_t i=0;i<4;++i)lift(aAttributes_.listValue(a,i),aGains_.listValue(a,i));
        s.hitsWith|=std::uint32_t(wElements_.number(w));
        if(wStatus_.number(w)<noStatus)s.gives|=1u<<(wStatus_.number(w)&31);
        take(aAnswer_.number(a),aElements_.number(a));
        if(aStatus_.number(a)<noStatus)s.keepsOut|=1u<<(aStatus_.number(a)&31);
        const int worn=c.worn[accessory];
        if(worn>=0){
            const auto x=row(c,accessory,accessories_);
            for(std::size_t i=0;i<2;++i)lift(cAttributes_.listValue(x,i),cGains_.listValue(x,i));
            take(cAnswer_.number(x),cElements_.number(x));
            s.keepsOut|=std::uint32_t(cStatuses_.number(x));
        }
        for(std::size_t i=0;i<6;++i)s.base[six_[i]]=std::min(255,s.base[six_[i]]+more[i]+(worn==allRound?(i==5?10:15):0));
        s.base[attack_]=int(wAttack_.number(w));
        s.base[defence_]=int(aDefence_.number(a));
    }
    void begin(Character& c) const override {
        if(c.row<0||std::size_t(c.row)>=starts_)throw std::logic_error("ff7-equipment: no such character");
        for(std::size_t place=0;place<3;++place){
            const auto worn=start_[place]->number(std::size_t(c.row));
            c.worn[place]=worn==0xFF?-1:int(worn);
        }
    }
    const EquipmentDoor* equipment() const override {return this;}
    const SocketsDoor* sockets() const override {return this;}
    std::size_t count(std::size_t place) const override {return place==weapon?weapons_:place==armour?armours_:accessories_;}
    bool mayWear(int characterRow,std::size_t place,int row) const override { // a bit for each character says who can
        if(place>accessory||characterRow<0||characterRow>15)return false;
        if(row<0)return place==accessory;
        return std::size_t(row)<count(place)&&(who_[place]->number(std::size_t(row))>>characterRow&1);
    }

    const std::vector<Place>& places() const override {
        static const std::vector<Place> list{{"weapon","weapons",false},{"armour","armour",false},{"accessory","accessories",true}};
        return list;
    }
    std::size_t most() const override {return 16;}
    std::vector<std::pair<int,Socket>> sockets(const Character& c) const override {
        std::vector<std::pair<int,Socket>> out;
        for(const int place:{int(weapon),int(armour)}){
            const auto r=row(c,place,place==weapon?weapons_:armours_);
            const auto& slots=place==weapon?wSlots_:aSlots_;
            const auto growth=(place==weapon?wGrowth_:aGrowth_).number(r);
            for(std::size_t k=0;k<8;++k){
                if(slots.listValue(r,k)==0)continue;
                Socket socket;socket.place=place;socket.growth=growth<4?int(growth):1;socket.guards=place==armour;
                const std::size_t first=k&~std::size_t(1);
                const auto left=slots.listValue(r,first),right=slots.listValue(r,first+1);
                if((left==2&&right==3)||(left==6&&right==7))socket.partner=int(place*8+int(k^1));
                out.push_back({place*8+int(k),socket});
            }
        }
        // A partner is named by its number among the stones; say it by its place in this list.
        for(auto& entry:out)if(entry.second.partner>=0){
            const int want=entry.second.partner;
            const auto at=std::find_if(out.begin(),out.end(),[&](const auto& e){return e.first==want;});
            entry.second.partner=at==out.end()?-1:int(at-out.begin());
        }
        return out;
    }
    int growthAt(const Character& c,std::size_t stone) const override {
        const auto growth=stone<8?wGrowth_.number(row(c,weapon,weapons_)):aGrowth_.number(row(c,armour,armours_));
        return growth<4?int(growth):1;
    }
private:
    static std::size_t row(const Character& c,int place,std::size_t rows){
        const int worn=c.worn.at(std::size_t(place));
        if(worn<0||std::size_t(worn)>=rows)
            throw std::runtime_error("A character wears number "+std::to_string(worn)+" as "+(place==weapon?"weapon":place==armour?"armour":"accessory")+
                                     ", and the module has "+std::to_string(rows)+".");
        return std::size_t(worn);
    }
    std::size_t weapons_,armours_,accessories_;
    const Column &wAttack_,&wStatus_,&wGrowth_,&wElements_,&wAttributes_,&wGains_,&wSlots_;
    const Column &aAnswer_,&aDefence_,&aStatus_,&aGrowth_,&aElements_,&aAttributes_,&aGains_,&aSlots_;
    const Column &cAttributes_,&cGains_,&cAnswer_,&cElements_,&cStatuses_;
    std::array<const Column*,3> who_,start_;
    std::size_t starts_;
    std::array<std::size_t,6> six_{};
    std::size_t attack_=0,defence_=0;
};
}
std::unique_ptr<Provider> makeFf7Equipment(const Tables& tables){return std::make_unique<Ff7Equipment>(tables);}
}
