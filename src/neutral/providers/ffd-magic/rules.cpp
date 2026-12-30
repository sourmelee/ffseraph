#include "rules.h"
#include <algorithm>
#include <array>
#include <utility>

namespace seraph::neutral::ffdcast {
namespace {
// The original's own way to sort; what is alike does not keep its order, so it has to be done step for step.
void sort(std::vector<int>& keys,std::vector<Listed>& values){
    std::vector<std::array<int,2>> parts;
    if(!keys.empty())parts.push_back({0,int(keys.size())-1});
    while(!parts.empty()){
        const auto [low,high]=parts.back();
        parts.pop_back();
        if(low>=high)continue;
        const auto key=[&](int i)->int&{return keys[std::size_t(i)];};
        const int middle=(key(low+(high-low)/2)+key(low)+key(high))/3;
        int from=low,to=high,up=0,steps=0;
        for(;;){
            up=from;while(key(up)<middle)++up;
            int down=to;while(middle<key(down))--down;
            steps=up-from+1;
            if(down<=up||key(up)==key(down))break;
            std::swap(key(up),key(down));std::swap(values[std::size_t(up)],values[std::size_t(down)]);
            from=up;to=down;
        }
        if(high<=low+1||low+1-from==steps)continue;
        if(up-1!=low&&low<=up-1)parts.push_back({low,up-1});
        if(high>up)parts.push_back({up,high});
    }
}
}
std::vector<Listed> commands(const std::vector<Command>& all,int side,std::uint32_t set,std::uint32_t learned,std::uint32_t known){
    std::vector<Listed> out;
    std::vector<int> keys;
    for(std::size_t i=0;i<all.size();++i){
        const auto& c=all[i];
        if(!(c.menu&inMenu)||(c.side&&!(c.side&side)))continue;
        if(!((c.menu&withAbility)&&(c.families&learned))&&!((c.menu&withSpell)&&(c.families&known)))continue;
        out.push_back({int(i),(c.families&set)!=0});
        keys.push_back(c.order);
    }
    sort(keys,out);
    return out;
}
int columns(const Command& c){return c.lists&threeColumns?3:2;}
std::vector<int> list(const Command& c,const std::vector<Spell>& spells,const std::function<bool(int)>& known){
    std::vector<int> out;
    const auto wide=std::size_t(columns(c));
    for(int family=1;family<20;++family){
        if(!(c.families>>family&1U))continue;
        std::size_t kept=out.size();
        for(std::size_t i=0;i<spells.size();++i){
            if(spells[i].family!=family)continue;
            if(known(int(i))){out.push_back(int(i));kept=out.size();}
            else if(!(c.menu&noGaps))out.push_back(0);
        }
        while(kept%wide)++kept;
        out.resize(kept,0);
        // what stood there behind the last known one is nothing
    }
    return out;
}
bool open(const Spell& s,const std::vector<std::uint32_t>& opens){
    if(!s.level)return true;
    return s.family>=0&&std::size_t(s.family)<opens.size()&&(opens[std::size_t(s.family)]>>((s.level-1)&31)&1U);
}
}
