#include "rules.h"
#include "providers/ff4-pixel-equipment/equipment.h"
#include "providers/ff4-pixel-levels/levels.h"
#include "providers/ff4-pixel-magic/magic.h"
#include "providers/ff7-encounters/encounters.h"
#include "providers/ff7-equipment/equipment.h"
#include "providers/ff7-levels/levels.h"
#include "providers/ff7-limits/limits.h"
#include "providers/ff7-look/look.h"
#include "providers/ff7-materia/materia.h"
#include "providers/prism-training/training.h"
#include "providers/ff7-shops/shops.h"
#include "providers/ffd-shops/shops.h"
#include "providers/ff7-ai/minds.h"
#include "providers/ff7-atb/clock.h"
#include "providers/ff7-battle/battle.h"
#include "providers/ff7-use/use.h"
#include "providers/prism-use/use.h"
#include "providers/ffd-abilities/abilities.h"
#include "providers/ffd-atb/clock.h"
#include "providers/ffd-battle/battle.h"
#include "providers/ffd-equipment/equipment.h"
#include "providers/ffd-jobs/jobs.h"
#include "providers/ffd-levels/levels.h"
#include "providers/ffd-magic/magic.h"
#include "providers/ffd-parties/parties.h"
#include "providers/ffd-use/use.h"
#include "providers/ff8-gf/gf.h"
#include "providers/ff8-junction/junction.h"
#include "providers/ff8-levels/levels.h"
#include "providers/ff8-look/look.h"
#include "providers/ff8-refine/refine.h"
#include "providers/ff8-remodel/remodel.h"
#include "providers/ff8-shops/shops.h"
#include "providers/ff8-stocks/stocks.h"
#include "providers/ff8-use/use.h"
#include "providers/ff8-weapons/weapons.h"
#include "providers/ff9-abilities/abilities.h"
#include "providers/ff9-ai/minds.h"
#include "providers/ff9-encounters/encounters.h"
#include "providers/ff9-atb/clock.h"
#include "providers/ff9-battle/battle.h"
#include "providers/ff9-equipment/equipment.h"
#include "providers/ff9-levels/levels.h"
#include "providers/ff9-look/look.h"
#include "providers/ff9-shops/shops.h"
#include "providers/ff9-trance/trance.h"
#include "providers/ff9-use/use.h"
#include "providers/items/bag.h"
#include "providers/mp/mp.h"
#include "core/parties.h"
#include <algorithm>
#include <array>
#include <stdexcept>

