#include "rules.h"
#include "providers/ff7-equipment/equipment.h"
#include "providers/ff7-levels/levels.h"
#include "providers/ff7-materia/materia.h"
#include <algorithm>
#include <array>
#include <stdexcept>

namespace seraph::neutral {
namespace {
using Maker=std::unique_ptr<Provider>(*)(const Tables&);
struct Made {std::string_view name;Maker make;};
constexpr std::array<Made,3> made{{{"ff7-levels",makeFf7Levels},{"ff7-equipment",makeFf7Equipment},{"ff7-materia",makeFf7Materia}}};
Maker makerOf(std::string_view name){
    for(const auto& m:made)if(m.name==name)return m.make;
    return nullptr;
}
// Stages run in this order of slots, then the rest as the card names them:
// growth says what a character has, equipment lifts it, abilities come last.
constexpr std::array<std::string_view,3> first{"growth","equipment","abilities"};
}
bool hasProvider(std::string_view name){return makerOf(name)!=nullptr;}

Rules::Rules(const Ruleset& ruleset,const Tables& tables){
    std::vector<std::pair<std::string,std::string>> order;
    for(const auto slot:first)for(const auto& c:ruleset.chosen)if(c.first==slot)order.push_back(c);
    for(const auto& c:ruleset.chosen)if(std::find(first.begin(),first.end(),c.first)==first.end())order.push_back(c);
    for(const auto& [slot,name]:order){
        const auto make=makerOf(name);
        if(!make){waiting_.push_back(name);continue;}
        providers_.push_back(make(tables));
        const auto& p=*providers_.back();
        if(p.levels())doors_.levels=p.levels();
        if(p.equipment())doors_.equipment=p.equipment();
        if(p.sockets())doors_.sockets=p.sockets();
        if(p.stones())doors_.stones=p.stones();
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
    s.base.assign(n,0);s.percent.assign(n,0);s.plain.assign(n,0);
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
}
