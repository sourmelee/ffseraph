// Final Fantasy VIII: spells junctioned to values, elements and statuses,
// commands and abilities set, and what the guardians with a character open.
//
// Equal, case for case, to FFSentinel tools/ff8_junction.py (work_out:
// 80022E08 and 800231E0 of the main program) and tools/ff8_use.py (Opened,
// fits, junction, auto, set_ability, give_gf, take_gf, leave: the page of
// junctioning, 801EE494, 801E6F30, 801F776C, 801E7BA4, 801E5D60, 801E5FCC,
// 801E72CC, 801E76DC, 801E6CCC).
#include "junction.h"
#include <algorithm>
#include <array>
#include <stdexcept>

namespace seraph::neutral {
namespace {
constexpr std::string_view me="ff8-junction";
// The nineteen places, by number: nine values, element and status of the
// blow, four against elements, four against statuses.
enum {values=9,evadeValue=6,hitsElement=9,hitsStatus=10,placesMost=19};
constexpr std::size_t elementsAt=11,statusesAt=15;
constexpr std::array<std::string_view,values> valueNames{"hp","strength","vitality","magic","spirit","speed","evade","hit","luck"};
constexpr int against=4,commandPlaces=3,abilityPlaces=4;
// Kinds of the table of abilities.
enum {opensPlaces=0,isCommand=1,lifts=2,switchesOn=3,forParty=4};
// What an ability of the first kind opens, as bits: the places up to the
// status of the blow, then how many against elements and statuses and how
// many abilities can be set, the last that is there counts.
constexpr std::array<std::pair<std::uint32_t,int>,3> elementsOpen{{{0x800,1},{0x2000,2},{0x4000,4}}},statusesOpen{{{0x1000,1},{0x8000,2},{0x10000,4}}};
constexpr std::array<std::pair<std::uint32_t,int>,2> abilitiesOpen{{{0x20000,3},{0x40000,4}}};
constexpr int abilitiesAlways=2;
// Commands of battle: the first is Attack, or Mug with the ability of that name.
constexpr int attack=1,mug=12;
constexpr std::uint32_t mugs=1;
// Which places are served when the spells are chosen by themselves; eleven
// and twelve stand for the four places each (801EEA84, 801EEA94, 801EEAA4).
constexpr std::array<std::array<int,13>,3> served{{{1,5,6,7,8,0,2,3,4,9,10,11,12},{3,5,0,1,2,4,6,7,8,9,10,11,12},{0,2,4,6,10,12,1,3,5,7,8,9,11}}};
int ones(std::uint32_t v){int n=0;for(;v;v&=v-1)++n;return n;}
template<std::size_t N> int last(const std::array<std::pair<std::uint32_t,int>,N>& steps,std::uint32_t bits){
    int out=0;
    for(const auto& [bit,many]:steps)if(bits&bit)out=many;
    return out;
}

class Ff8Junction final:public Provider,public JunctionDoor {
public:
    explicit Ff8Junction(const Tables& tables){
        const std::size_t spells=tables.table("magic").rows,abilities=tables.table("abilities").rows,characters=tables.table("characters").rows;
        spells_.resize(spells);
        for(std::size_t v=0;v<values;++v){
            const auto& column=reads(tables,me,"magic","gives_"+std::string(valueNames[v]));
            for(std::size_t row=0;row<spells;++row)spells_[row].gives[v]=int(column.number(row));
        }
        const auto number=[&](std::string_view column,auto member){
            const auto& c=reads(tables,me,"magic",column);
            for(std::size_t row=0;row<spells;++row)spells_[row].*member=int(c.number(row));
        };
        number("attack_element",&Gives::hitElements);number("attack_element_share",&Gives::hitElementShare);
        number("defence_elements",&Gives::elements);number("defence_element_share",&Gives::elementShare);
        number("attack_statuses",&Gives::hitStatuses);number("attack_status_chance",&Gives::hitStatusChance);
        number("defence_statuses",&Gives::statuses);number("defence_status_share",&Gives::statusShare);
        const auto &kind=reads(tables,me,"abilities","kind"),&numbers=reads(tables,me,"abilities","values");
        for(std::size_t row=0;row<abilities;++row){
            Ability a;
            a.kind=int(kind.number(row));
            if(numbers.listSize(row)!=3)throw std::runtime_error("The module's table \"abilities\" has a row whose \"values\" is not three long.");
            for(std::size_t k=0;k<3;++k)a.numbers[k]=int(numbers.listValue(row,k));
            abilities_.push_back(a);
        }
        const auto &commands=reads(tables,me,"starting_characters","commands"),&set=reads(tables,me,"starting_characters","abilities"),
            &junctions=reads(tables,me,"starting_characters","junctions");
        for(std::size_t row=0;row<characters;++row){
            if(commands.listSize(row)<commandPlaces||set.listSize(row)<abilityPlaces||junctions.listSize(row)<placesMost)
                throw std::runtime_error("The module's table \"starting_characters\" has a row of another size.");
            Set s;
            const auto some=[](long long v){return v?int(v):-1;}; // number 0 is none
            for(std::size_t k=0;k<commandPlaces;++k)s.commands.push_back(some(commands.listValue(row,k)));
            for(std::size_t k=0;k<abilityPlaces;++k)s.abilities.push_back(some(set.listValue(row,k)));
            for(std::size_t k=0;k<placesMost;++k)s.junctions.push_back(some(junctions.listValue(row,k)));
            first_.push_back(std::move(s));
        }
        for(std::size_t v=0;v<values;++v)places_.push_back({std::string(valueNames[v]),JunctionPlace::Kind::value,-1});
        places_.push_back({"element_attack",JunctionPlace::Kind::hitsElement,-1});
        places_.push_back({"status_attack",JunctionPlace::Kind::hitsStatus,-1});
        for(int k=1;k<=against;++k)places_.push_back({"element_defence_"+std::to_string(k),JunctionPlace::Kind::againstElement,-1});
        for(int k=1;k<=against;++k)places_.push_back({"status_defence_"+std::to_string(k),JunctionPlace::Kind::againstStatus,-1});
    }
    void bind(const ValueList& list) override {
        for(std::size_t v=0;v<values;++v)places_[v].value=list.need(valueNames[v],me);
    }
    void meet(const Doors& doors) override {
        stocks_=doors.stocks;guardians_=doors.guardians;
        if(!stocks_||!guardians_)throw std::runtime_error("This game's rules do not fit together: ff8-junction needs spells held by number and guardians.");
    }
    void begin(Character& c) const override {
        if(c.row<0||std::size_t(c.row)>=first_.size())throw std::logic_error("ff8-junction: no such character");
        const auto& s=first_[std::size_t(c.row)];
        c.setCommands=s.commands;c.setAbilities=s.abilities;c.junctions=s.junctions;
    }
    // A value with what a spell gives stays under 256 before the hundredths of
    // the abilities, and after them. The game keeps the hundredths in one byte.
    void stage(const Character& c,Stage& s) const override {
        for(std::size_t v=0;v<values;++v){
            const auto at=std::size_t(places_[v].value);
            int hundredths=100;
            for(const int a:c.setAbilities)if(const auto* one=ability(a);one&&one->kind==lifts&&one->numbers[0]==int(v))hundredths+=one->numbers[1];
            hundredths&=0xFF;
            const auto [spell,many]=stands(c,v);
            const int given=spell?spell->gives[v]*many:0;
            if(v==0)s.base[at]+=given;
            else s.base[at]=std::min(255,s.base[at]+given/100);
            if(hundredths>=100||v==evadeValue)s.percent[at]+=hundredths-100; // evade is settled by who brings it
            else s.base[at]=s.base[at]*hundredths/100;
        }
        for(const int a:c.setAbilities)if(const auto* one=ability(a);one&&one->kind==switchesOn)
            s.abilities.marks|=std::uint32_t(one->numbers[0]|one->numbers[1]<<8|one->numbers[2]<<16);
        s.abilities.commands="commands";
        s.abilities.menu.assign(1,Command{s.abilities.marks&mugs?mug:attack,0,0});
        for(const int a:c.setCommands){
            const auto* one=ability(a);
            s.abilities.menu.push_back(one&&one->kind==isCommand?std::optional<Command>(Command{one->numbers[0],0,0}):std::nullopt);
        }
    }
    void settle(const Character& c,const Stage&,Worth& w) const override {
        if(const auto [spell,many]=stands(c,hitsElement);spell){w.hitsWith=std::uint32_t(spell->hitElements);w.hitsShare=spell->hitElementShare*many/100&0xFF;}
        if(const auto [spell,many]=stands(c,hitsStatus);spell){w.gives=std::uint32_t(spell->hitStatuses);w.givesChance=spell->hitStatusChance*many/100;}
        w.elements.assign(elementNames_.size(),0);w.statuses.assign(statusNames_.size(),0);
        for(int k=0;k<against;++k){
            if(const auto [spell,many]=stands(c,elementsAt+std::size_t(k));spell)
                for(std::size_t e=0;e<w.elements.size();++e)if(spell->elements>>e&1)w.elements[e]=std::min(200,w.elements[e]+spell->elementShare*many/100);
            if(const auto [spell,many]=stands(c,statusesAt+std::size_t(k));spell)
                for(std::size_t e=0;e<w.statuses.size();++e)if(spell->statuses>>e&1)w.statuses[e]=std::min(100,w.statuses[e]+spell->statusShare*many/100);
        }
    }
    const JunctionDoor* junction() const override {return this;}

