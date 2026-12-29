// Final Fantasy VIII: what items and spells do outside battle, on characters
// and on guardians, and the statuses kept there.
//
// Equal, case for case, to FFSentinel tools/ff8_use.py (use_item, cast), read
// from the menus' programs: the page of items, 801E4394 with 801E3158,
// 801E37A4, 801E35B8, 801E3C1C and 801E42F8, and the page of magic, 801E6DD0
// with 801E6B8C and 801E6CCC. What an item does stands in its row (`use`: the
// kind, whom it is for as bits, two numbers), what a spell does in its own.
#include "use.h"
#include <algorithm>
#include <array>
#include <stdexcept>

namespace seraph::neutral {
namespace {
constexpr std::string_view me="ff8-use";
// What a character carries, as bits of the mood.
enum Status {down=1,poison=2,stone=4,blind=8,silence=0x10,berserk=0x20,zombie=0x40,rest=0x80,half=0x200,quarter=0x300};
constexpr std::array<std::pair<int,std::string_view>,6> words{{{poison,"Poison"},{stone,"Petrify"},{blind,"Blind"},{silence,"Silence"},{berserk,"Berserk"},{zombie,"Zombie"}}};
// Kinds of items; those of guardians stand three behind those of characters.
enum Kind {heals=0,raises=1,raisesWhole=2,healsGuardian=3,raisesGuardian=4,raisesGuardianWhole=5,tent=6,fonder=16,teaches=17,forGood=20,cures=21};
constexpr int allGuardians=255;
// Whom an item is for.
enum Whom {onCharacter=2,onGuardian=4,onAll=8,onBoth=16,othersToo=0x80};
// Kinds of spells the menu knows.
enum Kind8 {mends=3,lifeAgain=5,lifeWhole=6};
constexpr std::array<std::string_view,7> raised{"hp","strength","vitality","magic","spirit","speed","luck"}; // by the bits of an item that raises for good
constexpr int bondLeast=1000,bondMost=6000;

int hpOf(const Character& c){return c.mood&down?0:c.hp;}
// The marks low HP leave among the statuses.
int marked(int hp,int most,int mood){return hp<1?int(down):(mood&~int(quarter|down))|(hp<most>>2?int(quarter):hp<most>>1?int(half):0);}
void write(Character& c,int hp,int mood){c.hp=hp;c.mood=mood;}
bool heal(const Someone& s,int much,int cured,bool zombieStops=false){
    auto& c=*s.who;
    const int hp=hpOf(c),mood=c.mood;
    const bool stopped=(mood&zombie)&&!(cured&zombie);
    if(zombieStops&&stopped)return false;
    const int after=mood&down?hp:std::clamp(hp+(stopped?0:much),0,s.hpMost),marks=marked(after,s.hpMost,mood);
    const bool better=marks&cured;
    write(c,after,better?marks&~cured:marks);
    return hp!=after||better;
}
bool raise(const Someone& s,bool whole){
    if(!(s.who->mood&down))return false;
    const int hp=whole?s.hpMost:s.hpMost/8;
    write(*s.who,hp,marked(hp,s.hpMost,whole?s.who->mood:0));
    return true;
}
bool rested(const Someone& s){
    auto& c=*s.who;
    const bool nothing=hpOf(c)==s.hpMost&&(c.mood&rest)==c.mood;
    write(c,s.hpMost,c.mood&rest);
    return !nothing;
}

class Ff8Use final:public Provider,public UsesDoor {
public:
    explicit Ff8Use(const Tables& tables):items_(tables.table("items").rows),spells_(tables.table("magic").rows),characters_(tables.table("characters").rows),
        use_(reads(tables,me,"items","use")),menu_(reads(tables,me,"magic","menu")),kind_(reads(tables,me,"magic","kind")),power_(reads(tables,me,"magic","power")),
        statuses_(reads(tables,me,"magic","statuses_short")),mood_(reads(tables,me,"starting_characters","statuses")){
        for(std::size_t row=0;row<items_;++row)if(use_.listSize(row)!=4)throw std::runtime_error("The module's table \"items\" has a row whose \"use\" is not four long.");
        for(std::size_t row=0;row<spells_;++row)if(menu_.listSize(row)<1)throw std::runtime_error("The module's table \"magic\" has a row whose \"menu\" is empty.");
    }
    void bind(const ValueList& values) override {
        for(std::size_t i=0;i<raised.size();++i){at_[i]=std::size_t(values.need(raised[i],me));most_[i]=values[at_[i]].most;}
    }
    void meet(const Doors& doors) override {
        stocks_=doors.stocks;guardians_=doors.guardians;equipment_=doors.equipment;worth_=doors.worth;
        if(!stocks_||!guardians_)throw std::runtime_error("This game's rules do not fit together: ff8-use needs spells held by number and guardians.");
    }
    void begin(Character& c) const override {
        if(c.row<0||std::size_t(c.row)>=characters_)throw std::logic_error("ff8-use: no such character");
        c.mood=int(mood_.number(std::size_t(c.row)));
    }
    const UsesDoor* uses() const override {return this;}

