#include "fight.h"
#include <algorithm>
#include <stdexcept>

namespace seraph::neutral::ff9 {
using namespace status;
namespace {
constexpr std::uint32_t kept=0x7F;                       // statuses that outlive a battle
constexpr int around=placesAll;                          // the place of the party's flight among the orders
constexpr int noPose=1<<6,mayFlee=1<<7;                  // bits of the battle's marks (bits 4 and 5 of its record, turned over)
constexpr int phoenixPinion=0xF9;
constexpr std::array<std::uint32_t,3> wearing{venom,poison,regen};
int figure(int who,int look,int story){ // 80033280: the figure goes by the weapon, and with some by how far the story is
    switch(who){
    case 0:return look==1?0:1;
    case 1:return 2;
    case 2:return (story<0x283C?3:5)+(look==7);
    case 3:return 7;
    case 4:return 12;
    case 5:return 9;
    case 6:return 10+(look==7);
    case 7:case 8:case 9:return who+6;
    case 10:return story>=1500&&story<1600?17:16;
    default:return 18;
    }
}
}

Fight::Fight(const Book& book,const Doors9& doors,const Game& game,const std::vector<Worth>& worths,std::size_t battle,std::uint32_t chance,int speed,int group,const std::vector<int>* fed):
    Blows(book),doors_(doors),meeting_(book.meetings.at(battle)),battle_(int(battle)),seed_(chance?chance:1){
    boosts_=game.boosts;
    seat_.fill(-1);
    if(fed){benched_=true;fed_.assign(fed->begin(),fed->end());}
    combo=doors_.time->clock(speed);
    for(std::size_t i=0;i<worths.size()&&i<game.party.size();++i)if(game.party[i]>=0)for(const int n:worths[i].abilities.support){alert_|=n==192+ability::alert;initiative_|=n==192+ability::initiative;}
    gil=game.gil;shared_=game.shared;shared_.resize(std::max<std::size_t>(shared_.size(),2048),0);
    if(doors_.bag)for(const auto& place:game.bag)if(place.number>=0&&place.number<Book::nothing)stock[std::size_t(place.number)]+=place.count;
    marks=std::uint32_t(meeting_.marks^0x30)<<2;
    std::vector<int> rows(std::size_t(partySize),-1);
    for(std::size_t i=0,at=0;i<game.party.size()&&at<rows.size();++i)if(game.party[i]>=0&&i<worths.size())rows[at++]=game.characters.at(std::size_t(game.party[i])).row;
    mind_=doors_.minds->beside(battle_,rows);
    if(benched_)return;
    gathers(group);arrives();stands(game,worths);
    for(int i=0;i<60;++i)scripts();         // the opening: the scripts set themselves up
    arrived();
    if(state_==3)opens();
}
int Fight::byte(){
    if(benched_){if(fed_.empty()){++missed_;return 0;}const int b=fed_.front();fed_.pop_front();return b;}
    seed_=seed_*1664525u+1013904223u;
    return int(seed_>>24);
}

// ---- who stands there
void Fight::gathers(int group){
    if(meeting_.groups.empty())throw std::runtime_error("Nobody waits in battle "+std::to_string(battle_)+".");
    if(group<0){ // 800C9600: the first whose weight, added up, passes the throw
        const int v=byte()*100>>8;
        int sum=meeting_.groups[0].weight;group=0;
        while(sum<=v&&std::size_t(group)+1<meeting_.groups.size())sum+=meeting_.groups[std::size_t(++group)].weight;
    }
    group_=std::min(group,int(meeting_.groups.size())-1);
}
void Fight::monsters(){
    const Group& g=meeting_.groups[std::size_t(group_)];
    for(int i=0;i<g.many;++i){
        const auto at=std::size_t(partySize+i);
        const int row=meeting_.kinds[std::size_t(g.places[std::size_t(i)].kind)];
        const Beast& b=book_.beasts[std::size_t(row)];
        auto& u=f[at];
        beast_[at]=&b;spots_[at]=g.places[std::size_t(i)];
        u.here=true;u.aimable=(spots_[at].marks&1)!=0;u.who=row;u.number=i;u.row=u.firstRow=2;
        u.never=b.never;u.always=b.always;u.now=b.atFirst;
        u.hp=u.hpMost=b.hp;u.mp=u.mpMost=b.mp;u.hpMost=std::max(1,u.hpMost);
        u.speed=b.speed;u.strength=b.strength;u.magic=b.magic;u.spirit=std::max(1,b.spirit);u.guard=b.defence;u.evade=b.evade;u.magicGuard=b.magicDefence;u.magicEvade=b.magicEvade;
        u.none=b.cancels;u.absorbs=b.absorbs;u.half=b.half;u.weak=b.weak;u.level=std::max(1,b.level);u.family=b.family;u.items=b.stolen;u.blue=b.blueMagic;
        u.tempo=combo;
        beaten_.push_back(b.gil);
    }
}
void Fight::gauges(std::uint32_t of){ // where they stand at first (800BB4A0, 800BB974)
    std::vector<bool> there;
    for(int i=0;i<placesAll;++i)there.push_back((of>>i&1)!=0);
    const auto begin=doors_.time->begin(int(marks&3),there,[&]{return two();});
    for(std::size_t i=0;i<there.size();++i)if(there[i]){auto& u=f[i];const int full=doors_.time->full({u.speed,u.ours,u.now});u.gauge=begin[i]<0?full-1:begin[i]%full;}
}
void Fight::arrives(){
    monsters();
    int kind=2; // 800C1184: 0 from behind, 1 the party strikes first, 2 neither
    if(marks>>2&1)kind=marks>>3&1?0:2;
    else{
        if(byte()<(alert_?0:marks>>3&1?255:24))kind=0;
        else if(byte()<(initiative_?85:16))kind=1;
    }
    marks=(marks&~3u)|std::uint32_t(kind);
    std::uint32_t all=0;
    for(int i=partySize;i<placesAll;++i){
        auto& u=f[std::size_t(i)];
        if(!u.here)continue;
        all|=bit(i);
        if(kind==1)u.turned=0x800;
    }
    gauges(all);
}
void Fight::stands(const Game& game,const std::vector<Worth>& worths){
    const int kind=int(marks&3);
    int at=0;
    for(std::size_t i=0;i<game.party.size()&&at<partySize;++i){
        if(game.party[i]<0||i>=worths.size())continue;
        const auto p=std::size_t(at);
        const Character& c=game.characters.at(std::size_t(game.party[i]));
        const Worth& w=worths[i];
        auto& u=f[p];
        seat_[p]=int(i);worths_[p]=w;
        u.here=u.aimable=u.ours=true;u.who=u.number=c.row;u.level=c.level;u.tempo=combo;
        const auto worth=[&](std::size_t v){return w.values.at(v);};
        const auto& v=book_.value;
        u.speed=worth(v.speed);u.strength=worth(v.strength);u.magic=worth(v.magic);u.spirit=std::max(1,worth(v.spirit));
        u.guard=worth(v.defence);u.evade=worth(v.evade);u.magicGuard=worth(v.magicDefence);u.magicEvade=worth(v.magicEvade);
        u.hpMost=std::max(1,worth(v.hp));u.mpMost=worth(v.mp);u.hp=std::min(c.hp,u.hpMost);u.mp=std::min(c.mp,u.mpMost);
        u.none=int(w.nothingFrom&0xFF);u.absorbs=int(w.healedBy&0xFF);u.half=int(w.halves&0xFF);u.weak=int(w.weakTo&0xFF);u.stronger=int(w.strengthens&0xFF);
        for(const int n:w.abilities.support)if(n>=192&&n<256)u.support[std::size_t((n-192)>>5)]|=1u<<((n-192)&31);
        if(!c.worn.empty()&&c.worn[0]>=0){u.wand=c.worn[0];if(std::size_t(c.worn[0])<book_.weapons.size())u.weapon=book_.weapons[std::size_t(c.worn[0])];}
        u.person=std::size_t(c.row)<book_.kindOf.size()?book_.kindOf[std::size_t(c.row)]:0;
        u.trance=std::clamp(c.limits.gauge,0,255);
        u.body=figure(c.row,std::size_t(u.wand)<book_.looks.size()?book_.looks[std::size_t(u.wand)]:0,shared_[0]|shared_[1]<<8);
        u.firstRow=c.back?0:1;u.row=kind==0?u.firstRow^1:u.firstRow;u.turned=kind==0?0:0x800; // from behind: they stand the other way round
        gauges(bit(at));
        // 800BB4A0: what is left of the last battle, then what support abilities bring for good (800B0A6C)
        if(u.hp*6<u.hpMost)u.now|=few;
        give(at,std::uint32_t(c.mood)&kept&~petrified);
        if(std::uint32_t(c.mood)&petrified)add(at,petrified);
        const auto has=[&](int n){return u.can(n);};
        if(has(0))u.always|=reflect;
        if(has(1))u.always|=floats;
        if(has(2)){u.always|=haste;u.never|=slow;u.tempo=u.tempo*3/2;}
        if(has(3)){u.always|=regen;u.ticks[2]=every(2,u.spirit);}
        if(has(4))u.now|=autoLife;
        if(has(ability::bodyTemperature))u.never|=heat|freeze;
        if(has(ability::insomniac))u.never|=asleep;
        if(has(ability::antibody))u.never|=venom|poison;
        if(has(ability::brightEyes))u.never|=darkness;
        if(has(ability::loudmouth))u.never|=silence;
        if(has(ability::jelly))u.never|=petrified|petrifying;
        if(has(ability::locomotion))u.never|=stopped;
        if(has(ability::clearHeaded))u.never|=confused;
        if(!u.hp){u.now|=dead;u.falling=u.gone=true;u.goes=false;u.gauge=0;if(u.now&autoLife){put(at,wakes,command::rises,0,bit(at));remove(at,autoLife);}}
        ++at;
    }
    if(kind<2)for(auto& u:f)if(u.here&&u.ours==(kind==0))u.gauge=0; // who is taken by surprise begins with nothing
}
void Fight::arrived(){if(state_==2)state_=marks>>2&1?1:3;} // 800C3DBC: the look around is over; a battle of the story lets its script speak first
void Fight::opens(){
    state_=4;runs_=true;since_=0;
    if((marks&3)==0)message(2);else if((marks&3)==1)message(1);
}

// ---- the clock
void Fight::tick(bool away){
    if(end_!=End::no)return;
    pictures(away);
    if(!(clock_&3))round();
}
void Fight::pictures(bool away){ // 800E9A74 with 800EAAFC, 800EB81C, 800EB924
    ++clock_;
    joins();
    if(state_==4&&runs_){
        surprised=away;
        if(away){
            if(!canFlee()){if(!saidStuck_&&!(marks&mayFlee)){message(4);saidStuck_=true;}}
            else if(held_<61)++held_;
            else{held_=0;tryToFlee();}
        }else saidStuck_=false;
    }
    if(state_==4)bars();
    refresh();
}
void Fight::joins(){
    for(int i=0;i<placesAll;++i){
        auto& u=f[std::size_t(i)];
        if(!u.here||u.join<2)continue;
        const bool in=u.join==3;
        u.join=in?1:0;u.aimable=in;
        if(!in)u.goes=false;else if(!(u.now&status::stands))u.goes=true;
        if(in&&u.hidden&&u.ours)u.hidden=false;
    }
}
void Fight::bars(){
    const int kind=int(marks&3);
    const bool early=since_++<300;            // 800EB238: for five seconds the time of those who were surprised stands
    if(!runs_)return;
    for(int i=0;i<placesAll;++i){
        auto& u=f[std::size_t(i)];
        if(!u.here||u.waiting||u.ready||!u.hp||!u.goes||(early&&kind<2&&u.ours==(kind==0)))continue;
        const Runner runner{u.speed,u.ours,u.now};
        const int full=doors_.time->full(runner);
        if(boosts_.fullGauge&&u.ours)u.gauge=full;
        else u.gauge+=doors_.time->gain(u.tempo,1,runner);
        if(u.gauge<full)continue;
        u.gauge=full;
        if(u.has(waits))continue;
        if(!u.ours)u.waiting=mind_&&mind_->turn(i);
        else if(u.has(confused|berserk)){u.waiting=true;byItself(i);}
        else{u.ready=true;ready_.push_back(i);}
    }
}
void Fight::byItself(int place){ // 800B3B5C
    auto& u=f[std::size_t(place)];
    const bool us=u.now&confused?(byte()&1)!=0:false;
    if(!(u.now&(confused|berserk)))return;
    put(place,own,command::attack,0xB0,oneOf(us));
}
void Fight::refresh(){ // 800EB7B0
    ready_.erase(std::remove_if(ready_.begin(),ready_.end(),[&](int i){
        auto& u=f[std::size_t(i)];
        const bool can=runs_&&u.here&&u.hp&&!u.has(0x42021D03)&&u.ready;
        if(!can)u.ready=false;
        return !can;
    }),ready_.end());
}
void Fight::round(){ // 800AF2E0, then the scripts
    if(state_==3)opens();
    else if(state_==4||state_==5)for(int i=0;i<placesAll;++i)if(f[std::size_t(i)].here){if(state_==4){clamp(i);wear(i);}else ending(i);}
    scripts();
}
void Fight::ending(int place){ // of 800AF800
    auto& u=f[std::size_t(place)];
    if(step_==0||step_==2)clamp(place);
    if(step_!=2)return;
    if(u.ours)lift(place,0x2009400);
    if(u.now&dead&&!u.falling&&!pending(place,lies))put(place,lies,command::falls,0,bit(place));
}
void Fight::clamp(int place){ // 800BD93C
    auto& u=f[std::size_t(place)];
    if(u.hpMost<u.hp*6){remove(place,few);u.hp=std::min(u.hp,u.hpMost);}
    else if(!u.hp){if(!u.falling)add(place,dead);return;}
    else if(!(u.now&few))add(place,few);
    u.mp=std::min(u.mp,u.mpMost);
}
void Fight::wear(int place){ // 800BFAF4
    auto& u=f[std::size_t(place)];
    if(u.now&(dead|petrified))return;
    if(!(u.now&status::stands))u.goes=true;
    if(!runs_)return;
    if(!u.goes){
        if(u.now&jumping&&!inAir_){
            u.last[14]=u.last[14]-u.tempo&0xFFFF;
            if(u.last[14]&0x8000){
                const auto& w=waits_[std::size_t(place)][second];
                if(w.command==command::jump)answersWith(place,command::back,0xB9,w.at);else answersWith(place,command::up,0xBA,w.at);
            }
        }
        return;
    }
    const auto was=before();
    bool worked=false;
    for(std::size_t i=0;i<wearing.size();++i){
        if(!(i==2?u.has(regen):(u.now&wearing[i])!=0))continue;
        if(std::int16_t(std::uint16_t(u.ticks[i]))<1){
            u.ticks[i]=every(int(i),u.spirit);
            const int hp=u.hp,mp=u.mp;
            if(i<2)bite(place);else heals(place);
            if(i==0)dry(place);
            worked=true;
            if(hp!=u.hp){Happening h;h.kind=u.hp<hp?Happening::Kind::hurts:Happening::Kind::heals;h.whom=place;h.number=std::abs(hp-u.hp);tell(h);}
            if(mp!=u.mp){Happening h;h.kind=Happening::Kind::hurts;h.whom=place;h.number=mp-u.mp;h.magic=true;tell(h);}
        }else u.ticks[i]=u.ticks[i]-u.tempo&0xFFFF;
    }
    if(u.now&trance&&eidolonWaits_&&!eidolonComes_&&u.ours&&u.number==2){ // the summoner is in Trance: the eidolon comes once more
        if(eidolonIn_<1){put(place,second,command::again,eidolon_,side(false,true));eidolonComes_=true;}
        else eidolonIn_-=u.tempo;
    }
    for(int i=0;i<16;++i){ // 800C0DAC
        const auto s=0x10000u<<i;
        if(!(u.now&s&0xEFFF0000))continue;
        u.last[std::size_t(i)]=u.last[std::size_t(i)]-u.tempo&0xFFFF;
        if(!(u.last[std::size_t(i)]&0x8000))continue;
        worked=true;
        if(s==petrifying){if(pending(place,lies))continue;if(add(place,petrified)!=2){remove(place,petrifying);u.shown|=0x20;}}
        else if(s==doom)add(place,dead);
        else remove(place,s);
    }
    if(worked)for(int i=0;i<placesAll;++i)if(f[std::size_t(i)].here&&(f[std::size_t(i)].now&~few)!=(was.now[std::size_t(i)]&~few)){Happening h;h.kind=Happening::Kind::statuses;h.whom=i;h.number=f[std::size_t(i)].now;tell(h);}
}

// ---- the orders
void Fight::put(int place,int which,int number,int what,std::uint32_t at,bool spread){ // 800B1250
    const Key key{place,which};
    if(place<placesAll&&number==command::steal&&f[std::size_t(place)].can(ability::mug))what=0xB5;
    if(number==command::flee&&fleeing_){flight_.number=what;return;}
    if(number==command::back||number==command::up)inAir_=true;
    if(number==command::flee)fleeing_=true;
    Wait w;
    w.command=number;w.number=what;w.at=at;w.spread=spread;
    w.deed.row=rowOf(number,what);
    if(number<0x31)remove(place,defending);else w.first=true;
    slot(key)=w;
    enqueue(key);
}
void Fight::enqueue(const Key& key){ // 800B3090
    drop(queue_,key); // the program would tie its list into a knot
    const Wait& w=slot(key);
    auto at=queue_.begin();
    for(;at!=queue_.end();++at){
        const Wait& next=slot(*at);
        if(!w.first)continue;
        if(w.command==command::last||w.command>=command::falls){if(next.command<command::falls&&next.command!=command::last)break;}
        else if(w.command==command::transforms){if(next.command<command::transforms&&next.command!=command::last)break;}
        else if(!next.first)break;
    }
    queue_.insert(at,key);
}
void Fight::answersWith(int place,int number,int what,std::uint32_t at){if(!(f[std::size_t(place)].now&0x2021003)&&state_==4)put(place,answers,number,what,at);}
bool Fight::pending(int place,int which) const {const Key key{place,which};return (now_&&*now_==key)||std::find(queue_.begin(),queue_.end(),key)!=queue_.end();}
bool Fight::wants(int place,int number) const {
    if(now_&&slot(*now_).command==number)return true;
    for(const auto& k:queue_)if(k.first==place&&slot(k).command==number)return true;
    return false;
}
void Fight::forget(const Key& key){ // it leaves the row; what it was to use lies free again
    const Wait& w=slot(key);
    if((w.command==command::item||w.command==command::thrown||w.command==command::potion)&&kept_[std::size_t(w.number&255)]>0)--kept_[std::size_t(w.number&255)];
    if(w.command==command::flee)fleeing_=false;
    drop(queue_,key);
}
bool Fight::dropOrders(int place){
    bool given=false;
    for(const auto& k:std::vector<Key>(queue_))if(k.first==place&&slot(k).command<command::last){if(slot(k).command<0x30)given=true;forget(k);}
    return given;
}
void Fight::unqueue(int place,int number){for(const auto& k:queue_)if(k.first==place&&slot(k).command==number){forget(k);return;}}
void Fight::dropAll(int below,bool keepsAnswers){
    for(const auto& k:std::vector<Key>(queue_)){
        const Wait& w=slot(k);
        if(w.command>=below||(keepsAnswers&&w.command==command::last))continue;
        if(w.command<0x30&&k.first<placesAll&&!(f[std::size_t(k.first)].now&dead))f[std::size_t(k.first)].waiting=false;
        forget(k);
    }
}
std::uint32_t Fight::side(bool ours,bool aimableOnly,std::uint32_t with) const {
    std::uint32_t out=0;
    for(int i=0;i<placesAll;++i){const auto& u=f[std::size_t(i)];if(u.here&&u.ours==ours&&(!aimableOnly||u.aimable)&&(!with||u.has(with)))out|=bit(i);}
    return out;
}
std::uint32_t Fight::oneOf(bool ours){
    std::array<int,placesAll> list{};int n=0;
    for(int i=0;i<placesAll;++i){const auto& u=f[std::size_t(i)];if(u.here&&u.ours==ours&&u.aimable&&!(u.now&dead))list[std::size_t(n++)]=i;}
    return n?bit(list[std::size_t(byte()%n)]):0;
}
int Fight::coverer(int whom) const {
    const auto& on=f[std::size_t(whom)];
    if(on.now&(dead|petrified))return nobody;
    int best=nobody;
    const auto look=[&](int ability){for(int i=0;i<partySize;++i){const auto& u=f[std::size_t(i)];if(u.here&&i!=whom&&u.can(ability)&&!(u.now&0x43001103)&&(best==nobody||f[std::size_t(best)].hp<u.hp))best=i;}};
    if(on.person&2&&on.hp<on.hpMost>>1)look(ability::protectGirls);
    if(best==nobody&&on.now&few)look(ability::cover);
    return best;
}
bool Fight::canFlee() const {
    if(!(marks&mayFlee))return false;
    for(int i=0;i<partySize;++i)if(f[std::size_t(i)].here&&!(f[std::size_t(i)].now&0x42021143))return true;
    return false;
}
void Fight::tryToFlee(){
    int us=0,them=0,ourLevels=0,theirLevels=0;
    for(const auto& u:f)if(u.here){if(u.ours){++us;ourLevels+=u.level;}else{++them;theirLevels+=u.level;}}
    us=std::max(1,us);them=std::max(1,them);ourLevels=std::max(1,ourLevels);theirLevels=std::max(1,theirLevels);
    const int chances=200/std::max(1,theirLevels/them)*(ourLevels/us)/16;
    if(percent()<chances&&(!now_||now_->first<partySize))put(around,0,command::flee,1,partySide,true);
}

// ---- statuses, as they change the course
void Fight::came(int whom,std::uint32_t s){
    auto& u=f[std::size_t(whom)];
    if(s&(venom|dead|confused|berserk|asleep)&&dropOrders(whom)){u.gauge=0;u.goes=false;if(s!=dead)u.waiting=false;}
    switch(s){
    case petrified:
        if(pending(whom,lies))break;
        if(state_<3)u.now|=petrified;
        else put(whom,lies,command::petrifies,0,bit(whom));
        break;
    case venom:if(state_>2)sideOut(whom);break;
    case dead:
        u.gauge=0;
        if(!pending(whom,lies)){
            put(whom,lies,command::falls,0,bit(whom));
            if(!u.ours){ // 800C1704: it was the last that stood
                bool any=false;
                for(int i=partySize;i<placesAll;++i)any|=f[std::size_t(i)].here&&!(f[std::size_t(i)].now&dead);
                if(!any)stopsMenus();
            }
        }
        break;
    case stopped:if(state_>2)sideOut(whom);break;
    case trance:put(whom,changes,command::transforms,0,bit(whom));break;
    default:break;
    }
    if(u.now&status::stands)u.goes=false;
}
void Fight::went(int whom,std::uint32_t s){
    auto& u=f[std::size_t(whom)];
    switch(s){
    case dead:{
        const bool acting=now_&&now_->first==whom&&slot(*now_).command<0x31;
        u.falling=u.gone=false;
        if(!acting)u.waiting=false;
        unqueue(whom,command::falls);
        {Happening h;h.kind=Happening::Kind::rises;h.whom=whom;tell(h);}
        break;
    }
    case confused:case berserk:if(dropOrders(whom)){u.gauge=0;u.waiting=false;u.goes=false;}break;
    case jumping:
        u.join=3;u.gauge=0;u.waiting=false;u.goes=true;
        waits_[std::size_t(whom)][second].command=0;waits_[std::size_t(whom)][second].at=0;
        break;
    case trance:
        if(u.ours&&u.number==2){unqueue(whom,command::again);eidolonIn_=0;eidolon_=0;eidolonWaits_=eidolonComes_=false;}
        put(whom,changes,command::transforms,0,bit(whom));
        break;
    case petrifying:unqueue(whom,command::petrifies);break;
    default:break;
    }
}

// ---- how it ends
void Fight::stopsMenus(){runs_=false;for(const int i:ready_)f[std::size_t(i)].ready=false;ready_.clear();dropAll(command::phoenix,true);surprised=false;}
void Fight::sideOut(int place){ // 800C0EC8
    const bool ours=f[std::size_t(place)].ours;
    for(const auto& u:f)if(u.here&&u.ours==ours){if(!(u.now&out))return;if(u.now&dead&&!u.gone)return;}
    if(!ours){
        bool any=false;
        for(int i=0;i<partySize&&!any;++i){const auto& u=f[std::size_t(i)];any=u.here&&(!(u.now&out)||((!u.hp||u.now&dead)&&u.now&autoLife)||wants(i,command::rises));}
        if(!any)return;
        if(step_!=1)step_=0;
    }else{
        for(int i=0;i<partySize;++i){ // Eiko's Phoenix comes by itself, the likelier the more pinions there are
            const auto& u=f[std::size_t(i)];
            if(!u.here||u.number!=6)continue;
            if(u.now&0x1043)break;
            if(wants(i,command::phoenix))return;
            if(byte()<owned(phoenixPinion)){runs_=true;put(i,own,command::phoenix,0x49,side(true,false),true);return;}
        }
        step_=1;message(5);
    }
    runs_=false;for(const int i:ready_)f[std::size_t(i)].ready=false;ready_.clear();
    state_=5;
    dropAll(command::transforms,false);
    eidolonIn_=0;eidolon_=0;eidolonWaits_=eidolonComes_=false;
}
void Fight::concludes(){ // 800AF800
    if(step_==2){ // the script takes over
        state_=1;step_=0;
        dropAll(command::transforms,false);queue_.clear();now_.reset();flight_={};
        fleeing_=inAir_=eidolonWaits_=eidolonComes_=false;
        for(std::size_t i=0;i<f.size();++i)if(f[i].here){f[i].waiting=f[i].ready=false;waits_[i].fill({});if(!f[i].ours)f[i].turned=0;}
        ready_.clear();
        return;
    }
    if(step_==0||step_==4){
        result_=1;state_=6;
        if(marks&noPose)for(int i=0;i<partySize;++i)if(f[std::size_t(i)].here){lift(i,0xBFFFBC00);if(!(f[std::size_t(i)].now&0x1103)&&!f[std::size_t(i)].hp)f[std::size_t(i)].now|=dead;}
        end_=End::won;
    }else if(step_==1){result_=3;state_=7;end_=End::lost;}
    else{result_=4;state_=8;end_=End::escaped;}
    Happening h;h.kind=Happening::Kind::ends;tell(h);
}
}
