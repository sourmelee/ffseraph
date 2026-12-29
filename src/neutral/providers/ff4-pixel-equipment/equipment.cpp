// Final Fantasy IV, Pixel Remaster: two hands, body, head, arms, and the
// numbers of battle that follow from who wears what.
//
// Equal, case for case, to FFSentinel tools/pr_rules_numbers.py (member_4,
// and the frame that adds the parts up and stops them at the game's limits),
// which is equal to the Steam program (ParameterProvider,
// PlayerCharacterParameter) on the bench. A thing worn is a row of the table
// `items`, which says whether it is a weapon or a piece of armour, and which.
#include "equipment.h"
#include <algorithm>
#include <array>
#include <stdexcept>

namespace seraph::neutral {
namespace {
constexpr std::string_view me="ff4-pixel-equipment";
enum {right,left,body,head,arms,placesOf}; // the game counts them from 1
enum {weaponKind=2,armourKind=3};          // items, kind
constexpr int real=1;                      // type_id of a weapon or a piece; 2 stands for an empty place
constexpr std::array<std::string_view,5> five{"strength","vitality","agility","intelligence","spirit"};
enum {strength,vitality,agility,intelligence,spirit};
constexpr int ninja=5,monk=11,bow=12,arrow=13,claws=18; // jobs and kinds of weapon the routine knows by their numbers
constexpr std::array<std::string_view,9> brings{"attack","blows","accuracy","defence","dodges","evasion","magic_defence","guards","magic_evasion"};
enum {attack,blows,accuracy,defence,dodges,evasion,magicDefence,guards,magicEvasion};

class Ff4PixelEquipment final:public Provider,public EquipmentDoor {
    struct Piece { // of either table, by its row
        const Column &type,&jobs,&parts,&evasion;
        std::array<const Column*,5> lifts{};
        std::size_t rows;
    };
public:
    explicit Ff4PixelEquipment(const Tables& t):
        status_(reads(t,me,"characters","status")),job_(reads(t,me,"character_status","job_id")),kind_(reads(t,me,"items","kind")),row_(reads(t,me,"items","row")),
        weapon_(piece(t,"weapon")),armour_(piece(t,"armor")),category_(reads(t,me,"weapon","category_type")),attack_(reads(t,me,"weapon","attack")),
        accuracy_(reads(t,me,"weapon","accuracy_rate")),defence_(reads(t,me,"armor","defense")),magicDefence_(reads(t,me,"armor","ability_defense")),
        magicEvasion_(reads(t,me,"armor","ability_evasion_rate")){
        for(std::size_t i=0;i<placesOf;++i){
            const auto n=std::to_string(i+1);
            start_[i]=&reads(t,me,"character_status","content_id"+n);
            fits_[i]=&reads(t,me,"parts_group","equip"+n+"_possible");
        }
        for(std::size_t j=1;j<accepts_.size();++j)accepts_[j]=&reads(t,me,"job_group","job"+std::to_string(j)+"_accept");
        parts_=t.table("parts_group").rows;groups_=t.table("job_group").rows;
        const auto &key=reads(t,me,"game_constant_int","key_name"),&value=reads(t,me,"game_constant_int","value1");
        const auto limit=[&](std::string_view name){
            for(std::size_t row=0;row<key.texts.size();++row)if(key.text(row)==name)return int(value.number(row));
            throw std::runtime_error("The module's table \"game_constant_int\" does not say "+std::string(name)+".");
        };
        for(const auto name:{"MAX_ATTACK","MAX_DEFENSE","MAX_ABILITY_DEFENSE","MAX_ACCURACY_RATE","MAX_ACCURACY_RATE_PERCENTAGE","MAX_EVASION_RATE",
                             "MAX_EVASION_RATE_PERCENTAGE","MAX_ABILITY_EVASION_RATE","MAX_ABILITY_EVASION_RATE_PERCENTAGE"})most_.push_back(limit(name));
        places_={{"Right hand","items",true},{"Left hand","items",true},{"Body","items",true},{"Head","items",true},{"Arms","items",true}};
        const auto records=t.table("character_status").rows;
        for(std::size_t row=0;row<kind_.numbers.size();++row){
            const auto k=kind_.number(row);
            if((k==weaponKind||k==armourKind)&&std::size_t(row_.number(row))>=(k==weaponKind?weapon_:armour_).rows)
                throw std::runtime_error("The module's table \"items\" names a weapon or a piece of armour that is not there (row "+std::to_string(row)+").");
        }
        for(const auto s:status_.numbers)if(s<0||std::size_t(s)>=records)throw std::runtime_error("The module's table \"characters\" names a row of \"character_status\" that is not there.");
    }
    void bring(ValueList& values) const override {
        for(const auto name:brings){ValueRule rule;rule.name=name;rule.provider=me;values.add(std::move(rule));}
    }
    void bind(const ValueList& values) override {
        for(std::size_t i=0;i<five.size();++i)five_[i]=std::size_t(values.need(five[i],me));
        for(std::size_t i=0;i<brings.size();++i)mine_[i]=std::size_t(values.need(brings[i],me));
    }
    void begin(Character& c) const override {
        const auto record=std::size_t(status_.number(std::size_t(c.row)));
        for(std::size_t i=0;i<placesOf;++i){
            const auto item=start_[i]->number(record);
            c.worn[i]=item>0&&std::size_t(item)<kind_.numbers.size()&&table(int(item))&&is(int(item))?int(item):-1;
        }
    }
    void stage(const Character& c,Stage& s) const override {
        for(const int item:c.worn)if(const auto* p=table(item))for(std::size_t i=0;i<5;++i)s.plain[five_[i]]+=int(p->lifts[i]->number(at(item)));
    }
    void settle(const Character& c,const Stage&,Worth& w) const override {
        const auto of=[&](int which){return w.values[five_[std::size_t(which)]];};
        const auto weapon=[&](std::size_t hand){const int item=c.worn[hand];return item>=0&&kind_.number(std::size_t(item))==weaponKind?int(at(item)):-1;};
        std::vector<std::size_t> armed; // rows of `weapon`, the right hand first
        int held=0;
        for(const std::size_t hand:{std::size_t(right),std::size_t(left)}){held+=c.worn[hand]>=0;if(weapon(hand)>=0)armed.push_back(std::size_t(weapon(hand)));}
        const auto has=[&](int kind){return std::any_of(armed.begin(),armed.end(),[&](std::size_t r){return category_.number(r)==kind;});};
        const bool bows=has(bow),arrows=has(arrow);
        int hit=0,aim=0,guard=0,ward=0,away=0,awayMagic=0;
        for(const auto r:armed){hit+=int(attack_.number(r));aim+=int(accuracy_.number(r));}
        for(const int item:c.worn)if(const auto* p=table(item)){
            away+=int(p->evasion.number(at(item)));
            if(p==&armour_){guard+=int(defence_.number(at(item)));ward+=int(magicDefence_.number(at(item)));awayMagic+=int(magicEvasion_.number(at(item)));}
        }
        const int job=int(job_.number(std::size_t(status_.number(std::size_t(c.row))))),L=c.level,S=of(strength);
        const bool ninjas=job==ninja&&armed.size()==2,clawed=job==monk&&armed.size()==2&&category_.number(armed[0])==claws&&category_.number(armed[1])==claws;
        int own=S/4+L/4+hit;
        if(ninjas)own=L/2+S/2+hit;
        else if(job==monk)own=L*2+S/4+2;
        else if(bows!=arrows)own=S/4+L/4+1; // a bow without arrows, or arrows without a bow
        else if(bows){
            int pull=0,point=0;
            for(const auto r:armed){if(category_.number(r)==bow)pull=int(attack_.number(r));if(category_.number(r)==arrow)point=int(attack_.number(r));}
            own=pull/2+point+S/4;
        }
        int sure=L/4+(armed.empty()?50:0);
        if(ninjas||clawed){sure=L/4;aim=aim/2;}
        else if(bows&&arrows){sure=L/4;for(const auto r:armed)if(category_.number(r)==bow){aim=int(accuracy_.number(r));break;}}
        else if(bows!=arrows){sure=L/4;aim=L/4+50;}
        const int mind=of(intelligence)+of(spirit);
        int bare=0;
        for(const std::size_t place:{std::size_t(body),std::size_t(head),std::size_t(arms)})bare+=c.worn[place]<0?10:0; // ten for each part that wears nothing
        const auto within=[&](int v,std::size_t limit){return std::clamp(v,0,most_[limit]);};
        const auto set=[&](int which,int v){w.values[mine_[std::size_t(which)]]=v;};
        set(attack,within(own,0));
        set(blows,1+S/8+of(agility)/16);
        set(accuracy,rate(within(within(sure,3)+aim,3),3));
        set(defence,within(within(of(vitality)/2,1)+guard,1));
        set(dodges,of(agility)/8+(held>int(armed.size())?L/16:0)); // with a shield the level counts too
        set(evasion,rate(within(std::min(bare,most_[5])+away,5),5));
        set(magicDefence,within(ward,2));
        set(guards,of(agility)/32+mind/32);
        set(magicEvasion,rate(within(rate(within(mind/8,7),7)+awayMagic,7),7));
    }
    const EquipmentDoor* equipment() const override {return this;}