    std::string_view table() const override {return "items";}
    bool offers(int row) const override {
        if(!there(row))return false;
        const int kind=what(row,0);
        return kind<=tent||kind==fonder||kind==teaches||kind==forGood||kind==cures;
    }
    bool forAll(int row) const override {return there(row)&&what(row,1)&(onAll|onBoth);}
    bool beyondParty(int row) const override {return forAll(row);}
    bool onGuardians(int row) const override {return there(row)&&what(row,1)&onGuardian;}
    bool onCharacters(int row) const override {return there(row)&&what(row,1)&onCharacter;}
    bool wantsSavePoint(int row) const override {return there(row)&&what(row,0)==tent;}
    bool casts(int number) const override {return number>=0&&std::size_t(number)<spells_&&menu_.listValue(std::size_t(number),0)&1;}
    bool spreads(int) const override {return false;} // a spell of the menu is for one character, always
    std::string hindered(const Character& c) const override {
        return c.mood&down?"Who is down cannot cast.":c.mood&stone?"Who is turned to stone cannot cast.":c.mood&silence?"Who is silenced cannot cast.":std::string();
    }
    std::vector<std::string> moods(const Character& c) const override {
        std::vector<std::string> out;
        for(const auto& [bit,word]:words)if(c.mood&bit)out.emplace_back(word);
        return out;
    }
    Used use(int row,const std::vector<Someone>& party,std::size_t target,bool) const override {
        const auto& s=party.at(target);
        if(!there(row)||!s.who)return Used::nothing;
        const int kind=what(row,0),a=what(row,2),b=what(row,3);
        const auto said=[](bool done){return done?Used::done:Used::nothing;};
        switch(kind){
        case heals:case healsGuardian:return said(heal(s,50*a,b,true));
        case raises:case raisesGuardian:return said(raise(s,false));
        case raisesWhole:case raisesGuardianWhole:return said(raise(s,true));
        case tent:return said(rested(s));
        case fonder:return said(fond(s,a,b,what(row,1)&othersToo));
        case teaches:return Used::nothing;
        case forGood:return said(lift(*s.who,a,b));
        case cures:return said(heal(s,50*a,b));
        default:return Used::unknown;
        }
    }
    Used useOnGuardian(Game& game,int row,int guardian) const override {
        if(!there(row))return Used::nothing;
        auto& g=game.guardians.at(std::size_t(guardian));
        const int kind=what(row,0),a=what(row,2),most=guardians_->hpMost(game,guardian),was=g.hp;
        switch(kind){
        case heals:case healsGuardian:if(g.hp>0)g.hp=std::min(most,g.hp+50*a);break;
        case raises:case raisesGuardian:if(g.hp)return Used::nothing;g.hp=most/8;return Used::done;
        case raisesWhole:case raisesGuardianWhole:if(g.hp)return Used::nothing;g.hp=most;return Used::done;
        case tent:g.hp=most;break;
        case teaches:return guardians_->teach(game,guardian,a)?Used::done:Used::nothing;
        case fonder:case forGood:case cures:return Used::nothing;
        default:return Used::unknown;
        }
        return g.hp!=was?Used::done:Used::nothing;
    }
    // A spell mends by (magic + its power) / 2 x its power; one of the
    // caster's own is gone when it did something, and with the last one what
    // it gave where it stood.
    Used cast(int number,int,const std::vector<Someone>& party,std::size_t caster,const Worth& worth,std::size_t target,bool) const override {
        const auto &from=party.at(caster),&to=party.at(target);
        if(!from.who||!to.who||!casts(number)||!hindered(*from.who).empty()||stocks_->held(*from.who,number)<1)return Used::nothing;
        const auto row=std::size_t(number);
        const int kind=int(kind_.number(row)),power=int(power_.number(row)),magic=worth.values[at_[3]];
        if(kind!=mends&&kind!=lifeAgain&&kind!=lifeWhole)return Used::unknown;
        if(!(kind==mends?heal(to,(magic+power)/2*power,int(statuses_.number(row))&0xFF):raise(to,kind==lifeWhole)))return Used::nothing;
        stocks_->take(*from.who,number,1);
        cut(*from.who);
        return Used::done;
    }
private:
    bool there(int row) const {return row>=0&&std::size_t(row)<items_;}
    int what(int row,std::size_t k) const {return int(use_.listValue(std::size_t(row),k));}
    void cut(Character& c) const {c.hp=worth_(c).hp;}
    // A guardian (or each the player has) grows fonder of a character: its
    // number falls; with `others` those of the rest rise by half of that.
    bool fond(const Someone& s,int guardian,int much,bool others) const {
        auto& bonds=s.who->bonds;
        const auto here=[&](std::size_t i){return s.game&&i<s.game->guardians.size()&&s.game->guardians[i].here;};
        if(guardian==allGuardians){
            bool done=false;
            for(std::size_t i=0;i<bonds.size();++i)if(here(i)&&bonds[i]!=bondLeast){
                const int was=bonds[i];
                bonds[i]=std::clamp(was-much,bondLeast,bondMost);
                done|=was!=bonds[i];
            }
            return done;
        }
        if(guardian<0||std::size_t(guardian)>=bonds.size()||!here(std::size_t(guardian))||bonds[std::size_t(guardian)]==bondLeast)return false;
        for(std::size_t i=0;i<bonds.size();++i)bonds[i]=std::clamp(bonds[i]+(int(i)==guardian?-much:others?much/2:0),bondLeast,bondMost);
        return true;
    }
    // A number rises for good while the finished value, with nothing
    // junctioned or set and the first weapon of the character's own, is
    // under its most.
    bool lift(Character& c,int much,int bits) const {
        bool done=false;
        for(std::size_t i=0;i<raised.size();++i)if(bits>>i&1){
            auto bare=c;
            std::fill(bare.junctions.begin(),bare.junctions.end(),-1);
            std::fill(bare.setCommands.begin(),bare.setCommands.end(),-1);
            std::fill(bare.setAbilities.begin(),bare.setAbilities.end(),-1);
            for(std::size_t place=0;equipment_&&place<bare.worn.size();++place)
                for(int row=0;row<int(equipment_->count(place));++row)if(equipment_->mayWear(c.row,place,row)){bare.worn[place]=row;break;}
            if(worth_(bare).values[at_[i]]>=most_[i])continue;
            c.added[at_[i]]=std::clamp(c.added[at_[i]]+much,0,most_[i]);
            done=true;
        }
        if(done)cut(c);
        return done;
    }
    std::size_t items_,spells_,characters_;
    const Column &use_,&menu_,&kind_,&power_,&statuses_,&mood_;
    std::array<std::size_t,7> at_{};
    std::array<int,7> most_{};
    const StocksDoor* stocks_=nullptr;
    const GuardiansDoor* guardians_=nullptr;
    const EquipmentDoor* equipment_=nullptr;
    std::function<Worth(const Character&)> worth_;
};
}
std::unique_ptr<Provider> makeFf8Use(const Tables& tables){return std::make_unique<Ff8Use>(tables);}
}
