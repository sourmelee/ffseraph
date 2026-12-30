// Final Fantasy VII: the battles that come to whoever walks.
//
// Equal, step for step, to FFSentinel tools/ff7_encounters.py, which equals
// the game's own program (FIELD.BIN 800ABA70) on its bench. The game checks
// every eighth picture in which the leader moves; the danger grows by the
// leader's speed over the field's rareness, so it is the way that counts, not
// the time. Here a square is such a check at a run: in eight pictures one
// runs 128 of the floor's units, which is Cloud's own height there.
#include "encounters.h"
#include <algorithm>
#include <array>
#include <stdexcept>

namespace seraph::neutral {
namespace {
constexpr std::string_view me="ff7-encounters";
constexpr int running=8;        // the leader's speed at a run, in the field's scale
constexpr int turn=13;          // taken off the first throws whenever all the numbers are through
constexpr int plain=6,behind=8,places=10; // of a row: six plain battles, two from behind, one from the side, one from both sides
constexpr int preEmptive=10,mastered=5;   // the Materia, and its level at which one is met from behind half as often
// What is kept between two squares (Game::road).
enum Kept {danger,at,off,other,last,table,kept};

class Ff7Encounters final:public Provider,public EncountersDoor {
public:
    explicit Ff7Encounters(const Tables& t){
        const auto column=[&](const char* name)->const Column&{return reads(t,me,"encounters",name);};
        const auto &map=column("map"),&second=column("second"),&x=column("x"),&y=column("y"),&wide=column("wide"),&high=column("high"),&rare=column("rareness"),&scale=column("scale"),&battles=column("battles"),&weights=column("weights");
        const auto rows=t.table("encounters").rows;
        for(std::size_t i=0;i<rows;++i){
            Waiting w;
            w.map=int(map.number(i));w.second=second.number(i)!=0;
            w.x=int(x.number(i));w.y=int(y.number(i));w.wide=int(wide.number(i));w.high=int(high.number(i));
            w.grows=rare.number(i)?int(scale.number(i))*running/int(rare.number(i)):0;
            if(!rare.number(i)||battles.listSize(i)!=places||weights.listSize(i)!=places)throw std::runtime_error("The module's table \"encounters\" has a row that is not one: it needs a rareness, ten battles and ten weights.");
            for(std::size_t k=0;k<places;++k){
                w.battle[k]=int(battles.listValue(i,k));
                const int weight=int(weights.listValue(i,k));
                if(weight>63)throw std::runtime_error("The module's table \"encounters\" has a weight above 63.");
                w.weight[k]=weight>31?weight-64:weight; // the game takes it for a signed number
            }
            waiting_.push_back(w);
        }
        const auto& number=reads(t,me,"field_random_table","number");
        if(t.table("field_random_table").rows!=dice_.size())throw std::runtime_error("The module's table \"field_random_table\" needs 256 numbers.");
        for(std::size_t i=0;i<dice_.size();++i)dice_[i]=int(number.number(i));
    }
    void meet(const Doors& doors) override {stones_=doors.stones;sockets_=doors.sockets;}
    void begin(Game& game) const override {game.road.assign(kept,0);}
    const EncountersDoor* encounters() const override {return this;}

    bool here(const Game& game,int map,int x,int y) const override {return find(game,map,x,y)!=nullptr;}
    void wake(Game& game) const override {game.road.resize(kept,0);game.road[danger]=0;}
    Met step(Game& game,int map,int x,int y,const std::vector<Worth>& party) const override {
        game.road.resize(kept,0);
        const auto* w=find(game,map,x,y);
        if(!w)return {};
        auto& road=game.road;
        int more=0,fewer=0,first=16;
        for(const auto& one:party)if(const auto& does=one.abilities.party;does.size()>=5){more+=does[1];first+=does[3];fewer+=does[4];}
        const int rate=fewer<=more+16?std::min(32,(more+16-fewer)&255):2;
        first=std::min(85,first&255);
        road[danger]+=w->grows;
        const bool surprise=toss(road)<first;
        if(toss(road)>=road[danger]*rate>>12)return {};
        const bool warned=forewarned(game);
        int upto=0;
        const int n=which(road);
        for(std::size_t k=plain;k<places;++k){
            const int weight=w->weight[k];
            upto=(upto+(warned&&k!=behind?weight>>1:weight))&255; // who is warned is met from behind and from both sides half as often
            if(n<upto)return {w->battle[k],surprise&&k>=behind};
        }
        int battle=any(*w,road);
        if(battle<0)battle=w->battle[plain-1];
        if(battle==road[last]){ // the one before once more: another throw
            battle=any(*w,road);
            if(battle<0)return {w->battle[plain-1],surprise}; // the sixth is taken without being remembered
        }
        road[last]=battle;
        return {battle,surprise};
    }
private:
    struct Waiting {int map=0,x=0,y=0,wide=0,high=0,grows=0;bool second=false;std::array<int,places> battle{},weight{};};
    const Waiting* find(const Game& game,int map,int x,int y) const { // the first row that holds the square; one without a size holds the whole map
        const bool second=game.road.size()>table&&game.road[table];
        for(const auto& w:waiting_)if(w.map==map&&w.second==second&&(!w.wide||(x>=w.x&&y>=w.y&&x<w.x+w.wide&&y<w.y+w.high)))return &w;
        return nullptr;
    }
    int toss(std::vector<int>& road) const {
        road[at]=(road[at]+1)&255;
        if(!road[at])road[off]=(road[off]+turn)&255;
        return (dice_[std::size_t(road[at])]-road[off])&255;
    }
    int which(std::vector<int>& road) const {road[other]=(road[other]+1)&255;return dice_[std::size_t(road[other])]>>2;}
    int any(const Waiting& w,std::vector<int>& road) const { // one of the first five; -1 none of them
        const int n=which(road);
        int upto=0;
        for(std::size_t k=0;k+1<plain;++k)if(n<(upto=(upto+w.weight[k])&255))return w.battle[k];
        return -1;
    }
    // As the game's own numbers stand it: the last of the party who was reckoned says it for all.
    bool forewarned(const Game& game) const {
        if(!stones_||!sockets_)return false;
        for(auto who=game.party.rbegin();who!=game.party.rend();++who)if(*who>=0){
            const auto& c=game.characters[std::size_t(*who)];
            for(const auto& [stone,socket]:sockets_->sockets(c)){
                (void)socket;
                if(const auto& s=c.stones[std::size_t(stone)];s.kind==preEmptive&&stones_->level(s.kind,s.points)==mastered)return true;
            }
            return false;
        }
        return false;
    }
    std::vector<Waiting> waiting_;
    std::array<int,256> dice_{};
    const StonesDoor* stones_=nullptr;
    const SocketsDoor* sockets_=nullptr;
};
}
std::unique_ptr<Provider> makeFf7Encounters(const Tables& tables){return std::make_unique<Ff7Encounters>(tables);}
}
