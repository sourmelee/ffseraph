// What a battle leaves behind: the program of the spoils (folder 0, file 101:
// 801F0C0C, 801F26F8, 801F20A8, 801F2BBC) and 800C12CC, 800C1854.
#include "fight.h"
#include <algorithm>

namespace seraph::neutral::ff9 {
using namespace status;
namespace {
std::uint32_t scaleReward(std::uint32_t base,int rate){
    if(rate==1)return base;
    if(rate<=0)return 0;
    return std::uint32_t(std::min<std::uint64_t>(0xFFFFFFFFu,std::uint64_t(base)*std::uint64_t(rate)));
}
}

void Fight::leavings(const Beast& b){ // 800C12CC: the first item always, and perhaps one of the others, each of those once for all monsters of a kind in a battle
    wonGil_+=b.gil;wonExperience_+=b.experience;
    if(wonThings_.size()<16){
        constexpr std::array<std::pair<std::size_t,int>,3> rare{{{3,1},{2,32},{1,96}}};
        for(const auto& [i,n]:rare){
            const auto gone=std::pair{&b,i};
            if(byte()<n&&b.leaves[i]!=Book::nothing&&std::find(left_.begin(),left_.end(),gone)==left_.end()){wonThings_.push_back(b.leaves[i]);left_.push_back(gone);break;}
        }
        if(b.leaves[0]!=Book::nothing)wonThings_.push_back(b.leaves[0]);
    }
    if(card_<0&&b.card<100&&byte()<32)card_=b.card;
}
Spoils Fight::settle(Game& game){
    Spoils out;
    if(settled_)return out;
    settled_=true;
    const bool won=end_==End::won,escaped=end_==End::escaped;
    const auto everyone=[&](int n){for(int i=0;i<partySize;++i)if(f[std::size_t(i)].here&&f[std::size_t(i)].can(n))return true;return false;};
    if(doors_.bag)for(std::size_t i=0;i<spent_.size();++i){if(spent_[i]>0)doors_.bag->take(game,int(i),spent_[i]);else if(spent_[i]<0)doors_.bag->add(game,int(i),-spent_[i]);}
    game.gil=std::uint32_t(std::clamp<long long>(gil,0,9999999));
    if(won){
        out.experience=scaleReward(std::uint32_t(wonExperience_),game.boosts.expRate);
        out.points=scaleReward(wonExperience_||wonGil_||!wonThings_.empty()?std::uint32_t(meeting_.groups[std::size_t(group_)].points):0,game.boosts.apRate);
        out.gil=scaleReward(std::uint32_t(wonGil_+(everyone(ability::millionaire)?wonGil_>>1:0)),game.boosts.gilRate);
        out.items=wonThings_;
    }else if(escaped){
        long long all=0;
        for(const int n:beaten_)all+=n;
        if(paidFlight_)game.gil-=std::uint32_t(std::min<long long>(game.gil,all/10));
        else if(everyone(ability::fleeGil))out.gil=std::uint32_t(all/10);
    }
    game.gil=std::uint32_t(std::min<std::uint64_t>(std::uint64_t(game.gil)+out.gil,9999999));
    if(doors_.bag)for(const int thing:out.items)doors_.bag->add(game,thing,1);
    int sharing=0;
    const auto gets=[&](const Fighter& u){return u.here&&!(u.now&(dead|petrified|zombie|virus))&&u.hp;};
    for(int i=0;i<partySize;++i)sharing+=gets(f[std::size_t(i)]);
    const auto each=out.experience/std::uint32_t(std::max(1,sharing));
    for(int i=0;i<partySize;++i){
        const auto p=std::size_t(i);
        if(seat_[p]<0)continue;
        auto& c=game.characters.at(std::size_t(game.party.at(std::size_t(seat_[p]))));
        auto& u=f[p];
        c.hp=u.now&dead?0:std::min(u.hp,u.hpMost);c.mp=u.mp;
        const bool cleaned=u.can(ability::guardianMog);
        c.mood=cleaned?0:int(u.now&0x7F);
        c.limits.gauge=u.now&trance?0:u.trance;
        Spoils::Grown grown;
        grown.character=c.row;grown.from=c.level;
        if(won){
            if(gets(u)){
                if(doors_.learning){
                    for(const int place:doors_.learning->gain(c,int(out.points)*(u.can(ability::abilityUp)?2:1)))grown.learnt.push_back(place);
                }
                if(doors_.levels&&doors_.levels->gains())doors_.levels->gain(c,each+(u.can(ability::levelUp)?each>>1:0),[]{return 0;});
            }
            if(game.boosts.healAfter){
                c.hp=u.hpMost;c.mp=u.mpMost;c.mood=0;
            }
        }
        if(doors_.learning)for(const auto& [who,action]:taught_)if(who==i)for(const auto& [place,own]:doors_.learning->list(c))if(own.number==action&&!own.settable&&std::size_t(place)<c.learned.size()&&c.learned[std::size_t(place)]<own.need){c.learned[std::size_t(place)]=own.need;grown.learnt.push_back(place);}
        grown.to=c.level;
        if(won||!grown.learnt.empty())out.grown.push_back(std::move(grown));
    }
    if(won&&game.boosts.reserveShare)for(std::size_t who=0;who<game.characters.size();++who){
        if(who<game.known.size()&&!game.known[who])continue;
        bool there=false;
        for(int i=0;i<partySize;++i)if(seat_[std::size_t(i)]>=0&&game.party[std::size_t(seat_[std::size_t(i)])]==int(who))there=true;
        if(there)continue;
        auto& c=game.characters[who];
        Spoils::Grown grown;
        grown.character=c.row;grown.from=c.level;
        if(doors_.learning)for(const int place:doors_.learning->gain(c,int(out.points)))grown.learnt.push_back(place);
        if(doors_.levels&&doors_.levels->gains())doors_.levels->gain(c,each,[]{return 0;});
        grown.to=c.level;
        if(grown.to!=grown.from||!grown.learnt.empty())out.grown.push_back(std::move(grown));
    }
    game.shared=shared_;
    if(escaped)++game.fled;
    return out;
}
}
