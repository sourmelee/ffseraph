// Final Fantasy Dimensions: what items and spells do outside battle, and what
// a character carries from one battle to the next.
//
// A thing that is used casts a spell of its own, so both go through one
// routine of the original (UseMagic). The rules are in rules.h and equal the
// original's; here they are put on the core's characters and the module's
// tables. Who has no HP is down: the original's own mark for that is made
// from it and never kept.
//
// Not here: what belongs to the game's events (tents, Teleport, a book that
// is read), and the screen of the things that raise what Recollect remembers.
#include "use.h"
#include "rules.h"
#include <array>
#include <stdexcept>
#include <string>

namespace seraph::neutral {
namespace {
constexpr std::string_view me="ffd-use";
constexpr int poisoned=0,states=15; // the first of what is carried, and how many there are
constexpr std::array<std::string_view,std::size_t(states)> names{"Poison","Venom","Blind","Silence","Mini","Toad","Stone","","Petrifying","Berserk","Confuse","Sleep","Paralyze","Float","Curse"};

class FfdUse final:public Provider,public UsesDoor {
public:
    explicit FfdUse(const Tables& t){
        spells_.resize(t.table("magic").rows);
        const auto spell=[&](std::string_view column,int ffduse::Spell::* at){
            const auto& c=reads(t,me,"magic",column);
            for(std::size_t i=0;i<spells_.size();++i)spells_[i].*at=int(c.number(i));
        };
        spell("target_flags",&ffduse::Spell::marks);spell("mp_cost",&ffduse::Spell::cost);spell("effect_kind",&ffduse::Spell::fills);spell("effect_cat",&ffduse::Spell::way);
        spell("hp_basis",&ffduse::Spell::basis);spell("formula",&ffduse::Spell::formula);spell("power",&ffduse::Spell::power);spell("factor",&ffduse::Spell::factor);
        spell("flags",&ffduse::Spell::flags);spell("special",&ffduse::Spell::special);spell("menu_use",&ffduse::Spell::event);spell("status_mode",&ffduse::Spell::states);
        spell("status_mask",&ffduse::Spell::mask);spell("target_class",&ffduse::Spell::targets);
        items_.resize(t.table("items").rows);
        const auto item=[&](std::string_view column,int ffduse::Item::* at){
            const auto& c=reads(t,me,"items",column);
            for(std::size_t i=0;i<items_.size();++i)items_[i].*at=int(c.number(i));
        };
        item("item_type",&ffduse::Item::kind);item("use_category",&ffduse::Item::use);item("field_event",&ffduse::Item::event);item("use_magic",&ffduse::Item::spell);
        item("use_flags",&ffduse::Item::marks);item("primary_stat",&ffduse::Item::much);
        for(std::size_t i=0;i<items_.size();++i)if(items_[i].spell<0||std::size_t(items_[i].spell)>=spells_.size())
            throw std::runtime_error("The module's table \"items\" casts a spell that is not there in row "+std::to_string(i)+".");
    }
    void bind(const ValueList& values) override {
        hp_=std::size_t(values.need("hp",me));mp_=std::size_t(values.need("mp",me));
        intellect_=std::size_t(values.need("intellect",me));mind_=std::size_t(values.need("mind",me));
    }
    const UsesDoor* uses() const override {return this;}