    const std::vector<Place>& places() const override {return places_;}
    std::size_t count(std::size_t) const override {return kind_.numbers.size();}
    bool mayWear(int character,std::size_t place,int item) const override {
        if(character<0||std::size_t(character)>=status_.numbers.size()||place>=placesOf)return false;
        if(item<0)return true;
        const auto* p=std::size_t(item)<kind_.numbers.size()?table(item):nullptr;
        if(!p||!is(item))return false;
        const auto part=std::size_t(p->parts.number(at(item))),group=std::size_t(p->jobs.number(at(item)));
        const auto job=std::size_t(job_.number(std::size_t(status_.number(std::size_t(character)))));
        return part<parts_&&fits_[place]->number(part)&&group<groups_&&job>0&&job<accepts_.size()&&accepts_[job]->number(group);
    }
private:
    static Piece piece(const Tables& t,std::string_view table){
        Piece p{reads(t,me,table,"type_id"),reads(t,me,table,"equip_job_group_id"),reads(t,me,table,"parts_group_id"),reads(t,me,table,"evasion_rate"),{},t.table(table).rows};
        for(std::size_t i=0;i<5;++i)p.lifts[i]=&reads(t,me,table,five[i]);
        return p;
    }
    const Piece* table(int item) const {
        if(item<0)return nullptr;
        const auto k=kind_.number(std::size_t(item));
        return k==weaponKind?&weapon_:k==armourKind?&armour_:nullptr;
    }
    std::size_t at(int item) const {return std::size_t(row_.number(std::size_t(item)));}
    bool is(int item) const {return table(item)->type.number(at(item))==real;}
    // So many in a hundred of its limit, in the program's own single reals
    // (29 of 100 comes out as 28), stopped at the limit of hundredths behind it.
    int rate(int v,std::size_t limit) const {
        const float whole=float(most_[limit]);
        if(whole==0)return std::min(v?100:0,most_[limit+1]);
        const float part=float(v)/whole,hundred=part*100.f;
        return std::min(int(std::min(hundred,100.f)),most_[limit+1]);
    }
    const Column &status_,&job_,&kind_,&row_;
    Piece weapon_,armour_;
    const Column &category_,&attack_,&accuracy_,&defence_,&magicDefence_,&magicEvasion_;
    std::array<const Column*,placesOf> start_{},fits_{};
    std::array<const Column*,16> accepts_{}; // by job, from 1
    std::size_t parts_=0,groups_=0;
    std::vector<int> most_;
    std::vector<Place> places_;
    std::array<std::size_t,5> five_{};
    std::array<std::size_t,9> mine_{};
};
}
std::unique_ptr<Provider> makeFf4PixelEquipment(const Tables& tables){return std::make_unique<Ff4PixelEquipment>(tables);}
}
