#include "rules.h"
#include "providers/ff4-pixel-equipment/equipment.h"
#include "providers/ff4-pixel-levels/levels.h"
#include "providers/ff4-pixel-magic/magic.h"
#include "providers/ff7-equipment/equipment.h"
#include "providers/ff7-levels/levels.h"
#include "providers/ff7-look/look.h"
#include "providers/ff7-materia/materia.h"
#include "providers/ff7-use/use.h"
#include "providers/ffd-jobs/jobs.h"
#include "providers/ffd-levels/levels.h"
#include "providers/items/bag.h"
#include "providers/mp/mp.h"
#include <algorithm>
#include <array>
#include <stdexcept>

namespace seraph::neutral {
namespace {
using Maker=std::unique_ptr<Provider>(*)(const Tables&);
struct Made {std::string_view slot,name;Maker make;}; // a name is one provider only within its slot
constexpr std::array<Made,12> made{{{"growth","ff7-levels",makeFf7Levels},{"equipment","ff7-equipment",makeFf7Equipment},
    {"abilities","ff7-materia",makeFf7Materia},{"resources","items",makeItems},
    {"resources","mp",makeMp},{"resources","ff7-use",makeFf7Use},{"look","ff7-look",makeFf7Look},
    {"growth","ff4-pixel-levels",makeFf4PixelLevels},{"equipment","ff4-pixel-equipment",makeFf4PixelEquipment},{"abilities","ff4-pixel-magic",makeFf4PixelMagic},
    {"growth","ffd-levels",makeFfdLevels},{"abilities","ffd-jobs",makeFfdJobs}}};
Maker makerOf(std::string_view slot,std::string_view name){
    for(const auto& m:made)if(m.slot==slot&&m.name==name)return m.make;
    return nullptr;
}
// Stages run in this order of slots, then the rest as the card names them:
// growth says what a character has, equipment lifts it, abilities come last.
constexpr std::array<std::string_view,3> first{"growth","equipment","abilities"};
}
bool hasProvider(std::string_view slot,std::string_view name){return makerOf(slot,name)!=nullptr;}

Rules::Rules(const Ruleset& ruleset,const Tables& tables):tables_(&tables),active_(std::size_t(std::max(0,ruleset.active))),startParty_(ruleset.startParty){
    std::vector<std::pair<std::string,std::string>> order;
    for(const auto slot:first)for(const auto& c:ruleset.chosen)if(c.first==slot)order.push_back(c);
    for(const auto& c:ruleset.chosen)if(std::find(first.begin(),first.end(),c.first)==first.end())order.push_back(c);
    for(const auto& [slot,name]:order){
        const auto make=makerOf(slot,name);
        if(!make){waiting_.push_back(name);continue;}
        providers_.push_back(make(tables));
        const auto& p=*providers_.back();
        if(p.levels())doors_.levels=p.levels();
        if(p.equipment())doors_.equipment=p.equipment();
        if(p.sockets())doors_.sockets=p.sockets();
        if(p.stones())doors_.stones=p.stones();
        if(p.bag())doors_.bag=p.bag();
        if(p.points())doors_.points=p.points();
        if(p.uses())doors_.uses=p.uses();
        if(p.jobs())doors_.jobs=p.jobs();
        if(p.look())look_=p.look();
    }
    for(const auto& p:providers_)p->bring(values_);
    for(const auto& p:providers_)p->bind(values_);
    for(const auto& p:providers_)p->meet(doors_);
}
Character Rules::blank() const {
    Character c;
    c.own.assign(values_.size(),0);c.added.assign(values_.size(),0);
    if(doors_.equipment)c.worn.assign(doors_.equipment->places().size(),-1);
    if(doors_.sockets)c.stones.assign(doors_.sockets->most(),Stone{});
    return c;
}
Character Rules::begin(int row) const {
    auto c=blank();
    c.row=row;
    for(const auto& p:providers_)p->begin(c);
    return c;
}
Choices Rules::choices() const {
    Choices many;
    for(const auto& p:providers_)p->choices(many);
    return many;
}
Worth Rules::worth(const Character& c,const Choices& choices) const {
    const std::size_t n=values_.size();
    if(c.own.size()!=n||c.added.size()!=n||(doors_.equipment&&c.worn.size()!=doors_.equipment->places().size())||
       (doors_.sockets&&c.stones.size()!=doors_.sockets->most()))
        throw std::logic_error("a character that was not made for these rules");
    Stage s;
    s.choices=&choices;
    s.base.assign(n,0);s.percent.assign(n,0);s.plain.assign(n,0);s.fixed.assign(n,0);
    for(const auto& p:providers_)p->stage(c,s);
    Worth w;
    w.values.assign(n,0);
    for(std::size_t i=0;i<n;++i){
        const auto& rule=values_[i];
        int v=s.base[i]+share(s.base[i],s.percent[i])+s.plain[i];
        if(rule.plus>=0)v+=w.values[std::size_t(rule.plus)];
        w.values[i]=std::clamp(v,rule.least,rule.most);
    }
    w.hp=c.hp;w.mp=c.mp;
    w.hitsWith=s.hitsWith;w.halves=s.halves;w.nothingFrom=s.nothingFrom;w.healedBy=s.healedBy;w.gives=s.gives;w.keepsOut=s.keepsOut;
    w.abilities=std::move(s.abilities);
    for(const auto& p:providers_)p->settle(c,s,w);
    for(std::size_t i=0;i<n;++i){
        const auto& rule=values_[i];
        w.values[i]=std::max(w.values[i],rule.atRest);
        if(rule.holds==Holds::hp)w.hp=std::min(w.hp,w.values[i]);
        else if(rule.holds==Holds::mp)w.mp=std::min(w.mp,w.values[i]);
    }
    return w;
}

std::string Rules::name(std::string_view table,long long row) const {
    const auto* t=tables_->find(table);
    const auto* column=t?t->find("name"):nullptr;
    return row>=0&&column&&column->kind==ColumnKind::text&&std::size_t(row)<t->rows?column->text(std::size_t(row)):std::string();
}
Game Rules::newGame(std::uint32_t chance) const {
    Game game;
    game.chance=chance;
    const auto* characters=tables_->find("characters");
    for(std::size_t row=0;characters&&row<characters->rows;++row)game.characters.push_back(begin(int(row)));
    game.party.assign(active_,-1);
    for(std::size_t i=0;i<startParty_.size()&&i<game.party.size();++i)
        if(startParty_[i]>=0&&std::size_t(startParty_[i])<game.characters.size())game.party[i]=startParty_[i];
    game.known.assign(game.characters.size(),false);
    for(const auto& p:providers_)p->begin(game);
    bool first=true;
    for(const int who:game.party)if(who>=0){
        if(first)game.known[std::size_t(who)]=true;
        else join(game,who);
        first=false;
    }
    // Nobody begins with more HP or MP than their most.
    for(std::size_t i=0;i<game.characters.size();++i)try{
        const auto w=worth(game,int(i));
        game.characters[i].hp=w.hp;game.characters[i].mp=w.mp;
    }catch(const std::runtime_error&){} // as in join()
    return game;
}
Worth Rules::worth(const Game& game,int character) const {
    Choices choices;
    choices.magicOrder=game.magicOrder;
    return worth(game.characters.at(std::size_t(character)),choices);
}
std::string Rules::wear(Game& game,int character,std::size_t place,int row) const {
    const auto* equipment=doors_.equipment;
    if(!equipment||character<0||std::size_t(character)>=game.characters.size()||place>=equipment->places().size())
        throw std::logic_error("wear: no such character or place");
    auto& c=game.characters[std::size_t(character)];
    const int old=c.worn[place];
    if(row==old)return {};
    const auto& where=equipment->places()[place];
    if(!equipment->mayWear(c.row,place,row))
        return row<0?"Something must be worn as "+where.name+".":"That cannot be worn there by this character.";
    const auto* bag=doors_.bag;
    const int incoming=bag&&row>=0?bag->number(where.table,row):-1,outgoing=bag&&old>=0?bag->number(where.table,old):-1;
    if(bag&&row>=0&&(incoming<0||bag->count(game,incoming)<1))return "The bag holds none of it.";
    if(outgoing>=0){ // what was worn must fit back: onto its own or into an empty place
        const auto* kind=bag->kindOf(outgoing);
        const int there=bag->count(game,outgoing);
        const bool room=there>0||std::any_of(game.bag.begin(),game.bag.end(),[](const BagPlace& p){return p.number<0;});
        if(there>=kind->most||!room)return "The bag has no room for what is worn now.";
    }
    // Stones whose socket is gone with the change go to the stock.
    auto changed=c;
    changed.worn[place]=row;
    std::vector<std::size_t> loose;
    if(doors_.sockets){
        std::vector<bool> there(c.stones.size(),false);
        for(const auto& socket:doors_.sockets->sockets(changed))there[std::size_t(socket.first)]=true;
        for(std::size_t k=0;k<c.stones.size();++k)if(c.stones[k].kind>=0&&!there[k])loose.push_back(k);
    }
    std::vector<std::size_t> free;
    for(std::size_t k=0;k<game.stock.size()&&free.size()<loose.size();++k)if(game.stock[k].kind<0)free.push_back(k);
    if(free.size()<loose.size())return "The stock has no room for the stones that would come loose.";
    for(std::size_t i=0;i<loose.size();++i){
        game.stock[free[i]]=changed.stones[loose[i]];
        changed.stones[loose[i]]=Stone{};
    }
    if(outgoing>=0)bag->add(game,outgoing,1); // first back, then out: that says which place of the bag it gets
    if(incoming>=0)bag->take(game,incoming,1);
    c=std::move(changed);
    return {};
}
std::string Rules::put(Game& game,int character,std::size_t stone,int stockPlace) const {
    if(!doors_.sockets||character<0||std::size_t(character)>=game.characters.size())throw std::logic_error("put: no such character");
    auto& c=game.characters[std::size_t(character)];
    bool there=false;
    for(const auto& socket:doors_.sockets->sockets(c))there|=std::size_t(socket.first)==stone;
    if(!there)return "There is no socket.";
    if(stockPlace<0){
        if(c.stones[stone].kind<0)return {};
        const auto free=std::find_if(game.stock.begin(),game.stock.end(),[](const Stone& s){return s.kind<0;});
        if(free==game.stock.end())return "The stock has no room.";
        *free=c.stones[stone];
        c.stones[stone]=Stone{};
        return {};
    }
    if(std::size_t(stockPlace)>=game.stock.size())throw std::logic_error("put: no such place of the stock");
    std::swap(c.stones[stone],game.stock[std::size_t(stockPlace)]);
    return {};
}
// The party for the door `uses`: each with the most HP and MP they can have, and what they have now not above it.
std::vector<Someone> Rules::party(Game& game,std::vector<Worth>& worths) const {
    std::vector<Someone> out(game.party.size());
    worths.assign(game.party.size(),Worth{});
    for(std::size_t i=0;i<game.party.size();++i)if(game.party[i]>=0){
        worths[i]=worth(game,game.party[i]);
        auto& c=game.characters[std::size_t(game.party[i])];
        c.hp=worths[i].hp;c.mp=worths[i].mp;
        out[i].who=&c;
        for(std::size_t v=0;v<values_.size();++v){
            if(values_[v].holds==Holds::hp)out[i].hpMost=worths[i].values[v];
            else if(values_[v].holds==Holds::mp)out[i].mpMost=worths[i].values[v];
        }
    }
    return out;
}
std::string Rules::use(Game& game,int number,std::size_t target) const {
    const auto *uses=doors_.uses;const auto* bag=doors_.bag;
    if(!uses||!bag||target>=game.party.size())throw std::logic_error("use: no such door or place");
    const auto* kind=bag->kindOf(number);
    if(!kind||bag->count(game,number)<1)return "The bag holds none of it.";
    const int row=number-kind->first;
    if(kind->table!=uses->table()||!uses->offers(row))return "That cannot be used here.";
    if(uses->wantsSavePoint(row)&&!game.savePoint)return "That needs a save point.";
    std::vector<Worth> worths;
    switch(uses->use(row,party(game,worths),target,game.savePoint)){
    case Used::unknown:return "That is not built yet.";
    case Used::nothing:return "It would do nothing.";
    case Used::done:break;
    }
    bag->take(game,number,1);
    return {};
}
std::string Rules::cast(Game& game,std::size_t caster,const Spell& spell,int row,std::size_t target,bool everybody) const {
    const auto* uses=doors_.uses;
    if(!uses||caster>=game.party.size()||game.party[caster]<0||target>=game.party.size())throw std::logic_error("cast: no such door or place");
    if(!uses->casts(row))return "That spell is for battle only.";
    if(everybody&&(!spell.all||!uses->spreads(row)))return "It cannot be cast on everybody.";
    std::vector<Worth> worths;
    const auto there=party(game,worths);
    if(!there[caster].who->hp)return "Who is down cannot cast.";
    if(doors_.points&&!doors_.points->enough(*there[caster].who,spell.cost))return "There are not enough MP.";
    switch(uses->cast(row,spell.cost,there,caster,worths[caster],target,everybody)){
    case Used::unknown:return "That is not built yet.";
    case Used::nothing:return "It would do nothing.";
    case Used::done:break;
    }
    return {};
}
bool Rules::join(Game& game,int character) const {
    const auto who=std::size_t(character);
    if(character<0||who>=game.characters.size())throw std::logic_error("join: no such character");
    if(game.known[who])return false;
    std::vector<int> known;
    for(std::size_t i=0;i<game.characters.size();++i)if(game.known[i])known.push_back(game.characters[i].level);
    auto& c=game.characters[who];
    if(doors_.levels)doors_.levels->join(c,known,-1,[&]{return game.throwDice(8);});
    game.known[who]=true;
    Worth w;
    try{w=worth(game,character);}catch(const std::runtime_error&){return true;} // their record wears what these rules refuse: the pages say so
    for(std::size_t v=0;v<values_.size();++v){
        if(values_[v].holds==Holds::hp)c.hp=w.values[v];
        else if(values_[v].holds==Holds::mp)c.mp=w.values[v];
    }
    return true;
}
std::string Rules::change(Game& game,int character,int job) const {
    const auto* jobs=doors_.jobs;
    if(!jobs||character<0||std::size_t(character)>=game.characters.size())throw std::logic_error("change: no such door or character");
    const auto& c=game.characters[std::size_t(character)];
    if(!jobs->changes(c))return "This character cannot change jobs.";
    if(job==c.job)return "This character already has that job.";
    const auto offered=jobs->offers(game,c);
    if(std::find(offered.begin(),offered.end(),job)==offered.end())return "That job cannot be taken.";
    Game tried=game;
    auto& changed=tried.characters[std::size_t(character)];
    if(const auto *equipment=doors_.equipment;const auto* bag=doors_.bag){
        if(equipment)for(std::size_t place=0;place<changed.worn.size();++place)if(changed.worn[place]>=0){
            const int number=bag->number(equipment->places()[place].table,changed.worn[place]);
            if(number>=0&&bag->add(tried,number,1)<1)return "The bag has no room for what is worn now.";
            changed.worn[place]=-1;
        }
    }
    jobs->take(tried,changed,job);
    const auto w=worth(tried,character);
    changed.hp=w.hp;changed.mp=w.mp;
    game=std::move(tried);
    return {};
}
std::pair<int,int> Rules::everything(Game& game) const {
    int things=0,stones=0;
    if(doors_.jobs)doors_.jobs->everything(game);
    if(const auto* bag=doors_.bag){
        // With what is worn there are never more of a thing than the bag holds, so that whatever is taken off fits back.
        std::vector<std::pair<int,int>> worn;
        if(doors_.equipment)for(const auto& c:game.characters)for(std::size_t place=0;place<c.worn.size();++place)if(c.worn[place]>=0){
            const int number=bag->number(doors_.equipment->places()[place].table,c.worn[place]);
            const auto at=std::find_if(worn.begin(),worn.end(),[&](const auto& w){return w.first==number;});
            if(at==worn.end())worn.push_back({number,1});else ++at->second;
        }
        for(const auto& kind:bag->kinds())for(int row=0;row<kind.many;++row){
            if(name(kind.table,row).empty())continue;
            const int number=kind.first+row;
            const auto at=std::find_if(worn.begin(),worn.end(),[&](const auto& w){return w.first==number;});
            if(bag->add(game,number,kind.most-bag->count(game,number)-(at==worn.end()?0:at->second))>0)++things;
        }
    }
    if(const auto* door=doors_.stones)for(std::size_t kind=0;kind<door->count();++kind){
        if(name(door->table(),(long long)kind).empty())continue;
        if(std::any_of(game.stock.begin(),game.stock.end(),[&](const Stone& s){return s.kind==int(kind);}))continue;
        const auto free=std::find_if(game.stock.begin(),game.stock.end(),[](const Stone& s){return s.kind<0;});
        if(free==game.stock.end())break;
        *free=Stone{int(kind),0};
        ++stones;
    }
    return {things,stones};
}
}
