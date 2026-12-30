// Final Fantasy IX: the battles that come to whoever walks.
//
// Equal, step for step, to FFSentinel tools/ff9_encounters.py, which equals
// the game's own program (80038D3C) on its bench. The way counts, not the
// time: every stretch of more than 960 units is a check, the danger grows by
// what the field says, and a throw below an eighth of it brings a battle. The
// first 1440 units of a place, and those after a battle, are free.
#include "encounters.h"
#include <algorithm>
#include <array>
#include <stdexcept>

namespace seraph::neutral {
namespace {
constexpr std::string_view me="ff9-encounters";
constexpr int before=1440,stretch=960;
constexpr int square=300;       // of the ground's units: what the squares of the module's maps are in the middle of its fields
enum Kept {way,danger,last,seed,where,kept}; // between two squares (Game::road)

class Ff9Encounters final:public Provider,public EncountersDoor {
public:
    explicit Ff9Encounters(const Tables& t){
        const auto column=[&](const char* name)->const Column&{return reads(t,me,"encounters",name);};
        const auto &map=column("map"),&x=column("x"),&y=column("y"),&wide=column("wide"),&high=column("high"),&rate=column("rate"),&battles=column("battles"),&upto=column("upto");
        const auto rows=t.table("encounters").rows;
        for(std::size_t i=0;i<rows;++i){
            Waiting w;
            w.map=int(map.number(i));w.x=int(x.number(i));w.y=int(y.number(i));w.wide=int(wide.number(i));w.high=int(high.number(i));w.rate=int(rate.number(i));
            if(battles.listSize(i)!=w.battle.size()||upto.listSize(i)!=w.upto.size())throw std::runtime_error("The module's table \"encounters\" has a row that is not one: it needs four battles and three bounds.");
            for(std::size_t k=0;k<w.battle.size();++k)w.battle[k]=int(battles.listValue(i,k));
            for(std::size_t k=0;k<w.upto.size();++k)w.upto[k]=int(upto.listValue(i,k));
            waiting_.push_back(w);
        }
    }
    void begin(Game& game) const override {game.road.assign(kept,0);game.road[seed]=1;game.road[where]=-1;wake(game);}
    const EncountersDoor* encounters() const override {return this;}

    bool here(const Game&,int map,int x,int y) const override {return find(map,x,y)!=nullptr;}
    void wake(Game& game) const override {game.road.resize(kept,0);game.road[way]=-before;game.road[danger]=0;}
    Met step(Game& game,int map,int x,int y,const std::vector<Worth>&) const override {
        game.road.resize(kept,0);
        auto& road=game.road;
        if(road[where]!=map){wake(game);road[where]=map;} // another place: its way begins
        const auto* w=find(map,x,y);
        if(!w)return {};
        road[way]+=square;
        if(road[way]<=stretch)return {};
        road[way]=0;road[danger]+=w->rate;
        if(toss(road)>=road[danger]>>3)return {};
        road[danger]=0;
        int battle=any(*w,road);
        if(battle==road[last])battle=any(*w,road); // the one before once more: another throw
        road[last]=battle;
        return {battle?battle:-1,true};
    }
private:
    struct Waiting {int map=0,x=0,y=0,wide=0,high=0,rate=0;std::array<int,4> battle{};std::array<int,3> upto{};};
    const Waiting* find(int map,int x,int y) const { // the first row that holds the square; one without a size holds the whole map
        for(const auto& w:waiting_)if(w.map==map&&(!w.wide||(x>=w.x&&y>=w.y&&x<w.x+w.wide&&y<w.y+w.high)))return &w;
        return nullptr;
    }
    static int toss(std::vector<int>& road){
        const auto next=static_cast<std::uint32_t>(road[seed])*1664525u+1013904223u;
        road[seed]=static_cast<int>(next);
        return int(next>>24);
    }
    static int any(const Waiting& w,std::vector<int>& road){
        const int n=toss(road);
        std::size_t k=0;
        while(k<w.upto.size()&&n>=w.upto[k])++k;
        return w.battle[k];
    }
    std::vector<Waiting> waiting_;
};
}
std::unique_ptr<Provider> makeFf9Encounters(const Tables& tables){return std::make_unique<Ff9Encounters>(tables);}
}