    const std::vector<JunctionPlace>& places() const override {return places_;}
    const std::vector<int>& order() const override {return order_;}
    const std::vector<std::string>& elements() const override {return elementNames_;}
    const std::vector<std::string>& statuses() const override {return statusNames_;}
    const std::vector<std::string>& wishes() const override {return wishes_;}
    std::string_view abilities() const override {return "abilities";}
    Opened opened(const Game& game,int character) const override {
        Opened out;
        std::uint32_t bits=0;
        int againstElements=0,againstStatuses=0,set=abilitiesAlways;
        const auto with=game.characters.at(std::size_t(character)).guardians;
        for(std::size_t i=0;i<guardians_->count();++i)if(with>>i&1){
            std::uint32_t mine=0;
            for(const auto& one:guardians_->list(game,int(i),false))if(const auto* a=ability(one.ability);a&&a->kind==opensPlaces)
                mine|=std::uint32_t(a->numbers[0]|a->numbers[1]<<8|a->numbers[2]<<16);
            out.known|=game.guardians[i].knows;
            bits|=mine;
            againstElements=std::max(againstElements,last(elementsOpen,mine));againstStatuses=std::max(againstStatuses,last(statusesOpen,mine));
            set=std::max(set,last(abilitiesOpen,mine));
        }
        out.places.assign(placesMost,false);
        for(std::size_t p=0;p<placesMost;++p)
            out.places[p]=p<elementsAt?bits>>p&1:p<statusesAt?int(p)-int(elementsAt)<againstElements:int(p)-int(statusesAt)<againstStatuses;
        out.commands=commandPlaces;out.abilities=std::size_t(set);
        return out;
    }
    bool fits(int spell,std::size_t place) const override {
        if(spell<0||std::size_t(spell)>=spells_.size()||place>=placesMost)return false;
        const auto& s=spells_[std::size_t(spell)];
        return (place<values?s.gives[place]:place==hitsElement?s.hitElements:place==hitsStatus?s.hitStatuses:place<statusesAt?s.elements:s.statuses)!=0;
    }
    bool junction(Game& game,int character,std::size_t place,int spell) const override {
        auto& c=game.characters.at(std::size_t(character));
        if(place>=placesMost||!opened(game,character).places[place]||!stocks_->held(c,spell)||!fits(spell,place))return false;
        const bool there=c.junctions[place]==spell;
        std::replace(c.junctions.begin(),c.junctions.end(),spell,-1);
        if(!there)c.junctions[place]=spell;
        return true;
    }
    void automatic(Game& game,int character,std::size_t wish) const override {
        auto& c=game.characters.at(std::size_t(character));
        const auto open=opened(game,character).places;
        std::fill(c.junctions.begin(),c.junctions.end(),-1);
        std::vector<HeldSpell> free;
        for(const auto& held:c.heldSpells)if(held.spell>=0&&held.count>0)free.push_back(held);
        const auto worth=[&](const HeldSpell& held,int kind){
            const auto& s=spells_.at(std::size_t(held.spell));
            return held.count*(kind<values?s.gives[std::size_t(kind)]:kind==hitsElement?s.hitElementShare*ones(std::uint32_t(s.hitElements)):
                kind==hitsStatus?s.hitStatusChance*ones(std::uint32_t(s.hitStatuses)):kind==11?s.elementShare*ones(std::uint32_t(s.elements)):s.statusShare*ones(std::uint32_t(s.statuses)));
        };
        for(const int kind:served.at(wish)){
            const std::size_t from=kind<11?std::size_t(kind):kind==11?elementsAt:statusesAt,to=kind<11?from+1:from+against;
            for(std::size_t place=from;place<to;++place)if(open[place]){
                auto best=free.end();int most=0;
                for(auto it=free.begin();it!=free.end();++it)if(const int v=worth(*it,kind);v>most){most=v;best=it;}
                if(best==free.end())continue;
                c.junctions[place]=best->spell;
                free.erase(best);
            }
        }
    }
    std::vector<int> offers(const Game& game,int character,std::size_t place) const override {
        const auto open=opened(game,character);
        std::vector<int> out;
        if(place<commandPlaces+open.abilities)
            for(std::size_t a=0;a<abilities_.size();++a)if(open.known[a]&&mayStand(int(a),place))out.push_back(int(a));
        return out;
    }
    bool set(Game& game,int character,std::size_t place,int one) const override {
        auto& c=game.characters.at(std::size_t(character));
        const auto open=opened(game,character);
        if(place>=commandPlaces+open.abilities)return false;
        if(one>=0&&(std::size_t(one)>=abilities_.size()||!open.known[std::size_t(one)]||!mayStand(one,place)))return false;
        auto& all=place<commandPlaces?c.setCommands:c.setAbilities;
        const std::size_t at=place<commandPlaces?place:place-commandPlaces;
        if(one==all[at])one=-1;
        if(one>=0)std::replace(all.begin(),all.end(),one,-1); // each stands once
        all[at]=one;
        return true;
    }
    bool give(Game& game,int character,int guardian,const Character* before) const override {
        auto& c=game.characters.at(std::size_t(character));
        if(guardian<0||std::size_t(guardian)>=game.guardians.size()||!game.guardians[std::size_t(guardian)].here||guardians_->with(game,guardian)>=0)return false;
        c.guardians|=1u<<guardian;
        if(before){c.setCommands=before->setCommands;c.setAbilities=before->setAbilities;}
        keep(c,opened(game,character));
        return true;
    }
    bool take(Game& game,int character,int guardian) const override {
        auto& c=game.characters.at(std::size_t(character));
        if(guardian<0||std::size_t(guardian)>=game.guardians.size()||!(c.guardians>>guardian&1))return false;
        const auto before=opened(game,character);
        c.guardians&=~(1u<<guardian);
        const auto now=opened(game,character);
        for(std::size_t p=0;p<elementsAt;++p)if(before.places[p]&&!now.places[p])c.junctions[p]=-1;
        closeUp(c.junctions,elementsAt,now.places);closeUp(c.junctions,statusesAt,now.places);
        stocks_->tidy(c);
        keep(c,now);
        return true;
    }
    void leave(Game& game,int character) const override {keep(game.characters.at(std::size_t(character)),opened(game,character));}
private:
    struct Gives {std::array<int,values> gives{};int hitElements=0,hitElementShare=0,elements=0,elementShare=0,hitStatuses=0,hitStatusChance=0,statuses=0,statusShare=0;};
    struct Ability {int kind=0;std::array<int,3> numbers{};};
    struct Set {std::vector<int> commands,abilities,junctions;};
    const Ability* ability(int row) const {return row<0||std::size_t(row)>=abilities_.size()?nullptr:&abilities_[std::size_t(row)];}
    bool mayStand(int one,std::size_t place) const {
        const int kind=abilities_[std::size_t(one)].kind;
        return place<commandPlaces?kind==isCommand:kind==lifts||kind==switchesOn||kind==forParty;
    }
    // The spell that stands at a place and how many the character holds.
    std::pair<const Gives*,int> stands(const Character& c,std::size_t place) const {
        const int spell=c.junctions[place];
        if(spell<0||std::size_t(spell)>=spells_.size())return {nullptr,0};
        return {&spells_[std::size_t(spell)],stocks_->held(c,spell)};
    }
    // Commands and abilities no guardian with the character knows are taken
    // out; the abilities close up, and those past the places there are go.
    void keep(Character& c,const Opened& open) const {
        const auto stays=[&](int one,std::size_t place){return one>=0&&open.known[std::size_t(one)]&&mayStand(one,place);};
        for(auto& one:c.setCommands)if(!stays(one,0))one=-1;
        std::vector<int> left;
        for(const int one:c.setAbilities)if(stays(one,commandPlaces)&&left.size()<open.abilities)left.push_back(one);
        left.resize(c.setAbilities.size(),-1);
        c.setAbilities=std::move(left);
    }
    // Four places of which fewer are open now: when one past them is in use, all close up and the rest go.
    static void closeUp(std::vector<int>& all,std::size_t at,const std::vector<bool>& open){
        std::vector<int> left;
        std::size_t many=0;
        bool past=false;
        for(std::size_t k=0;k<against;++k){
            if(open[at+k])++many;else past|=all[at+k]>=0;
            if(all[at+k]>=0)left.push_back(all[at+k]);
        }
        if(!past)return;
        for(std::size_t k=0;k<against;++k)all[at+k]=k<many&&k<left.size()?left[k]:-1;
    }
    std::vector<Gives> spells_;
    std::vector<Ability> abilities_;
    std::vector<Set> first_;
    std::vector<JunctionPlace> places_;
    std::vector<int> order_{0,1,2,3,4,5,6,7,8,9,11,12,13,14,10,15,16,17,18};
    std::vector<std::string> elementNames_{"Fire","Ice","Thunder","Earth","Poison","Wind","Water","Holy"};
    std::vector<std::string> statusNames_{"Death","Poison","Petrify","Blind","Silence","Berserk","Zombie","Sleep","Slow","Stop","Curse","Confuse","Drain"};
    std::vector<std::string> wishes_{"Attack","Magic","Defence"};
    const StocksDoor* stocks_=nullptr;
    const GuardiansDoor* guardians_=nullptr;
};
}
std::unique_ptr<Provider> makeFf8Junction(const Tables& tables){return std::make_unique<Ff8Junction>(tables);}
}
