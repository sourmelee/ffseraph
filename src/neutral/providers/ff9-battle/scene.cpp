// What the script of a battle sees and does: the numbers of the fighters
// (800BDED4, 800BE1E0) and of the battle (800BE784, 800BE99C).
#include "fight.h"
#include <algorithm>

namespace seraph::neutral::ff9 {
using namespace status;

std::int64_t Fight::value(int place,int what) const {
    if(place<0||place>=placesAll||!f[std::size_t(place)].here)return 0;
    const auto& u=f[std::size_t(place)];
    switch(what){
    case 0x23:return u.hpMost;case 0x24:return u.hp;case 0x25:return u.mpMost;case 0x26:return u.mp;
    case 0x27:return doors_.time->full({u.speed,u.ours,u.now});case 0x28:return u.gauge;case 0x29:return u.level;
    case 0x2A:return u.never>>24;case 0x2B:return u.never&0xFFFFFF;case 0x2C:return u.always>>24;case 0x2D:return u.always&0xFFFFFF;case 0x2E:return u.now>>24;case 0x2F:return u.now&0xFFFFFF;
    case 0x30:return u.none;case 0x31:return u.absorbs;case 0x32:return u.half;case 0x33:return u.weak;
    case 0x34:return u.aimable;case 0x35:return u.hidden;case 0x39:return 0;case 0x3A:return 0;
    case 0x40:return u.row;case 0x41:return place;
    case 0x42:return u.ours?u.body:0x13;       // which figure somebody has; ours have their own
    case 0x43:return u.person;case 0x44:return u.family;case 0x45:return u.ours?u.has(venom|few|poison|asleep):u.stance;case 0x46:return u.number;
    case 0x48:return u.strength;case 0x49:return u.magic;case 0x4A:return u.guard;case 0x4B:return u.evade;case 0x4C:return u.magicGuard;case 0x4D:return u.magicEvade;
    default:return 0xFFFFFF;
    }
}
void Fight::value(int place,int what,std::int64_t to){
    if(place<0||place>=placesAll)return;
    auto& u=f[std::size_t(place)];
    if(!u.here&&!(what==0x20&&(u.who>=0)))return;
    const int v=int(to),byte=v&0xFF;
    switch(what){
    case 0x20:u.here=true;break;                  // it is of the battle again
    case 0x21:dropOrders(place);if(u.here){Happening h;h.kind=Happening::Kind::leaves;h.whom=place;tell(h);}u.here=false;drop(ready_,place);break;
    case 0x22:if(dropOrders(place))u.waiting=false;break;
    case 0x23:u.hpMost=std::max(1,v&0xFFFF);break;
    case 0x24:u.hp=v&0xFFFF;break;
    case 0x25:u.mpMost=v&0xFFFF;break;
    case 0x26:u.mp=v&0xFFFF;break;
    case 0x28:u.gauge=v;break;
    case 0x30:u.none=byte;break;case 0x31:u.absorbs=byte;break;case 0x32:u.half=byte;break;case 0x33:u.weak=byte;break;
    case 0x34:if(state_==2){u.join=0;u.aimable=false;u.goes=false;}else u.join=byte+2;break;
    case 0x35:{
        const bool hide=(v&1)!=0;
        if(u.hidden!=hide&&state_>2){Happening h;h.kind=hide?Happening::Kind::leaves:Happening::Kind::joins;h.whom=place;tell(h);}
        u.hidden=hide;
        break;
    }
    case 0x45:u.stance=(v&1)!=0;break;
    case 0x47:if(beast_[std::size_t(place)])leavings(*beast_[std::size_t(place)]);break;
    case 0x48:u.strength=byte;break;case 0x49:u.magic=byte;break;case 0x4A:u.guard=byte;break;case 0x4B:u.evade=byte;break;case 0x4C:u.magicGuard=byte;break;case 0x4D:u.magicEvade=byte;break;
    case 0x4E:u.waiting=true;u.gauge=doors_.time->full({u.speed,u.ours,u.now});put(place,own,0x14,0xBB,std::uint32_t(v)&0xFFFF);runs_=true;break;
    default:break;                                // figures, shadows, sizes: nothing a rule reads
    }
}
std::int64_t Fight::battle(int what) const {
    switch(what){
    case 0x06:case 0x21:return gil;
    case 0x10:return frogs;
    case 0x19:return showing||(playing_&&!benched_);
    case 0x1B:return result_;
    case 0x1E:case 0x22:return state_;
    case 0x1F:return group_;
    case 0x20:return marks&3;
    case 0x23:return step_;
    case 0x24:return now_&&now_->first<placesAll?std::int64_t(bit(now_->first)):-1;
    case 0x25:return now_?std::int64_t(slot(*now_).at):-1;
    case 0x26:return now_&&now_->first<partySize?f[std::size_t(now_->first)].weapon.element:-1;
    case 0x27:return now_&&now_->first<placesAll?(f[std::size_t(now_->first)].can(ability::noElement)?0:slot(*now_).deed.row.element):-1;
    case 0x28:return setUp_;                      // what stands there already
    case 0x29:return wonExperience_;
    case 0x2A:for(int i=0;i<partySize;++i)if(f[std::size_t(i)].here&&f[std::size_t(i)].number==6)return wants(i,command::phoenix);return 0;
    default:return 0;
    }
}
void Fight::battle(int what,std::int64_t to){
    const int v=int(to);
    switch(what){
    case 0x20: // the fight stops; the script says what comes
        runs_=false;for(const int i:ready_)f[std::size_t(i)].ready=false;ready_.clear();
        state_=5;step_=2;surprised=false;fleeing_=false;
        dropAll(command::transforms,false);
        break;
    case 0x21: // and it is over
        if(state_!=1)break;
        result_=v==1?2:v;
        if(v==1&&marks>>6&1){result_=1;for(int i=0;i<partySize;++i)if(f[std::size_t(i)].here)lift(i,0xBFFFBC00);}
        state_=8;end_=result_==3||result_==6?End::lost:result_==4?End::escaped:End::won;
        {Happening h;h.kind=Happening::Kind::ends;tell(h);}
        break;
    case 0x22:if(state_==1){state_=7;result_=3;end_=End::lost;Happening h;h.kind=Happening::Kind::ends;tell(h);}break;
    case 0x23:if(state_==1){state_=3;step_=0;if((marks&0xC)!=0xC)marks=(marks&~3u)|2;}break; // it goes on
    case 0x26:gil=std::min<long long>(9999999,gil+v);break;
    case 0x27:dragons=std::min(9999,dragons+1);break;
    default:break;                                // songs and cameras
    }
}
void Fight::orders(int place,int moment,int attack,std::uint32_t at){ // 800B1520
    if(place<partySize||place>=placesAll)return;
    auto& u=f[std::size_t(place)];
    if(fleeing_||u.now&0x2021103||(moment==0&&state_!=4)){u.waiting=false;return;}
    const auto key=Key{place,moment==0?own:answers};
    if(moment==0&&u.now&(confused|berserk)){
        const bool us=u.now&confused?(byte()&1)!=0:true;
        at=oneOf(us);attack=beast_[std::size_t(place)]->confused;
    }
    Wait w;
    w.command=moment==0?command::theirs:moment==1?command::answer:command::last;w.number=attack;w.at=at;
    w.deed.row=rowOf(w.command,attack);w.spread=w.deed.row.several();
    if(moment==0)remove(place,defending);else w.first=true;
    slot(key)=w;
    enqueue(key);
}
// A movement of its own and no deed: here it lasts a moment, long enough for the script to see it begin and end.
void Fight::shows(int place,int attack){
    playing_=3;
    shared_[0xC7]|=16; // the show says of itself that it is there: a battle of the castle waits for it (336, 337) [LOW: seen in their scripts only]
    if(place<0||place>=placesAll||!f[std::size_t(place)].here)return;
    Happening h;h.kind=Happening::Kind::acts;h.who=place;h.command=command::theirs;h.what=attack;h.text=nameOf(command::theirs,attack);tell(std::move(h));
}
void Fight::says(int line,const std::array<std::int64_t,8>& numbers){
    const auto found=book_.lines.find({battle_,line});
    if(found==book_.lines.end()||found->second.empty())return;
    std::string text=found->second;
    for(std::size_t i=0;i<numbers.size();++i){
        const std::string mark="[number "+std::to_string(i)+"]";
        for(auto at=text.find(mark);at!=std::string::npos;at=text.find(mark))text.replace(at,mark.size(),std::to_string(numbers[i]));
    }
    words(std::move(text));
}
std::vector<std::array<long long,5>> Fight::queue() const {
    std::vector<std::array<long long,5>> out;
    for(const auto& k:queue_){const Wait& w=slot(k);out.push_back({k.first,k.second,w.command,w.number,w.at});}
    return out;
}
}