namespace seraph::neutral {
namespace {
using Maker=std::unique_ptr<Provider>(*)(const Tables&);
struct Made {std::string_view slot,name;Maker make;}; // a name is one provider only within its slot
constexpr const char* notOpen="No ability that is set opens it.";
constexpr std::array<Made,49> made{{{"growth","ff7-levels",makeFf7Levels},{"equipment","ff7-equipment",makeFf7Equipment},
    {"abilities","ff7-materia",makeFf7Materia},{"resources","items",makeItems},
    {"abilities","prism-training",makePrismTraining},
    {"resources","prism-use",makePrismUse},
    {"resources","mp",makeMp},{"resources","ff7-use",makeFf7Use},{"look","ff7-look",makeFf7Look},
    {"limits","ff7-limits",makeFf7Limits},{"resources","ff7-shops",makeFf7Shops},
    {"turns","ff7-atb",makeFf7Atb},{"battle","ff7-battle",makeFf7Battle},{"monsters","ff7-ai",makeFf7Ai},{"encounters","ff7-encounters",makeFf7Encounters},
    {"growth","ff4-pixel-levels",makeFf4PixelLevels},{"equipment","ff4-pixel-equipment",makeFf4PixelEquipment},{"abilities","ff4-pixel-magic",makeFf4PixelMagic},
    {"growth","ffd-levels",makeFfdLevels},{"abilities","ffd-jobs",makeFfdJobs},{"abilities","ffd-abilities",makeFfdAbilities},{"equipment","ffd-equipment",makeFfdEquipment},
    {"turns","ffd-atb",makeFfdAtb},{"battle","ffd-battle",makeFfdBattle},
    {"abilities","ffd-magic",makeFfdMagic},{"resources","ffd-use",makeFfdUse},{"resources","ffd-parties",makeFfdParties},{"resources","ffd-shops",makeFfdShops},
    {"growth","ff8-levels",makeFf8Levels},{"equipment","ff8-weapons",makeFf8Weapons},{"abilities","ff8-gf",makeFf8Gf},
    {"abilities","ff8-junction",makeFf8Junction},{"resources","ff8-stocks",makeFf8Stocks},{"resources","ff8-use",makeFf8Use},
    {"resources","ff8-shops",makeFf8Shops},{"resources","ff8-refine",makeFf8Refine},{"resources","ff8-remodel",makeFf8Remodel},{"look","ff8-look",makeFf8Look},
    {"growth","ff9-levels",makeFf9Levels},{"equipment","ff9-equipment",makeFf9Equipment},{"abilities","ff9-abilities",makeFf9Abilities},
    {"resources","ff9-shops",makeFf9Shops},{"resources","ff9-use",makeFf9Use},{"look","ff9-look",makeFf9Look},
    {"turns","ff9-atb",makeFf9Atb},{"battle","ff9-battle",makeFf9Battle},{"limits","ff9-trance",makeFf9Trance},{"monsters","ff9-ai",makeFf9Ai},{"encounters","ff9-encounters",makeFf9Encounters}}};
Maker makerOf(std::string_view slot,std::string_view name){
    for(const auto& m:made)if(m.slot==slot&&m.name==name)return m.make;
    return nullptr;
}
// Stages run in this order of slots, then the rest as the card names them:
// growth says what a character has, equipment lifts it, abilities come last.
constexpr std::array<std::string_view,3> first{"growth","equipment","abilities"};
}
bool hasProvider(std::string_view slot,std::string_view name){return makerOf(slot,name)!=nullptr;}

Rules::Rules(const Ruleset& ruleset,const Tables& tables):tables_(&tables),active_(std::size_t(std::max(0,ruleset.active))),reserve_(std::size_t(std::max(0,ruleset.reserve))),startParty_(ruleset.startParty){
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
        if(p.parties())doors_.parties=p.parties();
        if(p.uses())doors_.uses=p.uses();
        if(p.jobs())doors_.jobs=p.jobs();
        if(p.cells())doors_.cells=p.cells();
        if(p.stocks())doors_.stocks=p.stocks();
        if(p.guardians())doors_.guardians=p.guardians();
        if(p.junction())doors_.junction=p.junction();
        if(p.limit())doors_.limit=p.limit();
        if(p.trance())doors_.trance=p.trance();
        if(p.shops())doors_.shops=p.shops();
        if(p.refining())doors_.refining=p.refining();
        if(p.remodel())doors_.remodel=p.remodel();
        if(p.learning())doors_.abilities=p.learning();
        if(p.time())doors_.time=p.time();
        if(p.minds())doors_.minds=p.minds();
        if(p.actions())doors_.actions=p.actions();
        if(p.encounters())doors_.encounters=p.encounters();
        if(p.look())look_=p.look();
    }
    doors_.worth=[this](const Character& c){return worth(c);};
    for(const auto& p:providers_)p->bring(values_);
    for(const auto& p:providers_)p->bind(values_);
    for(const auto& p:providers_)p->meet(doors_);
}
Character Rules::blank() const {
    Character c;
    c.own.assign(values_.size(),0);c.added.assign(values_.size(),0);
    if(doors_.equipment)c.worn.assign(doors_.equipment->places().size(),-1);
    if(doors_.sockets)c.stones.assign(doors_.sockets->most(),Stone{});
    if(doors_.stocks)c.heldSpells.assign(doors_.stocks->places(),HeldSpell{});
    if(doors_.junction)c.junctions.assign(doors_.junction->places().size(),-1);
    if(doors_.abilities){c.learned.assign(doors_.abilities->most(),0);c.chosen.assign(doors_.abilities->most(),false);}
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
       (doors_.sockets&&c.stones.size()!=doors_.sockets->most())||(doors_.stocks&&c.heldSpells.size()!=doors_.stocks->places())||
       (doors_.junction&&c.junctions.size()!=doors_.junction->places().size())||
       (doors_.abilities&&(c.learned.size()!=doors_.abilities->most()||c.chosen.size()!=doors_.abilities->most())))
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
    w.hitsWith=s.hitsWith;w.halves=s.halves;w.nothingFrom=s.nothingFrom;w.healedBy=s.healedBy;w.gives=s.gives;w.keepsOut=s.keepsOut;w.weakTo=s.weakTo;w.strengthens=s.strengthens;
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
bool Rules::leftBehind(std::string_view table,long long row) const {
    const auto* t=tables_->find(table);
    const auto* column=t?t->find("unused"):nullptr;
    return row>=0&&column&&column->kind==ColumnKind::u8&&std::size_t(row)<t->rows&&column->number(std::size_t(row))!=0;
}
Game Rules::newGame(std::uint32_t chance) const {
    Game game;
    game.chance=chance;
    const auto* characters=tables_->find("characters");
    for(std::size_t row=0;characters&&row<characters->rows;++row)game.characters.push_back(begin(int(row)));
    game.party.assign(active_+(doors_.parties?reserve_:0),-1);
    for(std::size_t i=0;i<startParty_.size()&&i<game.party.size();++i)
        if(startParty_[i]>=0&&std::size_t(startParty_[i])<game.characters.size())game.party[i]=startParty_[i];
    game.known.assign(game.characters.size(),false);
    if(doors_.shops&&doors_.refining)game.visited.assign(doors_.shops->count(),false); // only such rules ask where the party has been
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
std::size_t Rules::fighting(const Game& game) const {return std::min(active_,game.party.size());}
void Rules::lead(Game& game,std::size_t party) const {
    if(!doors_.parties)throw std::logic_error("lead: no such door");
    neutral::lead(game,party);
    for(const int who:game.party)if(who>=0)join(game,who); // whom the player has not met yet
}
void Rules::carry(Game& game,std::size_t bag) const {
    if(!doors_.parties)throw std::logic_error("carry: no such door");
    neutral::carry(game,bag);
}
void Rules::unite(Game& game) const {
    if(!doors_.parties)throw std::logic_error("unite: no such door");
    doors_.parties->unite(game);
}
bool Rules::learnTogether(Game& game,Lesson::Kind kind,int row,bool learned) const {
    if(!doors_.parties||(kind!=Lesson::Kind::ability&&kind!=Lesson::Kind::spell))throw std::logic_error("learnTogether: no such door, or nothing that is learned");
    auto& known=kind==Lesson::Kind::ability?game.together.abilities:game.together.spells;
    if(row<0||std::size_t(row)>=known.size()||known[std::size_t(row)]==learned)return false;
    known[std::size_t(row)]=learned;
    tell(game);
    return true;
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
    if(equipment->changes())return dress(game,character,[&](Game& tried){return equipment->wear(tried,character,place,row);});
    const auto& where=equipment->places()[place];
    if(!equipment->mayWearNow(c,place,row))
        return row<0?"Something must be worn as "+where.name+".":"That cannot be worn there by this character.";
    const auto* bag=equipment->fromBag()?doors_.bag:nullptr;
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
    if(doors_.abilities)doors_.abilities->changed(changed);
    c=std::move(changed);
    if(doors_.abilities){Choices choices;choices.magicOrder=game.magicOrder;keepWithin(c,choices);} // what is set can be what lifts them
    return {};
}
std::string Rules::dress(Game& game,int character,const std::function<std::string(Game&)>& how) const {
    if(!doors_.equipment||!doors_.equipment->changes()||character<0||std::size_t(character)>=game.characters.size())throw std::logic_error("dress: no such door or character");
    Game tried=game;
    if(auto said=how(tried);!said.empty())return said;
    Choices choices;
    choices.magicOrder=game.magicOrder;
    keepWithin(tried.characters[std::size_t(character)],choices);
    game=std::move(tried);
    return {};
}
std::string Rules::strongest(Game& game,int character) const {return dress(game,character,[&](Game& tried){return doors_.equipment->strongest(tried,character);});}
std::string Rules::undress(Game& game,int character) const {return dress(game,character,[&](Game& tried){return doors_.equipment->undress(tried,character);});}
void Rules::keepWithin(Character& c,const Choices& choices) const {
    const auto w=worth(c,choices);
    c.hp=w.hp;c.mp=w.mp;
}
std::string Rules::turn(Game& game,int character,int place) const {
    if(!doors_.abilities||character<0||std::size_t(character)>=game.characters.size())throw std::logic_error("turn: no such door or character");
    auto& c=game.characters[std::size_t(character)];
    Choices choices;
    choices.magicOrder=game.magicOrder;
    if(auto said=doors_.abilities->turn(c,place,worth(c,choices));!said.empty())return said;
    keepWithin(c,choices);
    return {};
}
std::vector<int> Rules::gather(Game& game,int character,int points) const {
    return doors_.abilities?doors_.abilities->gain(game.characters.at(std::size_t(character)),points):std::vector<int>{};
}
void Rules::teach(Game& game,int character,int place,bool learnt) const {
    if(!doors_.abilities)return;
    auto& c=game.characters.at(std::size_t(character));
    for(const auto& [at,ability]:doors_.abilities->list(c))if(at==place)c.learned.at(std::size_t(place))=learnt?ability.need:0;
    doors_.abilities->changed(c); // what is set and no longer there is taken off
    Choices choices;
    choices.magicOrder=game.magicOrder;
    keepWithin(c,choices);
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
// Characters for the door `uses` (-1: nobody): each with the most HP and MP they can have, and what they have now not above it.
std::vector<Someone> Rules::people(Game& game,const std::vector<int>& characters,std::vector<Worth>& worths) const {
    std::vector<Someone> out(characters.size());
    worths.assign(characters.size(),Worth{});
    for(std::size_t i=0;i<characters.size();++i)if(characters[i]>=0){
        worths[i]=worth(game,characters[i]);
        auto& c=game.characters[std::size_t(characters[i])];
        c.hp=worths[i].hp;c.mp=worths[i].mp;
        out[i].who=&c;out[i].game=&game;out[i].worth=&worths[i];
        for(std::size_t v=0;v<values_.size();++v){
            if(values_[v].holds==Holds::hp)out[i].hpMost=worths[i].values[v];
            else if(values_[v].holds==Holds::mp)out[i].mpMost=worths[i].values[v];
        }
    }
    return out;
}
std::vector<Someone> Rules::party(Game& game,std::vector<Worth>& worths) const {return people(game,game.party,worths);}
std::string Rules::spend(Game& game,int number,const std::function<Used(int)>& how) const {
    const auto *uses=doors_.uses;const auto* bag=doors_.bag;
    if(!uses||!bag)throw std::logic_error("use: no such door");
    const auto* kind=bag->kindOf(number);
    if(!kind||bag->count(game,number)<1)return "The bag holds none of it.";
    const int row=number-kind->first;
    if(kind->table!=uses->table()||!uses->offers(row))return "That cannot be used here.";
    if(uses->wantsSavePoint(row)&&!game.savePoint&&!game.boosts.saveAnywhere)return "That needs a save point.";
    if(uses->wantsSavePoint(row)&&!game.savePoint&&game.boosts.saveAnywhere)game.assisted=true;
    switch(how(row)){
    case Used::unknown:return "That is not built yet.";
    case Used::nothing:return "It would do nothing.";
    case Used::done:break;
    }
    bag->take(game,number,1);
    return {};
}
std::string Rules::use(Game& game,int number,std::size_t target) const {
    if(target>=game.party.size())throw std::logic_error("use: no such place");
    return spend(game,number,[&](int row){
        if(doors_.uses->beyondParty(row))return onEverybody(game,row);
        std::vector<Worth> worths;
        return doors_.uses->use(row,party(game,worths),target,game.savePoint||game.boosts.saveAnywhere,[&]{return game.throwDice(256);});
    });
}
std::string Rules::useOnGuardian(Game& game,int number,int guardian) const {
    if(guardian<0||std::size_t(guardian)>=game.guardians.size()||!game.guardians[std::size_t(guardian)].here)throw std::logic_error("use: no such guardian");
    return spend(game,number,[&](int row){
        if(doors_.uses->beyondParty(row))return onEverybody(game,row);
        return doors_.uses->onGuardians(row)?doors_.uses->useOnGuardian(game,row,guardian):Used::nothing;
    });
}
Used Rules::onEverybody(Game& game,int row) const {
    auto out=Used::nothing;
    const auto took=[&](Used one){if(one==Used::done||out==Used::nothing)out=one;};
    if(doors_.uses->onCharacters(row))for(std::size_t i=0;i<game.characters.size();++i)if(game.known[i]){
        std::vector<Worth> worths;
        took(doors_.uses->use(row,people(game,{int(i)},worths),0,game.savePoint||game.boosts.saveAnywhere,[&]{return game.throwDice(256);}));
    }
    if(doors_.uses->onGuardians(row))for(std::size_t i=0;i<game.guardians.size();++i)if(game.guardians[i].here)took(doors_.uses->useOnGuardian(game,row,int(i)));
    return out;
}
std::string Rules::stops(const Game& game,int character,const Spell& spell,int row) const {
    const auto* uses=doors_.uses;
    if(!uses)throw std::logic_error("stops: no such door");
    if(!uses->casts(row))return "That spell is for battle only.";
    const auto w=worth(game,character);
    auto c=game.characters.at(std::size_t(character));
    c.hp=w.hp;c.mp=w.mp;
    if(!c.hp)return "Who is down cannot cast.";
    if(auto why=uses->hindered(c);!why.empty())return why;
    if(spell.closed)return notOpen;
    if(auto why=uses->hinders(c,row);!why.empty())return why;
    return !game.boosts.freeMagic&&doors_.points&&!doors_.points->enough(c,spell.cost)?"There are not enough MP.":"";
}
std::string Rules::cast(Game& game,std::size_t caster,const Spell& spell,int row,std::size_t target,bool everybody) const {
    const auto* uses=doors_.uses;
    if(!uses||caster>=game.party.size()||game.party[caster]<0||target>=game.party.size())throw std::logic_error("cast: no such door or place");
    if(!uses->casts(row))return "That spell is for battle only.";
    if(everybody&&(!spell.all||!uses->spreads(row)))return "It cannot be cast on everybody.";
    std::vector<Worth> worths;
    const auto there=party(game,worths);
    if(auto why=uses->hindered(*there[caster].who);!why.empty())return why;
    if(spell.closed)return notOpen;
    if(auto why=uses->hinders(*there[caster].who,row);!why.empty())return why;
    if(!there[caster].who->hp)return "Who is down cannot cast.";
    const int cost=game.boosts.freeMagic?0:spell.cost;
    if(!game.boosts.freeMagic&&doors_.points&&!doors_.points->enough(*there[caster].who,cost))return "There are not enough MP.";
    if(game.boosts.freeMagic&&spell.cost>0)game.assisted=true;
    switch(uses->cast(row,cost,there,caster,worths[caster],target,everybody,[&]{return game.throwDice(256);})){
    case Used::unknown:return "That is not built yet.";
    case Used::nothing:return "It would do nothing.";
    case Used::done:break;
    }
    return {};
}
// --- Guardians, spells held by number, and where they stand -------------------
void Rules::cut(Game& game,int character,int hp) const {
    auto& c=game.characters[std::size_t(character)];
    c.hp=hp;c.hp=worth(game,character).hp;
}
std::string Rules::give(Game& game,int character,int guardian,const Character& before) const {
    const auto* door=doors_.junction;const auto* guardians=doors_.guardians;
    if(!door||!guardians)throw std::logic_error("give: no such door");
    const auto called=[&]{return name(guardians->table(),guardian);};
    if(const int with=guardians->with(game,guardian);with==character)door->take(game,character,guardian);
    else if(with>=0){const auto other=name("characters",with);return called()+" goes with "+(other.empty()?"somebody else":other)+".";}
    else if(!door->give(game,character,guardian,&before))return called()+" is not here.";
    cut(game,character,before.hp);
    return {};
}
std::string Rules::junction(Game& game,int character,std::size_t place,int spell,const Character& before) const {
    const auto* door=doors_.junction;
    if(!door||!doors_.stocks||place>=door->places().size())throw std::logic_error("junction: no such door or place");
    auto& c=game.characters.at(std::size_t(character));
    if(spell<0)c.junctions[place]=-1;
    else if(!door->junction(game,character,place,spell))
        return !door->opened(game,character).places[place]?"No guardian with this character opens that place.":!doors_.stocks->held(c,spell)?"None of that spell is held.":"That spell gives nothing there.";
    cut(game,character,before.hp);
    return {};
}
std::string Rules::automatic(Game& game,int character,std::size_t wish,const Character& before) const {
    const auto* door=doors_.junction;
    if(!door||wish>=door->wishes().size())throw std::logic_error("automatic: no such door or wish");
    door->automatic(game,character,wish);
    cut(game,character,before.hp);
    return {};
}
std::string Rules::set(Game& game,int character,std::size_t place,int ability,const Character& before) const {
    if(!doors_.junction)throw std::logic_error("set: no such door");
    if(!doors_.junction->set(game,character,place,ability))return "No guardian with this character knows that.";
    cut(game,character,before.hp);
    return {};
}
void Rules::leave(Game& game,int character) const {if(doors_.junction)doors_.junction->leave(game,character);}
std::string Rules::exchange(Game& game,int character,std::size_t place,int other,std::size_t there) const {
    const auto* stocks=doors_.stocks;
    if(!stocks||character==other)throw std::logic_error("exchange: no such door, or one character");
    auto &a=game.characters.at(std::size_t(character)),&b=game.characters.at(std::size_t(other));
    if(!stocks->mayExchange(a,place,b,there))return "Nobody can hold more than "+std::to_string(stocks->most())+" of a spell.";
    stocks->exchange(a,place,b,there);
    cut(game,character,a.hp);cut(game,other,b.hp);
    return {};
}
std::string Rules::giveAll(Game& game,int character,int other) const {
    if(!doors_.stocks||character==other)throw std::logic_error("giveAll: no such door, or one character");
    auto &a=game.characters.at(std::size_t(character)),&b=game.characters.at(std::size_t(other));
    const bool went=doors_.stocks->giveAll(a,b);
    cut(game,character,a.hp);cut(game,other,b.hp);
    return went?std::string():"There is no room for any of them.";
}
std::string Rules::learn(Game& game,int guardian,int ability) const {
    if(!doors_.guardians)throw std::logic_error("learn: no such door");
    return doors_.guardians->learn(game,guardian,ability)?std::string():"That cannot be learned now.";
}
int Rules::everyGuardian(Game& game) const {
    int came=0;
    for(std::size_t i=0;i<game.guardians.size();++i)if(auto& g=game.guardians[i];!g.here){
        g.here=true;g.hp=doors_.guardians->hpMost(game,int(i));++came;
    }
    return came;
}
int Rules::everySpell(Game& game) const {
    int most=0;
    const auto* t=doors_.stocks?tables_->find(doors_.stocks->table()):nullptr;
    for(std::size_t who=0;t&&who<game.characters.size();++who){
        int kinds=0;
        // Nobody holds them all: each begins at another place of the table, so that together they have every spell.
        for(std::size_t k=0;k<t->rows;++k)if(const auto row=(k+who*doors_.stocks->places()/2)%t->rows;
            !name(doors_.stocks->table(),(long long)row).empty()&&doors_.stocks->add(game.characters[who],int(row),doors_.stocks->most())>0)++kinds;
        most=std::max(most,kinds);
    }
    return most;
}
int Rules::place(Game& game,int character,std::size_t place,int ability) const {
    const auto* cells=doors_.cells;
    if(!cells||character<0||std::size_t(character)>=game.characters.size())throw std::logic_error("place: no such door or character");
    auto& changed=game.characters[std::size_t(character)];
    const int at=cells->set(changed,place,ability);
    if(at<0)return at;
    const auto w=worth(game,character);
    changed.hp=w.hp;changed.mp=w.mp; // never above the new most
    return at;
}
Character Rules::bare(Character c) const {
    for(auto& worn:c.worn)worn=-1;
    if(doors_.cells)doors_.cells->clear(c);
    return c;
}
int Rules::teachAll(Game& game,int character) const {
    const auto* door=doors_.jobs;
    if(!door)throw std::logic_error("teachAll: no such door");
    auto& c=game.characters.at(std::size_t(character));
    int fresh=door->teach(c);
    for(std::size_t i=0;i<c.spells.size();++i)if(!c.spells[i]&&door->learnable(int(i))&&!name(door->spells(),(long long)i).empty()&&!leftBehind(door->spells(),(long long)i)){c.spells[i]=true;++fresh;}
    return fresh;
}
int Rules::everyAbility(Game& game) const {
    int learned=0;
    for(std::size_t i=0;i<game.guardians.size();++i)if(game.guardians[i].here){
        for(const int ability:doors_.guardians->own(int(i)))if(doors_.guardians->teach(game,int(i),ability))++learned;
        game.guardians[i].hp=doors_.guardians->hpMost(game,int(i));
    }
    return learned;
}

Met Rules::walked(Game& game,int map,int x,int y) const {
    const auto* door=doors_.encounters;
    if(!door||!doors_.actions||game.peace||!door->here(game,map,x,y))return {};
    if(game.boosts.encounters>=2){game.assisted=true;return {};}
    if(game.boosts.encounters==1){
        game.assisted=true;
        game.encounterSkip=!game.encounterSkip;
        if(game.encounterSkip)return {};
    }
    std::vector<Worth> worths;
    bool stands=false;
    for(const int who:game.party){
        worths.push_back(who<0?Worth{}:worth(game,who));
        stands=stands||(who>=0&&worths.back().hp>0);
    }
    return stands?door->step(game,map,x,y,worths):Met{};
}
std::unique_ptr<Battle> Rules::fight(Game& game,const Met& what,int speed) const {
    if(!doors_.actions)throw std::logic_error("fight: no such door");
    std::vector<Worth> worths;
    bool stands=false;
    for(const int who:game.party){
        if(!what.enemies.empty()&&worths.size()==fighting(game))break;
        worths.push_back(who<0?Worth{}:worth(game,who));
        stands=stands||(who>=0&&worths.back().hp>0);
    }
    if(!stands)throw std::runtime_error("Nobody of the party can fight.");
    const auto before=game.chance;
    const auto chance=std::uint32_t(game.throwDice(0x10000))<<16|std::uint32_t(game.throwDice(0x10000));
    try{return doors_.actions->met(game,worths,what,chance,speed);}
    catch(...){game.chance=before;throw;} // a battle that is refused leaves the game as it was
}
std::string Rules::buy(Game& game,const Good& good,int count) const {
    const auto* shops=doors_.shops;
    if(!shops||count<1)throw std::logic_error("buy: no such door, or nothing");
    const std::uint64_t cost=std::uint64_t(shops->price(game,good))*std::uint64_t(count);
    if(cost>game.gil)return "There is not enough gil.";
    const auto parts=shops->takes(good);
    for(const auto& part:parts)if(!doors_.bag||doors_.bag->count(game,part.number)<part.count*count)return "Something that it is made of is missing.";
    if(shops->most(game,good)<count)return good.stone?"The stock has no room.":good.spell?"The party knows it already.":"No more of it can be carried.";
    if(good.stone)*std::find_if(game.stock.begin(),game.stock.end(),[](const Stone& s){return s.kind<0;})=Stone{good.number,0};
    else if(good.spell)learnTogether(game,Lesson::Kind::spell,good.number,true);
    else if(const int took=doors_.bag->add(game,good.number,count);took!=count){
        if(took)doors_.bag->take(game,good.number,took);
        return "The bag has no room for it.";
    }
    for(const auto& part:parts)doors_.bag->take(game,part.number,part.count*count); // what is made lies in the bag before
    game.gil-=std::uint32_t(cost);
    return {};
}
namespace {
void earn(Game& game,std::uint64_t gil,std::uint32_t most){game.gil=std::uint32_t(std::min<std::uint64_t>(std::max(most,game.gil),game.gil+gil));}
}
std::string Rules::sell(Game& game,int number,int count) const {
    const auto* shops=doors_.shops;
    if(!shops||!doors_.bag||count<1)throw std::logic_error("sell: no such door, or nothing");
    const auto each=shops->worth(game,number);
    if(each<0)return "No shop takes that.";
    if(!doors_.bag->take(game,number,count))return "The bag does not hold so many.";
    earn(game,std::uint64_t(each)*std::uint64_t(count),shops->purse());
    return {};
}
std::string Rules::sellStone(Game& game,int stockPlace) const {
    if(!doors_.shops||stockPlace<0||std::size_t(stockPlace)>=game.stock.size())throw std::logic_error("sellStone: no such door or place");
    auto& stone=game.stock[std::size_t(stockPlace)];
    if(stone.kind<0)return "Nothing lies there.";
    earn(game,std::uint64_t(std::max(0LL,doors_.shops->worth(stone))),doors_.shops->purse());
    stone=Stone{};
    return {};
}
std::string Rules::refine(Game& game,int ability,std::size_t which,int times,int character) const {
    const auto* door=doors_.refining;
    if(!door||times<1||character<0||std::size_t(character)>=game.characters.size())throw std::logic_error("refine: no such door or character, or nothing");
    const auto& all=door->recipes(ability);
    if(which>=all.size())throw std::logic_error("refine: no such recipe");
    const auto& recipe=all[which];
    const int level=door->level(game,ability);
    if(!level)return "Nobody has learned that.";
    if(level<recipe.level)return "A guardian that knows this must have level "+std::to_string(recipe.level)+".";
    if(door->held(game,recipe.from,character)<recipe.need*times)return "There is not enough of it.";
    if(!door->room(game,recipe.to,character))return "This character has no place for another spell.";
    if(door->times(game,recipe,character)<times)return "No more of what it makes can be held.";
    door->refine(game,recipe,times,character);
    if(recipe.from.kind==Stuff::Kind::spell||recipe.to.kind==Stuff::Kind::spell)cut(game,character,game.characters[std::size_t(character)].hp); // what was junctioned may be less now
    return {};
}
std::string Rules::remodel(Game& game,int character,int row) const {
    const auto* door=doors_.remodel;
    if(!door||!doors_.bag)throw std::logic_error("remodel: no such door");
    auto& c=game.characters.at(std::size_t(character));
    if(!door->serves(c.row))return "Nothing is made for this character.";
    if(c.worn.at(door->place())==row)return "This character has that already.";
    const auto offers=door->offers(game,character);
    const auto found=std::find_if(offers.begin(),offers.end(),[&](const RemodelDoor::Offer& o){return o.row==row;});
    if(found==offers.end())return "Nobody knows how that is made.";
    if(!found->now)return game.gil<door->gil(row)?"There is not enough gil.":"Something for it is missing.";
    door->learn(game); // before anything is gone, as whoever looks at the offers knows them
    game.gil-=door->cost(game,row);
    for(const auto& part:door->parts(row))doors_.bag->take(game,part.number,part.count);
    c.worn[door->place()]=row;
    door->learn(game);
    cut(game,character,c.hp);
    return {};
}
int Rules::read(Game& game,int number) const {
    const auto* kind=doors_.bag?doors_.bag->kindOf(number):nullptr;
    if(!doors_.remodel||!kind||kind->table!="items"||doors_.bag->count(game,number)<1)return -1;
    const auto shown=doors_.remodel->shows(number-kind->first);
    if(shown.empty())return -1;
    int fresh=0;
    for(const int row:shown)if(!game.designs.at(std::size_t(row))){game.designs[std::size_t(row)]=true;++fresh;}
    return fresh;
}
int Rules::everyCard(Game& game) const {
    int came=0;
    for(std::size_t i=0;doors_.refining&&i<game.cards.size();++i){came+=!game.cards[i];game.cards[i]=doors_.refining->mostOf(int(i));}
    game.designs.assign(game.designs.size(),true);
    game.visited.assign(game.visited.size(),true);
    return came;
}
void Rules::leaveHalf(Game& game) const {
    for(auto& p:game.bag)p.count=(p.count+1)/2;
    for(auto& cards:game.cards)cards=(cards+1)/2;
    for(std::size_t i=0;i<game.characters.size();++i){
        auto& c=game.characters[i];
        for(auto& held:c.heldSpells)held.count=(held.count+1)/2;
        if(doors_.stocks)cut(game,int(i),c.hp);
    }
}
int Rules::everyLimit(Game& game) const {
    int learned=0;
    if(const auto* door=doors_.limit)for(auto& c:game.characters){
        for(int level=1;level<=door->tiers();++level)for(int place=0;place<door->places();++place)
            if(door->at(c.row,level,place)>=0&&!door->knows(c,level,place)){door->teach(c,level,place,true);++learned;}
        c.limits.gauge=door->full();
    }
    return learned;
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
void Rules::heal(Game& game,int what) const {
    for(std::size_t i=0;i<game.characters.size();++i){
        if(i<game.known.size()&&!game.known[i])continue;
        auto& c=game.characters[i];
        if(what&4)c.mood=0;
        Worth w;
        try{w=worth(game,int(i));}catch(const std::runtime_error&){continue;} // their record wears what these rules refuse: the pages say so
        for(std::size_t v=0;v<values_.size();++v){
            if(what&1&&values_[v].holds==Holds::hp)c.hp=w.values[v];
            else if(what&2&&values_[v].holds==Holds::mp)c.mp=w.values[v];
        }
    }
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
    if(const auto *equipment=doors_.equipment;const auto* bag=jobs->changesOutfit()?doors_.bag:nullptr){
        if(equipment)for(std::size_t place=0;place<changed.worn.size();++place)if(changed.worn[place]>=0){
            const int number=bag->number(equipment->places()[place].table,changed.worn[place]);
            if(number>=0&&bag->add(tried,number,1)<1)return "The bag has no room for what is worn now.";
            changed.worn[place]=-1;
        }
    }
    if(doors_.cells)doors_.cells->clear(changed);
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
            if(name(kind.table,row).empty()||leftBehind(kind.table,row))continue;
            const int number=kind.first+row;
            const auto at=std::find_if(worn.begin(),worn.end(),[&](const auto& w){return w.first==number;});
            const int room=kind.most-bag->count(game,number)-(at==worn.end()?0:at->second);
            if(room<0)bag->take(game,number,-room); // a bag that was full before: what is worn could not be taken off
            else if(bag->add(game,number,room)>0)++things;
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
