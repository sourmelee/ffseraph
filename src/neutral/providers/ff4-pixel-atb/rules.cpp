// Equal, case for case, to FFSentinel tools/pr_rules_turns.py (ambush,
// escape, gauge, gauge_start, gauge_limit), which are equal to the Steam
// program (BattlePopPlug, BattleFucntion16, BattleProgressATB) on the bench.
#include "rules.h"
#include "../../core/provider.h"
#include <algorithm>
#include <numeric>
#include <stdexcept>

namespace seraph::neutral::ff4pixel {
namespace {
constexpr std::string_view me="ff4-pixel-atb";
constexpr std::array<const char*,4> states{"NORMAL","PREEMPTIVE_ATTACK","BACK_ATTACK","ENEMY_PREEMPTIVE_ATTACK"};
double mean(const std::vector<int>& v){return std::accumulate(v.begin(),v.end(),0)/double(v.size());}
}
TimeConstants TimeConstants::of(const Tables& t){
    const auto &key=reads(t,me,"game_constant_int","key_name"),&one=reads(t,me,"game_constant_int","value1"),&two=reads(t,me,"game_constant_int","value2");
    const auto row=[&](const std::string& name){
        for(std::size_t r=0;r<key.texts.size();++r)if(key.text(r)==name)return r;
        throw std::runtime_error("The module's table \"game_constant_int\" does not say "+name+".");
    };
    const auto number=[&](const std::string& name){return int(one.number(row(name)));};
    TimeConstants k;
    for(std::size_t i=0;i<4;++i){
        const std::string s=states[i];
        k.quick[i]=number("HIGH_WALKING_"+s);k.slow[i]=number("LOW_WALKING_"+s);
        const auto ours=row("ACCUMULATION_ATB_"+s),theirs=row("ENEMY_ACCUMULATION_ATB_"+s);
        k.starts[i]={int(one.number(ours)),int(two.number(ours))};k.theirStarts[i]={int(one.number(theirs)),int(two.number(theirs))};
    }
    k.away=number("HIGH_GETAWAY_PROBABILISTIC");k.awayLow=number("GETAWAY_PROBABILITY_IS_LOW");k.awayMost=number("MAX_GETAWAY_PROBABILITY_RATE");
    k.coefficient=number("ATP_COEFFICIENT");k.theirCoefficient=number("ENEMY_ATP_COEFFICIENT");
    if(k.coefficient<1||k.theirCoefficient<1)throw std::runtime_error("The module's table \"game_constant_int\" has a gauge that would never fill.");
    k.haste=number("MAX_HIGH_SPEED");k.slowness=number("MAX_LOW_SPEED");
    for(std::size_t i=0;i<9;++i)k.inARow[i]=number("ENEMY_CONTINUOUS_ACT_TIMES_LIMIT_"+std::to_string(i+1));
    return k;
}
Beginning beginning(const TimeConstants& k,const std::vector<int>& levels,const std::vector<int>& theirs,const std::array<int,6>& may,const Throw& draw){
    static constexpr std::array<std::size_t,4> column{0,4,1,5}; // which battle_pattern of a formation speaks of each
    auto weights=mean(levels)>mean(theirs)?k.quick:k.slow;
    for(std::size_t i=0;i<4;++i)weights[i]*=std::min(may[column[i]],1);
    const int sum=std::accumulate(weights.begin(),weights.end(),0);
    if(!std::any_of(weights.begin(),weights.end(),[](int w){return w!=0;}))return Beginning::plain;
    int n=draw(0,sum);
    for(std::size_t i=0;i<4;++i)if((n-=weights[i])<0)return Beginning(i);
    return Beginning::theyStrikeFirst;
}
bool getsAway(const TimeConstants& k,const std::vector<int>& levels,const std::vector<int>& theirs,int fear,const Throw& draw){
    const int fell=draw(0,101),chance=(mean(levels)>=mean(theirs)?k.away:k.awayLow)+fear;
    return fell<=std::min(chance,k.awayMost); // 0 to 100 are 101 numbers: a chance of 50 is 51 in 101
}
float grows(const TimeConstants& k,int agility,int weight,bool monster,const std::vector<int>& changes,float pace,float seconds){
    float v=float(double(agility-weight)/k.coefficient);
    v=float(double(v)+1);
    if(monster)v=float(double(v)/k.theirCoefficient);
    const int speed=std::max(std::min(100+std::accumulate(changes.begin(),changes.end(),0),100+k.haste),100-k.slowness);
    const float whole=float(double(seconds)*30),grown=float(double(whole)*v),paced=float(double(grown)*pace);
    return float(double(paced)*float(double(speed)/100));
}
std::vector<int> starts(const TimeConstants& k,Beginning how,std::size_t party,const std::vector<OwnStart>& monsters,const Throw& draw){
    std::vector<int> out;
    const auto side=[&](const std::pair<int,int>& range,std::size_t many){
        for(std::size_t i=0;i<many;++i)out.push_back(range.first||range.second?draw(range.first,range.second+1):-1);
    };
    side(k.starts[std::size_t(how)],party);side(k.theirStarts[std::size_t(how)],monsters.size());
    for(std::size_t i=0;i<monsters.size();++i)if(monsters[i].there)out[party+i]=draw(monsters[i].from,monsters[i].to+1);
    return out;
}
Ordered ordered(const TimeConstants& k,const std::vector<std::pair<int,bool>>& party,int able,const std::vector<Ready>& acts,int row){
    Ordered out;
    const int most=able>=1&&able<=9?k.inARow[std::size_t(able-1)]:0;
    if(std::any_of(party.begin(),party.end(),[](const auto& p){return p.first>=100||!p.second;}))row=0;
    for(std::size_t i=0;i<acts.size();++i){
        if(!acts[i].monster){out.go.push_back(int(i));continue;}
        if(++row<=most)out.go.push_back(int(i));
        else(acts[i].spared?out.later:out.lost).push_back(int(i));
    }
    out.row=row;
    return out;
}
}
