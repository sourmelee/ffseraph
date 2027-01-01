// How an order is carried out: the program's 800B1764 with its three steps
// (it is checked, it is shown and strikes, it is over).
#include "fight.h"
#include <algorithm>

namespace seraph::neutral::ff9 {
using namespace status;
namespace {
constexpr int summon=4; // bits of `use`
}

// ---- which row of the tables an order goes by
const Action& Fight::rowOf(int number,int what) const { // 800B1250, 800B1520
    static const Action none;
    switch(number){
    case command::item:case command::potion:case command::falls:case command::rises:case command::petrifies:return book_.actions[0];
    case command::thrown:return book_.actions[190];
    case command::flee:return book_.actions[180];
    case command::theirs:case command::answer:case command::last:case command::returned:
        return std::size_t(what)<meeting_.attacks?book_.attacks[meeting_.firstAttack+std::size_t(what)]:none;
    default:return std::size_t(what)<book_.actions.size()?book_.actions[std::size_t(what)]:none;
    }
}
std::string Fight::nameOf(int number,int what) const {
    const auto known=[](const std::string& s){return s=="None"?std::string{}:s;};
    switch(number){
    case command::attack:case command::counter:case command::charge:return {};
    case command::item:case command::potion:case command::thrown:return std::size_t(what)<book_.things.size()?book_.things[std::size_t(what)]:std::string{};
    case command::theirs:case command::answer:case command::last:case command::returned:return known(rowOf(number,what).name);
    case command::transforms:case command::falls:case command::rises:case command::petrifies:case command::flee:return {};
    case command::back:case command::up:case command::jump:case command::jumpAlone:return book_.commands[std::size_t(command::jump)].name;
    default:return known(rowOf(number,what).name);
    }
}
int Fight::costOf(int place,const Action& row) const { // 800B4390, 800B9550
    if(boosts_.freeMagic&&place>=0&&place<partySize)return 0;
    int n=row.mp;
    if(book_.dearEidolons&&row.use&summon)n<<=2;
    return f[std::size_t(place)].can(ability::halfMp)?n/2:n;
}
void Fight::useUp(int item){
    if(item<0||item>=Book::nothing)return;
    const auto i=std::size_t(item);
    if(stock[i]>0){--stock[i];++spent_[i];}
    if(kept_[i]>0)--kept_[i];
}

// ---- before: can it be done, at whom, at what cost
bool Fight::prepares(Wait& w,int place){ // 800B1B48; false: nothing comes of it, or it is done with that
    const auto refuse=[&](int why){message(why);return false;};
    if(w.command==command::flee){ // the whole party runs
        if(state_!=4)return true;
        bool any=false;
        for(int i=0;i<partySize;++i){const auto& u=f[std::size_t(i)];any|=u.here&&!(u.now&0x42021143)&&u.hp;}
        if(!any){fleeing_=false;return false;}
        state_=5;step_=3;paidFlight_=w.number==0;runs_=false;ready_.clear();
        for(auto& u:f)u.ready=false;
        dropAll(command::transforms,false);
        return false;
    }
    auto& u=f[std::size_t(place)];
    if(w.command<command::phoenix-3)u.turned=u.ours?0x800:0;
    if(u.now&silence&&w.deed.row.how&2)return refuse(0x15);
    const auto reaches=[&]{return !((marks>>8&1)&&u.weapon.marks&1);}; // a short weapon where they stand far away
    switch(w.command){
    case command::attack:return reaches()||w.at<0x10||refuse(0x17);
    case command::jump:case command::jumpAlone:{
        add(place,jumping);
        auto& landing=waits_[std::size_t(place)][second];
        landing=Wait{};landing.command=w.command;landing.at=w.command==command::jump?w.at:side(false,true);
        w.at=bit(place);
        return true;
    }
    case command::up:waits_[std::size_t(place)][second].at=side(false,true);return true;
    case command::item:case command::thrown:case command::potion:
        if(owned(w.number)<=0)return refuse(0x18);
        if(w.command==command::potion)message(9);
        return true;
    case command::summon:case command::eidolon:case 0x14: // 800B989C: the long show, or a short one that does less
        if(!u.can(ability::boost)&&byte()<(w.deed.row.mp*2<u.mp?0xE6:0xAA))w.deed.shortened=true;
        return true;
    case command::black:case command::twoBlack:if(w.number==0x2E&&(u.level>>1)+u.spirit<percent())w.deed.failed=true;return true; // 800B95BC
    case command::blue:
        if(w.number==0x52){const bool us=(byte()&1)!=0;w.at=oneOf(us);}
        else if(w.number==0x5D&&owned(w.deed.row.power)<standing(true))return refuse(0x18);
        return true;
    case command::flair:case command::elan:
        if(w.number==0x7E||w.number==0x86){
            const long long n=static_cast<long long>(w.deed.row.power)*u.level;
            if(gil<n)return refuse(0x14);
            gil-=n;
        }else if(w.number==0x81||w.number==0x89)w.deed.row.element=1<<(byte()&7);
        return true;
    case command::swordMagic:{ // 800B96AC: the mage beside the knight must be able to
        bool can=costOf(place,w.deed.row)<=u.mp;
        if(can){can=false;for(int i=0;i<partySize;++i){const auto& v=f[std::size_t(i)];if(v.here&&v.number==1){can=!(v.now&0x13021D0B)&&!(u.now&0x13021D0B);break;}}}
        return can||refuse(0xF);
    }
    case command::counter:case command::charge:{
        if(w.command==command::counter){
            const int on=firstOf(w.at|0x100u);
            if(on>=placesAll||!f[std::size_t(on)].here||!f[std::size_t(on)].aimable||f[std::size_t(on)].now&dead)return false;
        }
        if(!reaches())return refuse(0x17);
        if(w.command==command::counter)message(7);
        return true;
    }
    case command::returned:{
        const int on=firstOf(w.at|0x100u);
        if(on>=placesAll||!f[std::size_t(on)].here||!f[std::size_t(on)].aimable||f[std::size_t(on)].now&dead)return false;
        message(8);
        return true;
    }
    case command::again:
        if(w.number!=eidolon_){w.number=eidolon_;w.deed.row=rowOf(w.command,w.number);}
        return true;
    case command::transforms:if(u.now&trance)message(6);return true;
    case command::falls: // 800C15DC
        if(u.falling)return false;
        u.falling=true;
        {
            bool any=false;
            for(const auto& v:f)any|=v.here&&v.ours==u.ours&&!(v.now&out)&&!((!v.hp||v.now&dead)&&v.now&autoLife);
            if(!any&&!(u.ours&&std::any_of(f.begin(),f.begin()+partySize,[](const Fighter& v){return v.here&&v.number==6;})&&[&]{for(int i=0;i<partySize;++i)if(wants(i,command::phoenix))return true;return false;}()))stopsMenus();
        }
        return false;
    case command::rises:u.hp=1;remove(place,dead);return false;
    case command::petrifies: // 800C0A70
        if(dropOrders(place)){u.gauge=0;u.waiting=false;}
        u.now|=petrified;u.goes=false;
        sideOut(place);
        remove(place,petrifying);
        {Happening h;h.kind=Happening::Kind::statuses;h.whom=place;h.number=u.now;tell(h);}
        return false;
    default:return true;
    }
}
bool Fight::finds(Wait& w){ // 800B23B4: those it was aimed at who are still there; else somebody of the same side
    if(!w.at)return false;
    if(w.command==command::transforms)return true;
    const bool fallen=w.command==command::item||w.command==command::potion?(book_.effects[std::size_t(w.number-Book::firstThing)].aim>>29&1)!=0:w.deed.row.fallenToo();
    std::uint32_t there=0;
    for(int i=0;i<placesAll;++i){const auto& u=f[std::size_t(i)];if(u.here&&u.aimable&&w.at>>i&1&&((fallen&&u.ours)||!(u.now&dead)))there|=bit(i);}
    if(there){w.at=there;return true;}
    if(w.spread||fallen)return false;
    w.at=oneOf((w.at&0xF)!=0);
    return w.at!=0;
}
bool Fight::pays(const Wait& w,int place){
    if(w.command==command::returned)return true;
    auto& u=f[std::size_t(place)];
    const int n=costOf(place,w.deed.row);
    if(u.mp<n){message(0x16);return false;}
    u.mp-=n;
    return true;
}
void Fight::reflected(Wait& w,int place){ // 800B3188
    if(w.command==command::item||w.command==command::thrown||w.command==command::potion||!(w.deed.row.how&1)||f[std::size_t(place)].can(ability::noReflect))return;
    std::array<int,placesAll> others{};int n=0,many=0;
    std::uint32_t mirrors=0;
    const bool us=w.at<0x10;
    for(int i=0;i<placesAll;++i){
        const auto& u=f[std::size_t(i)];
        if(!u.here)continue;
        if(!(w.at>>i&1)){if(!(u.now&dead)&&u.ours!=us&&u.aimable)others[std::size_t(n++)]=i;}
        else if(!(u.now&petrified)&&u.has(reflect)){++many;mirrors|=bit(i);}
    }
    if(!many||!n)return;
    back_.fill(nobody);
    for(int i=0;i<4&&i<many;++i)back_[std::size_t(i)]=others[std::size_t(byte()%n)];
    if(mirrors==w.at)throwsBack(w);
    else{w.deed.thrown=2;w.at&=~mirrors;}
}
void Fight::throwsBack(Wait& w){w.at=0;for(const int i:back_)if(i!=nobody)w.at|=bit(i);w.deed.thrown=1;}

// ---- begun, struck, over
Fight::Begun Fight::begins(){
    if(now_)return Begun::nothing;
    const auto can=[&](const Key& k){
        if(k.first>=placesAll)return true;
        const int c=slot(k).command;const auto now=f[std::size_t(k.first)].now;
        return (c>command::transforms||c==command::phoenix||!(now&dumb))&&!(c==command::again&&now&dead);
    };
    const auto next=std::find_if(queue_.begin(),queue_.end(),can);
    if(next==queue_.end())return Begun::nothing;
    const Key key=*next;
    Wait& w=slot(key);
    if(!runs_&&w.command<0x30)return Begun::nothing;
    if(w.command<command::flee-1&&key.first<placesAll&&f[std::size_t(key.first)].now&heat){add(key.first,dead);return Begun::done;} // whoever burns must not move
    queue_.erase(next);
    now_=key;
    if(!(prepares(w,key.first)&&finds(w)&&pays(w,key.first))){
        if(w.command==command::item||w.command==command::thrown||w.command==command::potion)if(kept_[std::size_t(w.number&255)]>0)--kept_[std::size_t(w.number&255)];
        return Begun::done;
    }
    w.deed.command=w.command;w.deed.number=w.number;w.deed.spread=w.spread;
    if(w.command!=command::transforms){Happening h;h.kind=Happening::Kind::acts;h.who=key.first;h.command=w.command;h.what=w.number;h.at=w.at;h.text=nameOf(w.command,w.number);tell(h);}
    return Begun::shows;
}
void Fight::covers(){ // of 800C28F4
    if(!now_)return;
    Wait& w=slot(*now_);
    if(w.command!=command::theirs||w.at>=0x10||!(w.deed.row.how&8)||w.spread)return;
    const int who=coverer(firstOf(w.at));
    if(who==nobody)return;
    f[std::size_t(who)].turned=0x800;w.at=bit(who);w.covered=true;
    words("Cover!");
}
void Fight::mirrors(){ // of 800C2598
    if(!now_)return;
    Wait& w=slot(*now_);
    if(now_->first<placesAll)f[std::size_t(now_->first)].shown=0;
    if(w.deed.thrown==2)throwsBack(w);
    else if(!w.deed.thrown)reflected(w,now_->first);
}
void Fight::strike(int whom){ // 800B2804
    Wait& w=slot(*now_);
    const int place=now_->first;
    auto& on=f[std::size_t(whom)];
    w.deed.at=w.at;
    w.deed.reflections=1;
    if(w.deed.thrown==1)w.deed.reflections=int(std::count(back_.begin(),back_.end(),whom));
    int rule=w.deed.row.rule;
    switch(w.command){
    case command::attack:case command::counter:case command::charge:rule=f[std::size_t(place)].weapon.rule;break;
    case command::jump:case command::jumpAlone:
        f[std::size_t(place)].join=2;f[std::size_t(place)].hidden=true;
        {Happening h;h.kind=Happening::Kind::leaves;h.whom=place;tell(h);}
        return;
    case command::item:case command::potion:useUp(w.number);rule=book_.effects[std::size_t(w.number-Book::firstThing)].rule;break;
    case command::thrown:useUp(w.number);break;
    case command::phoenix:{
        const auto all=side(false,false),beaten=side(false,true,out);
        if((!all||all==beaten)&&state_!=5){runs_=false;state_=5;step_=0;dropAll(command::transforms,false);}
        break;
    }
    default:break;
    }
    const auto was=before();
    on.shown=0;
    striking_=true;
    does(rule,place,whom,w.deed);
    striking_=false;
    shown(place,was);
}
void Fight::finishes(){ // 800B2988
    if(!now_)return;
    const Key key=*now_;
    Wait& w=slot(key);
    if(key.first>=placesAll){now_.reset();w=Wait{};return;}
    const int place=key.first;
    auto& u=f[std::size_t(place)];
    const auto stillWaits=[&](int which){return std::find(queue_.begin(),queue_.end(),Key{place,which})!=queue_.end();};
    if(w.command<0x30){
        if((key.second==own&&w.command!=command::jump&&w.command!=command::jumpAlone)||(w.command==command::twoWhite&&u.number==6&&key.second==second&&!stillWaits(own))){u.gauge=0;u.waiting=false;}
        else if(w.command==command::back){remove(place,jumping);inAir_=false;}
        else if(w.command==command::up){add(place,jumping);u.join=2;u.hidden=true;inAir_=false;Happening h;h.kind=Happening::Kind::leaves;h.whom=place;tell(h);}
        if(u.now&trance&&w.command!=command::jump&&w.command!=command::jumpAlone&&doors_.trance){
            const int n=doors_.trance->costs(u.level,u.spirit,w.command==command::twoWhite||w.command==command::twoBlack);
            if(n<u.trance)u.trance-=n;else remove(place,trance);
            if(w.command==command::eidolon&&eidolon_){eidolonWaits_=true;eidolonIn_=(60-u.spirit)*200;}
        }
    }else if(w.command==command::again){eidolonComes_=false;eidolonIn_=(60-u.spirit)*200;}
    if(w.command==command::eidolon){ // which one comes again (800C28F4)
        constexpr std::array<std::pair<int,int>,8> which{{{0x31,0x99},{0x33,0x9A},{0x35,0x9B},{0x37,0x9C},{0x3A,0x9D},{0x3C,0x9E},{0x3E,0x9F},{0x40,0xA0}}};
        for(const auto& [a,b]:which)if(w.number==a){eidolon_=b;if(u.now&trance){eidolonWaits_=true;eidolonIn_=(60-u.spirit)*200;}}
    }
    now_.reset();
    w=Wait{};
}
void Fight::fallen(int place){ // 800BCEF0, 800BD5A0: the fall has been shown
    auto& u=f[std::size_t(place)];
    if(u.gone)return;
    u.falling=u.gone=true; // it may lie there before its turn to fall has come
    if(u.ours){
        if(u.now&autoLife){put(place,wakes,command::rises,0,bit(place));remove(place,autoLife);}
        else sideOut(place);
        return;
    }
    if(u.of(8))dragons=std::min(9999,dragons+1);
    if(result_!=4)leavings(*beast_[std::size_t(place)]);
    if(state_!=5||(step_!=2&&step_!=3))sideOut(place);
    u.here=u.aimable=false;
    Happening h;h.kind=Happening::Kind::leaves;h.whom=place;tell(h);
}
// While a deed is shown the scripts go on: some wait to see who acts, or until the show is over.
void Fight::meanwhile(bool shown,int rounds){
    showing=shown;
    for(int i=0;i<rounds;++i)scripts();
}
bool Fight::act(){
    if(end_!=End::no||state_<4)return false;
    const auto how=begins();
    if(how==Begun::nothing){
        if(state_!=5||now_)return false;
        if(step_!=3)for(const auto& u:f)if(u.here&&u.now&dead&&!u.gone)return false; // somebody still falls
        concludes();
        return end_!=End::no;
    }
    if(how==Begun::shows){
        const int c=slot(*now_).command;
        covers();
        if(const auto k=now_->first;k>=partySize&&k<placesAll&&slot(*now_).deed.row.stands>=0)f[std::size_t(k)].stance=slot(*now_).deed.row.stands!=0;
        meanwhile(true,4);
        for(int again=0;again<2;++again){
            if(c!=command::jump&&c!=command::jumpAlone&&c!=command::defend&&c!=command::change)mirrors();
            const auto at=targets();
            for(int i=0;i<placesAll;++i)if(at>>i&1&&f[std::size_t(i)].here&&now_)strike(i);
            if(!now_||slot(*now_).deed.thrown!=2)break;
        }
        meanwhile(true,4);meanwhile(false,2);
    }
    if(now_)finishes();
    for(int i=0;i<placesAll;++i)if(f[std::size_t(i)].here&&f[std::size_t(i)].falling&&!f[std::size_t(i)].gone)fallen(i);
    refresh();
    return true;
}

// ---- what a deed brings about
void Fight::told(Told what,int whom,int number){
    auto& u=f[std::size_t(whom)];
    switch(what){
    case Told::falls:if(!striking_){Happening h;h.kind=Happening::Kind::falls;h.whom=whom;tell(h);}break;
    case Told::says:message(number);break;
    case Told::used:useUp(number);break;
    case Told::gets:{stock[std::size_t(number&255)]=std::min(99,stock[std::size_t(number&255)]+1);--spent_[std::size_t(number&255)];Happening h;h.kind=Happening::Kind::takes;h.what=number;h.who=now_?now_->first:-1;tell(h);break;}
    case Told::loses:{const auto i=std::size_t(number&255);--stock[i];++spent_[i];if(kept_[i]>stock[i])kept_[i]=stock[i];Happening h;h.kind=Happening::Kind::takes;h.what=number;h.who=now_?now_->first:-1;tell(h);break;}
    case Told::eaten:
        if(number&&std::size_t(number)<book_.actions.size()&&now_&&now_->first<partySize){taught_.push_back({now_->first,number});words("Learned "+book_.actions[std::size_t(number)].name+"!");}
        break;
    case Told::tries:if(canFlee())tryToFlee();break;
    case Told::flees:if(canFlee())put(placesAll,0,command::flee,0,partySide,true);break;
    case Told::charges:{
        bool any=false;
        const auto ones=side(true,true,few);
        for(int i=0;i<partySize;++i)if(ones>>i&1&&!(f[std::size_t(i)].now&0x42021D03)){
            any=true;
            const auto at=oneOf(false);
            if(!at)break;
            answersWith(i,command::charge,0xB0,at);
        }
        if(!any)message(0x1A);
        break;
    }
    case Told::counter:answersWith(whom,command::counter,0xB0,bit(number));break;
    case Told::returns:if(now_)answersWith(whom,command::returned,slot(*now_).number,bit(number));break;
    case Told::scan:words(beast_[std::size_t(whom)]?beast_[std::size_t(whom)]->name+": level "+std::to_string(u.level)+", HP "+std::to_string(u.hp)+" of "+std::to_string(u.hpMost)+", MP "+std::to_string(u.mp)+" of "+std::to_string(u.mpMost)+".":"");break;
    case Told::detect:{
        std::string all;
        for(const int i:u.items)if(i!=Book::nothing&&std::size_t(i)<book_.things.size()){if(!all.empty())all+=", ";all+=book_.things[std::size_t(i)];}
        words(all.empty()?"Carries nothing.":"Carries "+all+".");
        break;
    }
    case Told::leaves:u.here=u.aimable=false;for(const auto& k:std::vector<Key>(queue_))if(k.first==whom)forget(k);{Happening h;h.kind=Happening::Kind::leaves;h.whom=whom;tell(h);}break;
    default:break;
    }
}
void Fight::struck(int,int on,const Deed& d,const Sheet&,bool answered){ // 800B81C4
    auto& u=f[std::size_t(on)];
    if(!u.ours||(now_&&now_->first<partySize))return;
    const bool awakeNow=!(u.now&0x42001103);
    if(!answered&&awakeNow&&d.command<0x30&&u.can(ability::autoPotion))for(const int item:{0xEC,0xED})if(owned(item)-kept_[std::size_t(item)]>0){ // 800B0D4C
        ++kept_[std::size_t(item)];answersWith(on,command::potion,item,bit(on));break;
    }
    if(awakeNow){ // 800B0E04
        if(u.can(ability::restoreHp)&&u.hp&&u.now&few)u.hp=std::min(u.hpMost,u.hp+(u.hpMost>>1));
        if(u.can(ability::absorbMp)&&d.row.mp)u.mp=std::min(u.mpMost,u.mp+d.row.mp);
    }
    if(doors_.trance&&u.number<8&&!(u.person&0x10)&&u.hp&&!(u.now&0x2005143)){
        u.trance=doors_.trance->struck(u.trance,u.spirit,u.can(ability::highTide),[&](int n){return upto(n);});
        if(u.trance>=doors_.trance->full())add(on,trance);
    }
}
void Fight::after(int by,int on,const Deed& d){ // the end of 800B7954
    const auto& u=f[std::size_t(on)];
    if(u.ours||!mind_)return;
    const int with=d.command<<8|(d.number&0xFF);
    if(f[std::size_t(by)].ours&&!(u.now&0x2001003)){
        if(u.hp){if(d.command<0x30)mind_->happens(on,1,bit(by),with);}
        else if(beast_[std::size_t(on)]->scriptEnds())mind_->happens(on,2,bit(by),with);
    }
    mind_->happens(on,0,bit(by),with);
}

// ---- what is shown
Fight::Before Fight::before() const {
    Before b;
    for(std::size_t i=0;i<f.size();++i){b.now[i]=f[i].now;b.stood[i]=f[i].here&&f[i].hp>0&&!(f[i].now&dead);}
    return b;
}
void Fight::shown(int,const Before& was){
    using Kind=Happening::Kind;
    for(int i=0;i<placesAll;++i){
        auto& u=f[std::size_t(i)];
        if(!u.here)continue;
        const auto say=[&](Kind kind,long long n,bool magic){Happening h;h.kind=kind;h.whom=i;h.number=n;h.magic=magic;h.critical=(u.shown&4)!=0&&!magic;tell(h);};
        if(u.shown&0x20)say(Kind::misses,0,false);
        if(u.shown&1)say(u.shown&2?Kind::heals:Kind::hurts,u.lostHp,false);
        if(u.shown&8)say(u.shown&0x10?Kind::heals:Kind::hurts,u.lostMp,true);
        u.shown=0;
        if(was.stood[std::size_t(i)]&&!u.hp)say(Kind::falls,0,false);
        else if((u.now&~few)!=(was.now[std::size_t(i)]&~few))say(Kind::statuses,u.now,false);
    }
}
void Fight::message(int number){
    const char* text=nullptr;
    switch(number){
    case 1:text="First strike!";break;case 2:text="Attacked from behind!";break;case 4:text="There is no escape.";break;case 5:text="Everybody has fallen ...";break;
    case 6:text="Trance!";break;case 7:text="Counter!";break;case 8:text="Return Magic!";break;case 9:text="Auto-Potion!";break;case 10:text="It did not work.";break;case 11:text="There is nothing to steal.";break;
    case 13:text="Something in the tent bites!";break;case 0xF:text="Sword magic needs its mage.";break;case 0x10:text="Still too strong to be eaten.";break;case 0x14:text="Not enough gil.";break;case 0x15:text="Silenced: no voice for that.";break;
    case 0x16:text="Not enough MP.";break;case 0x17:text="The weapon does not reach that far.";break;case 0x18:text="Not enough of it is there.";break;case 0x19:text="It breaks into pieces.";break;case 0x1D:text="That cannot be eaten.";break;
    default:return;
    }
    words(text);
}
}
