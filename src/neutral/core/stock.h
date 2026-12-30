#pragma once
#include "provider.h"
#include <algorithm>

namespace seraph::neutral {
// Common stock operations for spells held by number. The provider chooses
// the spell table, starting quantities and how the spells affect the party.
class StockPile:public StocksDoor {
public:
    StockPile(std::string_view table,std::size_t spells):spells_(spells),table_(table){}
    void connect(const JunctionDoor* door){junction_=door;}
    std::size_t places() const override {return 32;}
    int most() const override {return full;}
    std::string_view table() const override {return table_;}
    int held(const Character& c,int spell) const override {const auto* h=lies(c,spell);return h?h->count:0;}
    int add(Character& c,int spell,int count) const override {
        if(spell<0||std::size_t(spell)>=spells_)return 0;
        for(auto& h:c.heldSpells)if(h.spell==spell&&h.count>0){const int was=h.count;h.count=std::min(full,was+count);return h.count-was;}
        for(auto& h:c.heldSpells)if(h.spell<0){
            const int took=std::clamp(count,0,full);
            if(took)h={spell,took};
            return took;
        }
        return 0;
    }
    void take(Character& c,int spell,int count) const override {
        if(count<=0)return;
        for(auto& h:c.heldSpells)if(h.spell==spell){
            h.count=std::max(0,h.count-count);
            if(!h.count){h={};lift(c,spell);}
            return;
        }
    }
    void tidy(Character& c) const override {
        for(auto& h:c.heldSpells)if(h.spell<0||h.count<=0)h={};
        for(auto& at:c.junctions)if(at>=0&&!lies(c,at))at=-1;
    }
    bool mayExchange(const Character& a,std::size_t place,const Character& b,std::size_t there) const override {
        const int mine=a.heldSpells.at(place).spell,theirs=b.heldSpells.at(there).spell;
        if((!held(a,theirs)&&!held(b,mine))||mine==theirs)return true;
        return held(a,theirs)+held(b,theirs)<=full&&held(b,mine)+held(a,mine)<=full;
    }
    void exchange(Character& a,std::size_t place,Character& b,std::size_t there) const override {
        auto mine=a.heldSpells.at(place),theirs=b.heldSpells.at(there);
        const auto joined=[](const Character& c,int spell){
            const auto at=spell<0?c.junctions.end():std::find(c.junctions.begin(),c.junctions.end(),spell);
            return at==c.junctions.end()?-1:int(at-c.junctions.begin());
        };
        const int atA=joined(a,mine.spell),atB=joined(b,theirs.spell);
        lift(a,mine.spell);lift(b,theirs.spell);
        if(mine.spell!=theirs.spell){ // what the other has already is put together, where it lies
            const auto together=[&](Character& to,const Character& from,HeldSpell& what,std::size_t& at){
                if(!held(to,what.spell))return;
                what.count=held(to,what.spell)+held(from,what.spell);
                to.heldSpells[at]={};
                at=std::size_t(lies(to,what.spell)-to.heldSpells.data());
            };
            together(b,a,mine,there);together(a,b,theirs,place);
        }
        a.heldSpells[place]=theirs;b.heldSpells[there]=mine;
        // What comes in the stead of a junctioned spell stands there in its stead, where it gives something.
        const auto instead=[&](Character& c,int spell,int at){
            if(at<0)return;
            if(junction_&&junction_->fits(spell,std::size_t(at))){const int again=joined(c,spell);c.junctions[std::size_t(again<0?at:again)]=spell;}
            tidy(c);
        };
        instead(a,theirs.spell,atA);instead(b,mine.spell,atB);
    }
    bool giveAll(Character& from,Character& to) const override {
        bool went=false;
        for(std::size_t k=0;k<from.heldSpells.size();++k){
            const auto h=from.heldSpells[k];
            if(h.spell<0||h.count<=0)continue;
            const int took=add(to,h.spell,h.count);
            went|=took>0;
            take(from,h.spell,took);
        }
        tidy(from);tidy(to);
        return went;
    }
private:
    static const HeldSpell* lies(const Character& c,int spell){
        if(spell>=0)for(const auto& h:c.heldSpells)if(h.spell==spell)return &h;
        return nullptr;
    }
    static void lift(Character& c,int spell){if(spell>=0)std::replace(c.junctions.begin(),c.junctions.end(),spell,-1);}
    std::size_t spells_;
    std::string_view table_;
    static constexpr int full=100;
    const JunctionDoor* junction_=nullptr;
};
}
