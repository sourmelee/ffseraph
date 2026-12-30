#include "rules.h"
#include <algorithm>
#include <stdexcept>

namespace seraph::neutral::ffdparty {
namespace {
constexpr int mostGil=99999999,mostOfOne=99;
constexpr int plain=0,weapons=14,firstWorn=16,lastWorn=23; // kinds: things that are used; weapons 1 to 14; armour and the like
}
int placeOf(const Places& places,int who){
    if(who==-1)return -1;
    const auto at=std::find(places.begin(),places.end(),who);
    return at==places.end()?-1:int(at-places.begin());
}
int firstFree(const Places& places){
    const auto at=std::find(places.begin(),places.end(),-1);
    return at==places.end()?-1:int(at-places.begin());
}
void stand(Places& places,Members& members,int place,int who,int row){
    if(place<0||std::size_t(place)>=places.size()||placeOf(places,who)!=-1)return;
    places[std::size_t(place)]=who;
    if(who>=0&&std::size_t(who)<members.size())members[std::size_t(who)].row=row;
}
void standUp(const Places& places,Members& members){
    const auto each=[&](auto&& f){for(const int who:places)if(who>=0&&std::size_t(who)<members.size())f(members[std::size_t(who)]);};
    bool any=false;
    each([&](const Member& m){any=any||m.states&(stone|down);});
    if(any)each([](Member& m){m.states&=~std::uint32_t(stone|down);if(!m.hp)m.hp=1;});
}
void lineUp(Places& places,Members& members,const std::vector<std::pair<int,int>>& line){
    std::fill(places.begin(),places.end(),-1);
    for(std::size_t i=0;i<line.size();++i)stand(places,members,int(i),line[i].first,line[i].second);
    standUp(places,members);
}
void join(Places& places,Members& members,const Coming& c){
    if(!c.comes)stand(places,members,placeOf(places,c.who),-1,0);
    else{
        int place=c.place;
        if(c.named){
            if(place<0||std::size_t(place)>=places.size())throw std::logic_error("ffd-parties: no such place");
            if(!c.insists&&places[std::size_t(place)]!=-1)place=firstFree(places);
        }else place=placeOf(places,c.who)!=-1?placeOf(places,c.who):firstFree(places);
        const int row=!c.keepsRow?c.row:c.who>=0&&std::size_t(c.who)<members.size()?members[std::size_t(c.who)].row:0;
        stand(places,members,place,c.who,row);
    }
    standUp(places,members);
}

std::int64_t rank(int number,const Thing& t,const std::array<int,18>& uses,int turned){
    std::uint64_t group=0;
    if(t.kind==plain){
        group=std::uint64_t(3)<<40;
        if(t.marks&8)group=std::uint64_t(1)<<40;
        if(t.marks&1)group=0;
        if(t.marks&0x200)group=std::uint64_t(2)<<40;
    }
    const std::int32_t much=t.kind>=1&&t.kind<=lastWorn?t.first*0x100+t.second:t.use>=0&&std::size_t(t.use)<uses.size()?uses[std::size_t(t.use)]<<8:0xffff;
    const int block=(t.kind>=1&&t.kind<=weapons?4:t.kind>=firstWorn&&t.kind<=lastWorn?5:3)-turned;
    const std::uint64_t which=std::uint32_t(block%3);
    return std::int64_t((std::uint64_t(number)|std::uint64_t(t.kind)<<52)+group+(which<<60)+std::uint64_t(std::int64_t(much)*0x400));
}
std::vector<int> arranged(Counts& counts,const std::vector<Thing>& things,const std::array<int,18>& uses,int turned){
    std::vector<std::pair<std::int64_t,int>> order;
    for(std::size_t i=0;i<counts.size();++i)if(counts[i]>0){
        if(things.at(i).kind<neverKept)order.emplace_back(rank(int(i),things[i],uses,turned),int(i));
        else counts[i]=0;
    }
    std::sort(order.begin(),order.end());
    std::vector<int> out;
    for(const auto& one:order)out.push_back(one.second);
    return out;
}
int together(int gil,int more,int still){return std::min(int(std::uint32_t(gil)+std::uint32_t(more)+std::uint32_t(still)),mostGil);}
void merge(std::array<Counts,3>& bags,const std::vector<Thing>& things){
    for(std::size_t from=1;from<bags.size();++from)for(std::size_t i=0;i<bags[from].size();++i){
        auto& there=bags[from][i];
        if(there<=0)continue;
        if(things.at(i).kind!=neverKept)bags[0][i]=std::clamp(bags[0][i]+there,0,mostOfOne);
        there=0;
    }
}
}