    std::string_view table() const override {return "items";}
    bool offers(int row) const override {
        if(row<0||std::size_t(row)>=items_.size())return false;
        const auto& i=items_[std::size_t(row)];
        return !ffduse::worn(i)&&(i.marks&(ffduse::inField|ffduse::atSavePoint));
    }
    std::string lacks(int row) const override {return offers(row)&&!built(items_[std::size_t(row)])?"That is not built yet.":"";}
    bool forAll(int row) const override {return items_.at(std::size_t(row)).use==ffduse::forAll;}
    bool wantsSavePoint(int row) const override {return items_.at(std::size_t(row)).marks&ffduse::atSavePoint;}
    bool casts(int number) const override {return number>=0&&std::size_t(number)<spells_.size()&&(spells_[std::size_t(number)].marks&ffduse::fromMenu);}
    bool spreads(int number) const override {return casts(number)&&(spells_[std::size_t(number)].targets&ffduse::oneOrAll);}
    std::vector<std::string> moods(const Character& c) const override {
        std::vector<std::string> out;
        for(int i=poisoned;i<states;++i)if((c.mood>>i&1)&&!names[std::size_t(i)].empty())out.emplace_back(names[std::size_t(i)]);
        return out;
    }
    std::string hindered(const Character& c) const override {
        return c.mood&ffduse::stone?"Who is petrified cannot cast.":c.mood&ffduse::silenced?"Who is silenced cannot cast.":"";
    }
    std::string hinders(const Character& c,int number) const override {
        const auto& spell=spells_.at(std::size_t(number));
        if(spell.event||spell.special==ffduse::teleports)return "That is not built yet.";
        return ffduse::muted(spell,std::uint32_t(c.mood))?"A toad cannot cast that.":"";
    }
    Used use(int row,const std::vector<Someone>& party,std::size_t target,bool savePoint) const override {return use(row,party,target,savePoint,[]{return 0;});}
    Used cast(int number,int cost,const std::vector<Someone>& party,std::size_t caster,const Worth& worth,std::size_t target,bool everybody) const override {
        return cast(number,cost,party,caster,worth,target,everybody,[]{return 0;});
    }
    Used use(int row,const std::vector<Someone>& party,std::size_t target,bool,const Throws& next) const override {
        const auto& item=items_.at(std::size_t(row));
        if(!offers(row)||!built(item))return Used::unknown;
        if(!party.at(target).who)return Used::nothing;
        auto bodies=those(party);
        if(item.use==ffduse::moreHp||item.use==ffduse::moreMp){
            const auto at=item.use==ffduse::moreMp?mp_:hp_;
            auto& c=*party[target].who;
            const auto more=ffduse::raises(item,bodies[target],c.own[at]+c.added[at]);
            if(!more)return Used::nothing;
            c.added[at]+=*more;
            return Used::done;
        }
        // Nobody casts it; the only things that ask for a caster's strength would ask for that of who has it now.
        if(!item.spell||!ffduse::cast(spells_[std::size_t(item.spell)],bodies,target,target,forAll(row),dice(next)))return Used::nothing;
        keep(party,bodies);
        return Used::done;
    }
    Used cast(int number,int cost,const std::vector<Someone>& party,std::size_t caster,const Worth&,std::size_t target,bool everybody,const Throws& next) const override {
        if(!casts(number)||spells_[std::size_t(number)].event)return Used::unknown;
        auto bodies=those(party);
        if(!ffduse::cast(spells_[std::size_t(number)],bodies,caster,target,everybody,dice(next)))return Used::nothing;
        ffduse::pay(bodies[caster],cost);
        keep(party,bodies);
        return Used::done;
    }
private:
    static bool built(const ffduse::Item& i){return !i.event&&i.use<ffduse::uses;} // the rest are the game's events, and the Memory screen
    static ffduse::Dice dice(const Throws& next){
        return [&next]{std::uint32_t v=0;for(int i=0;i<4;++i)v=v<<8|std::uint32_t(next()&255);return v;};
    }
    std::vector<ffduse::Body> those(const std::vector<Someone>& party) const {
        std::vector<ffduse::Body> out;
        for(const auto& one:party){
            ffduse::Body b;
            if(one.who){
                const auto& c=*one.who;
                b.here=true;b.hp=c.hp;b.mp=c.mp;b.hpMost=one.hpMost;b.mpMost=one.mpMost;b.level=c.level;
                b.states=(std::uint32_t(c.mood)&~std::uint32_t(ffduse::down))|(c.hp?0U:std::uint32_t(ffduse::down));
                if(one.worth){b.intellect=one.worth->values[intellect_];b.mind=one.worth->values[mind_];}
            }
            out.push_back(b);
        }
        return out;
    }
    static void keep(const std::vector<Someone>& party,const std::vector<ffduse::Body>& bodies){
        for(std::size_t i=0;i<party.size();++i)if(auto* c=party[i].who){c->hp=bodies[i].hp;c->mp=bodies[i].mp;c->mood=int(bodies[i].states&~std::uint32_t(ffduse::down));}
    }
    std::vector<ffduse::Spell> spells_;
    std::vector<ffduse::Item> items_;
    std::size_t hp_=0,mp_=0,intellect_=0,mind_=0;
};
}
std::unique_ptr<Provider> makeFfdUse(const Tables& tables){return std::make_unique<FfdUse>(tables);}
}
