// Field medicine is a property of the row. Reordering the bag changes no effects.
#include "use.h"
#include <algorithm>
#include <stdexcept>

namespace seraph::neutral {
namespace {
struct Remedy {
    std::string effect;
    int amount;
};
std::vector<Remedy> remedies(const Tables& t,std::string_view table){
    const auto& effects=reads(t,"prism-use",table,"field");
    const auto& amounts=reads(t,"prism-use",table,"amount");
    std::vector<Remedy> result;
    for(std::size_t i=0;i<t.table(table).rows;++i){
        Remedy r{effects.text(i),int(amounts.number(i))};
        if(!(r.effect.empty()||r.effect=="hp"||r.effect=="mp"||r.effect=="revive"||r.effect=="both")||
           (!r.effect.empty()&&!r.amount))
            throw std::runtime_error("prism-use: invalid field remedy in "+std::string(table)+" row "+std::to_string(i));
        result.push_back(r);
    }
    return result;
}
bool apply(const Remedy& r,const Someone& s){
    if(!s.who||r.effect.empty())return false;
    auto& c=*s.who;
    const auto hp=c.hp,mp=c.mp;
    if(r.effect=="revive"){
        if(!c.hp)c.hp=std::min(s.hpMost,r.amount);
    }else if(c.hp){
        if(r.effect!="mp")c.hp=std::min(s.hpMost,c.hp+r.amount);
        if(r.effect!="hp")c.mp=std::min(s.mpMost,c.mp+r.amount);
    }
    return c.hp!=hp||c.mp!=mp;
}
bool available(const std::vector<Remedy>& list,int row){
    return row>=0&&std::size_t(row)<list.size()&&!list[std::size_t(row)].effect.empty();
}
class PrismUse final:public Provider,public UsesDoor {
    const std::vector<Remedy> items_,spells_;
    const PointsDoor* mp_=nullptr;
public:
    explicit PrismUse(const Tables& t):items_(remedies(t,"items")),spells_(remedies(t,"attacks")){}
    const UsesDoor* uses() const override {return this;}
    void meet(const Doors& doors) override {
        mp_=doors.points;
        if(!mp_)throw std::runtime_error("prism-use requires mp");
    }
    std::string_view table() const override {return "items";}
    bool offers(int row) const override {return available(items_,row);}
    bool forAll(int) const override {return false;}
    bool wantsSavePoint(int) const override {return false;}
    bool casts(int row) const override {return available(spells_,row);}
    bool spreads(int row) const override {return casts(row);}
    std::vector<std::string> moods(const Character&) const override {return {};}
    Used use(int row,const std::vector<Someone>& party,std::size_t target,bool) const override {
        if(!offers(row))return Used::unknown;
        return apply(items_[std::size_t(row)],party.at(target))?Used::done:Used::nothing;
    }
    Used cast(int row,int cost,const std::vector<Someone>& party,std::size_t caster,
              const Worth&,std::size_t target,bool all) const override {
        if(!casts(row))return Used::unknown;
        auto* from=party.at(caster).who;
        if(!from||!from->hp||cost<0||!mp_->enough(*from,cost))return Used::nothing;
        const auto& r=spells_[std::size_t(row)];
        bool done=false;
        if(all){
            for(const auto& person:party)if(apply(r,person))done=true;
        }else done=apply(r,party.at(target));
        if(!done)return Used::nothing;
        mp_->pay(*from,cost);
        return Used::done;
    }
};
}
std::unique_ptr<Provider> makePrismUse(const Tables& t){return std::make_unique<PrismUse>(t);}
}
