#include "rules.h"
#include <algorithm>

namespace seraph::neutral::ffdset {
namespace {
const Ability& of(const Abilities& all,int id){return all.at(std::size_t(id));}
int& cell(Cells& cells,int at){return cells.at(std::size_t(at));}
// Cells from..from+cost-1 are cleared, whatever reaches into them as a whole, then the ability lies there.
void lay(Cells& cells,int count,int at,int ability,int cost){
    for(int k=0;k<cost;++k)if(cell(cells,at+k))release(cells,count,at+k);
    cell(cells,at)=ability;
    for(int k=1;k<cost;++k)cell(cells,at+k)=-k;
}
}
void release(Cells& cells,int count,int at){
    const int there=cell(cells,at),head=at+std::min(there,0);
    cell(cells,head)=0;
    for(int tail=head+1;tail<count&&cell(cells,tail)<0;++tail)cell(cells,tail)=0;
}
bool put(Cells& cells,int count,int at,int ability,const Abilities& all){
    if(at<0||ability<1)return false;
    const int cost=of(all,ability).cost;
    if(at+cost>count)return false;
    if(cost)lay(cells,count,at,ability,cost);else cell(cells,at)=ability;
    return true;
}
bool add(Cells& cells,int count,int ability,const Abilities& all){
    const int cost=of(all,ability).cost;
    for(int at=0;at<count;++at){
        if(cell(cells,at)||at+cost>count)continue;
        if(ability>=1)put(cells,count,at,ability,all);
        return true;
    }
    return false;
}
bool fits(int count,int at,int ability,const Abilities& all){return at+of(all,ability).cost<=count;}
int above(Cells& cells,int count,int at,int ability,const Abilities& all){
    const int lifted=cell(cells,at),cost=of(all,ability).cost;
    if(lifted)release(cells,count,at);
    int found=-1;
    for(int up=0;up<cost&&found<0;++up){
        const int from=std::max(0,std::min(count-1-up,at-up));
        if(from+cost>count)continue;
        bool empty=true;
        for(int k=0;k<cost;++k)empty=empty&&!cell(cells,from+k);
        if(empty)found=from;
    }
    if(lifted>0)put(cells,count,at,lifted,all); // it lies there again, found or not
    return found;
}
bool sound(const Cells& cells,int count,const Abilities& all){
    if(cells.size()!=mostCells||(count<int(mostCells)&&cells[std::size_t(std::max(0,count))]<0))return false;
    for(std::size_t at=0;at<cells.size();){
        const int there=cells[at];
        if(there<0||std::size_t(there)>=all.size())return false;
        const auto cost=std::size_t(there?std::max(1,of(all,there).cost):1);
        if(at+cost>cells.size())return false;
        for(std::size_t k=1;k<cost;++k)if(cells[at+k]!=-int(k))return false;
        at+=cost;
    }
    return true;
}
std::vector<int> list(const Abilities& all,const std::function<bool(int)>& learned,bool commandsOnly){
    std::vector<int> out;
    for(int id=firstListed;id<std::min(int(all.size()),most);++id){
        const auto& a=of(all,id);
        if((a.flags&hidden)||!learned(id))continue;
        if(a.family){
            const auto weaker=std::find_if(out.begin(),out.end(),[&](int there){return of(all,there).family==a.family&&of(all,there).step<a.step;});
            if(weaker!=out.end()){*weaker=id;continue;}
        }
        if(!commandsOnly||a.command)out.push_back(id);
    }
    return out;
}
void sort(std::vector<int>& listed,int order,const Abilities& all,const std::vector<std::vector<int>>& taught){
    const auto key=[&](int id){
        const auto& a=of(all,id);
        std::uint32_t bits=0;
        if(order>1)bits=(std::uint32_t(a.cost)+1)<<28;
        if(order)bits|=((std::uint32_t(a.group)+1)<<16)|(a.kind&1?0x1000000U:0x2000000U);
        bits|=std::uint32_t(id)+1;
        if(order<1||order>2){
            std::uint32_t place=0;
            for(std::size_t job=0,found=0;job<taught.size()&&!found;++job)for(std::size_t level=0;level<taught[job].size();++level){
                const int what=taught[job][level];
                if(what<0||(of(all,what).family?of(all,what).family!=a.family:what!=id))continue;
                place=std::uint32_t(level+21*job);
                found=1;
                break;
            }
            bits|=(place+1)<<16;
        }
        return std::int32_t(bits); // as the machine compares it
    };
    std::vector<std::pair<std::int32_t,int>> all_;
    for(const int id:listed)all_.emplace_back(key(id),id);
    std::sort(all_.begin(),all_.end()); // no two keys are the same: each holds its number
    for(std::size_t i=0;i<listed.size();++i)listed[i]=all_[i].second;
}
bool covered(int ability,const std::vector<int>& innate,const Cells& cells,int count,const Abilities& all){
    if(ability<1)return false;
    const auto& a=of(all,ability);
    const auto covers=[&](int there){
        if(there<1)return false;
        const auto& b=of(all,there);
        return there==ability||(a.family&&a.family==b.family&&a.step<b.step);
    };
    return std::any_of(innate.begin(),innate.end(),covers)||std::any_of(cells.begin(),cells.begin()+std::clamp<std::ptrdiff_t>(count,0,std::ptrdiff_t(cells.size())),covers);
}
Families families(const std::vector<int>& innate,const Cells& cells,int count,const Abilities& all,const std::vector<std::uint32_t>& ofCommands,const std::function<bool(int)>& learned){
    Families out;
    const auto add=[&](int id){
        if(id<0)return; // the cell before it lies over this one
        const auto& a=of(all,id);
        if(a.command&&a.ranks)out.set|=ofCommands.at(std::size_t(a.command));
    };
    for(const int id:innate)add(id);
    for(int i=0;i<std::min(count,int(cells.size()));++i)if(cells[std::size_t(i)]>0)add(cells[std::size_t(i)]);
    out.learned=out.set;
    for(int id=0;id<std::min(int(all.size()),most);++id){
        const auto& a=all[std::size_t(id)];
        if(learned(id)&&!(a.flags&hidden)&&a.command)out.learned|=ofCommands.at(std::size_t(a.command));
    }
    return out;
}
void take(Selection& s,int id,const Abilities& all,const std::vector<std::uint32_t>& families,const std::function<bool(int)>& learned){
    if(id<1)return;
    const auto& a=of(all,id);
    const auto bits=[&]{s.marks|=a.marks;s.wears|=a.wears;s.keepsOut|=a.keepsOut;};
    if(!a.command){
        if(s.chosen.size()>=std::size_t(most))return;
        s.chosen.push_back(id);
        bits();
        return;
    }
    bool placed=false;
    for(int& has:s.chosen){
        const auto& there=of(all,has);
        if(has==id)return; // twice does nothing
        if(there.command==a.command){
            if(there.ranks<a.ranks)has=id;
            placed=true;
            break;
        }
        if(there.family==a.family&&there.step<a.step){has=id;placed=true;}
    }
    if(!placed){
        if(s.chosen.size()>=std::size_t(most))return;
        s.chosen.push_back(id);
    }
    bits();
    const auto opens=[&](int ranks){for(std::size_t k=0;k<s.opens.size();++k)if(families.at(std::size_t(a.command))>>k&1)s.opens[k]=(s.opens[k]|ranks)&0xFFFF;};
    opens(a.ranks);
    // Every other step of it that was learned counts too.
    for(int u=firstListed;u<std::min(int(all.size()),most);++u){
        const auto& other=of(all,u);
        if(u!=id&&!(other.flags&upgrades)&&other.command==a.command&&other.cost==a.cost&&learned(u))opens(other.ranks);
    }
}
std::vector<int> commands(const Selection& s,const Abilities& all){
    std::vector<int> out;
    for(const int id:s.chosen)if(const int c=of(all,id).command)out.push_back(c);
    out.insert(out.end(),{2,3,4}); // an item, to defend, to change what is worn
    return out;
}
std::array<int,7> gains(const std::array<int,7>& values,const std::vector<int>& chosen,const Abilities& all){
    std::array<int,7> out{};
    for(const int id:chosen){
        const auto& a=of(all,id);
        for(std::size_t i=0;i<out.size();++i)if(a.lifts>>i&1)out[i]+=a.plain+(a.hundredths?std::max(1,values[i]*a.hundredths/100):0);
    }
    return out;
}
}
