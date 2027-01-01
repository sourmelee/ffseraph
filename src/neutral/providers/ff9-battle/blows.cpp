#include "blows.h"
#include <algorithm>
#include <cstdlib>

namespace seraph::neutral::ff9 {
using namespace status;
namespace {
constexpr std::uint32_t worse=0x9B130000,better=0x24EC0000; // last longer with little, and with much spirit
constexpr int away=0x800;
int s16(long long v){return int(std::int16_t(std::uint16_t(v)));}
int half(int v){v=s16(v);return s16((v+(v<0))>>1);} // toward zero
int more(int v){return s16(s16(v)*3>>1);}           // one half more
int least(long long v,int most=9999){return int(std::min<long long>(v,most));}
// Which jewel makes an eidolon stronger, by its action.
int jewel(int action){
    switch(action){case 0x31:return 0xE9;case 0x33:return 0xEA;case 0x35:return 0xE7;case 0x3C:return 0xE2;case 0x3E:return 0xE0;case 0x40:return 0xEB;case 0x42:case 0x43:return 0xE8;default:return -1;}
}
int looksBack(const Fighter& u){return u.ours?away:0;}
}

int Blows::standing(bool ours) const {int n=0;for(const auto& u:f)if(u.here&&u.aimable&&u.ours==ours&&!(u.now&dead))++n;return n;}
int Blows::every(int which,int spirit) const {return book_.states[which==0?1u:which==1?16u:18u].every*(which==2?60-spirit:spirit)*4&0xFFFF;}
int Blows::lasting(int n,int spirit) const {
    const auto s=1u<<n;
    return book_.states[std::size_t(n)].lasts*(s&worse?(60-spirit)*8:s&better?spirit*8:(60-spirit)*4)&0xFFFF;
}

// ---- statuses
int Blows::add(int whom,std::uint32_t s){
    auto& u=f[std::size_t(whom)];
    if(boosts_.noDamage&&u.ours&&(s&dead))return 0;
    const int n=firstOf(s);
    if(u.never&s)return 0;
    if(u.always&s)return 1;
    if(u.now&s&0x8800FF7F)return 1;
    std::uint32_t against=turnsToStone(whom)?book_.states[0].prevents:0;
    for(int i=0;i<32;++i)if(u.now>>i&1)against|=book_.states[std::size_t(i)].prevents;
    if(against&s)return 1;
    const bool now=comes(whom,s);
    if(!(s&(mini|haste|slow|petrified)))u.now|=s;
    switch(s){
    case petrified:if(now)u.now|=s;told(Told::stone,whom,0);break;
    case zombie:if(u.ours&&!(u.now&trance))u.trance=0;break;
    case dead:if(u.hp){u.shown|=0x40;fall(whom);}break;
    case haste:case slow:{
        const auto other=s==haste?slow:haste;
        if(u.now&other){remove(whom,other);return 2;}
        u.tempo=s==haste?combo*3/2:combo*2/3;u.now|=s;
        break;
    }
    case mini:u.now^=s;break;
    default:break;
    }
    came(whom,s);
    lift(whom,book_.states[std::size_t(n)].ends);
    if(s&0xEFFF0000)u.last[std::size_t(n-16)]=lasting(n,u.spirit);
    if(s&(venom|poison|regen)){const int which=s==venom?0:s==poison?1:2;u.ticks[std::size_t(which)]=every(which,u.spirit);}
    return 2;
}
int Blows::give(int whom,std::uint32_t all){
    int out=0;
    for(int i=0;i<32;++i)if(all>>i&1){const int a=add(whom,1u<<i);if((out==0&&a)||(out==1&&a>1))out=a;}
    return out;
}
int Blows::remove(int whom,std::uint32_t s){
    auto& u=f[std::size_t(whom)];
    if(u.always&s||!(u.now&s)||stays(whom,s))return 1;
    u.now&=~s;
    if(s&(slow|haste))u.tempo=combo;
    else if(s==trance)u.trance=0;
    else if(s==dead&&u.always&regen)u.ticks[2]=every(2,u.spirit);
    went(whom,s);
    if(s==trance&&u.now&jumping)remove(whom,jumping);
    return 2;
}
int Blows::lift(int whom,std::uint32_t all){int out=1;for(int i=0;i<32;++i)if(all>>i&1)out=std::max(out,remove(whom,1u<<i));return out;}
void Blows::fall(int whom){if(boosts_.noDamage&&f[std::size_t(whom)].ours)return;f[std::size_t(whom)].hp=0;told(Told::falls,whom,0);}
void Blows::bite(int whom){auto& u=f[std::size_t(whom)];if(boosts_.noDamage&&u.ours)return;const int n=u.hpMost>>4;if(n<u.hp)u.hp-=n;else fall(whom);}
void Blows::dry(int whom){auto& u=f[std::size_t(whom)];const int n=u.mpMost>>4;u.mp=n<u.mp?u.mp-n:0;}
void Blows::heals(int whom){auto& u=f[std::size_t(whom)];const int n=u.hpMost>>4;if(u.undead())bite(whom);else u.hp=std::min(u.hpMost,u.hp+n);}

// ---- the steps the rules are made of, each a helper of the program
void Blows::bySpell(const Fighter& by,const Fighter& on,const Deed& d,Sheet& w){w.factor=by.magic+upto((by.level+by.magic)/8+1);w.power=d.row.power;w.guard=on.magicGuard;}            // 800B9F80
void Blows::bySkill(const Fighter& by,const Fighter& on,const Deed& d,Sheet& w){w.factor=by.strength+upto((by.level+by.strength)/8+1);w.power=by.weapon.power*d.row.power/10;w.guard=on.guard;} // 800BA094
void Blows::byStrength(const Fighter& by,const Fighter& on,const Deed& d,Sheet& w){w.factor=by.strength+upto((by.level+by.strength)/4+1);w.power=d.row.power;w.guard=on.guard;}        // 800B9E88, 800BA1B4
void Blows::byWeapon(const Fighter& by,const Fighter& on,Sheet& w,int kind){ // 800B87D0
    const int besides=upto((by.level+by.strength)/8+1);
    w.power=by.weapon.power;w.guard=on.guard;
    switch(kind){
    case 7:w.power+=by.level;[[fallthrough]];
    case 1:w.factor=by.strength+besides;break;
    case 2:w.factor=(by.strength+by.spirit>>1)+besides;break;
    case 3:w.factor=(by.strength+by.speed>>1)+besides;break;
    case 4:w.factor=(by.strength+by.magic>>1)+besides;break;
    case 5:w.factor=upto(std::max(1,by.strength))+besides;break;
    default:break;
    }
}
void Blows::raging(const Fighter& by,Sheet& w) const {if(by.now&(berserk|trance))w.factor=more(w.factor);if(by.now&mini)w.factor=1;}
void Blows::gambled(const Fighter& on,Sheet& w){if(on.can(ability::gamble)&&w.guard)w.guard=two()%(w.guard*2);}
void Blows::sheltered(const Fighter& on,Sheet& w) const {if(on.now&(defending|protect))w.factor=s16(w.factor)>>1;if(on.now&(asleep|mini))w.factor=more(w.factor);}
void Blows::places(const Fighter& by,const Fighter& on,Sheet& w) const { // 800BA534: from behind one half more; half when both stand behind
    if(by.turned==on.turned||(surprised&&on.ours))w.factor=more(w.factor);
    if(!(by.ours&&(by.can(ability::longReach)||by.weapon.marks&2))&&std::abs(by.row-on.row)>1)w.factor=half(w.factor);
}
void Blows::killers(const Fighter& by,const Fighter& on,Sheet& w) const { // 800B8A24
    if(!on.ours)for(int i=0;i<8;++i)if(by.can(ability::firstKiller+i)&&on.family>>(7-i)&1){w.factor=more(w.factor);break;}
    if(by.can(ability::mpAttack)&&s16(by.mp)>0){w.factor=more(w.factor);w.marks|=sheet::paysMp;}
}
void Blows::critical(const Fighter& by,Sheet& w){const int n=by.spirit>>2;if(!n)return;const int r=two();if(r%100<r%n){w.factor=s16(w.factor*2);w.their|=4;}}
void Blows::dearer(const Fighter& by,int e,Sheet& w) const {if(by.stronger&e)w.factor=more(w.factor);}
bool Blows::element(int whom,int e,Sheet& w){ // 800BA6A4, 800B8D58
    const auto& on=f[std::size_t(whom)];
    if(on.none&e){w.marks|=sheet::nothing;return false;}
    if(on.half&e)w.factor=half(w.factor);
    if(on.absorbs&e){w.guard=0;w.marks|=sheet::absorbed;}
    if(on.weak&e)w.factor=more(w.factor);
    if(e&0x12)remove(whom,heat);
    if(e&1)remove(whom,freeze);
    return true;
}
bool Blows::spellElement(int by,int on,const Deed& d,Sheet& w){return f[std::size_t(by)].can(ability::noElement)||element(on,d.row.element,w);}
bool Blows::onGround(const Fighter& on,const Deed& d,Sheet& w) const {if((on.has(floats)||on.of(0x80))&&d.row.element&8)return miss(w);return true;} // 800BA7D0
void Blows::thin(const Deed& d,Sheet& w) const {if(d.spread&&d.row.oneOrAll()&&standing(d.at<16)>1)w.factor=half(w.factor);} // 800BA858
void Blows::turnedOver(Sheet& w) const {if(marks>>10&1){w.power=60-w.power;if(s16(w.power)<1)w.power=1;}}                  // 800BA938: Ipsen's Castle
long long Blows::product(Sheet& w) const {
    int n=s16(w.power)-s16(w.guard);
    if(n<1)n=1;
    if(s16(w.factor)<1)w.factor=1;
    return static_cast<long long>(n)*s16(w.factor);
}
void Blows::damage(const Deed& d,Sheet& w) const { // 800BAA28
    auto n=product(w);
    if(d.shortened)n=n*2/3;
    w.their|=1|(w.marks&sheet::absorbed?2:0);w.hp=least(n);
}
void Blows::blow(int by,int whom,Sheet& w){ // 800B8E9C: what a weapon does; with Healer, or the racket that heals, a cure
    const auto& u=f[std::size_t(by)];auto& on=f[std::size_t(whom)];
    w.their|=1;
    const int n=least(product(w));
    if(w.marks&sheet::absorbed)w.their|=2;
    else if(u.ours&&(u.can(ability::healer)||u.wand==0x3C)&&!on.undead()){w.their|=2;on.turned=looksBack(on);}
    w.hp=n;
}
void Blows::portion(const Fighter& on,const Deed& d,Sheet& w) const { // 800BAAE4
    w.factor=std::min(100,s16(w.factor));
    long long n=static_cast<long long>(on.hpMost)*w.factor/100;
    if(d.shortened)n=n*2/3;
    w.their|=1|(w.marks&sheet::absorbed?2:0);w.hp=least(n);
}
void Blows::cure(const Fighter& on,Sheet& w) const {w.hp=least(static_cast<long long>(s16(w.power))*s16(w.factor));w.their|=on.undead()?1:3;} // 800BA994
void Blows::swap(const Fighter& on,Sheet& w) const {w.their|=1;w.own|=1;if(on.undead())w.their|=2;else w.own|=2;}                             // 800B9A5C
bool Blows::awake(int on){if((f[std::size_t(on)].now&(petrified|freeze))!=freeze)return true;fall(on);return false;}                          // 800B9418
void Blows::aimed(const Fighter& on,Sheet& w) const {w.hit=100;w.evade=on.evade;}
void Blows::cast(const Fighter& by,const Fighter& on,const Deed& d,Sheet& w) const {w.hit=std::clamp(by.level+d.row.rate+(by.magic>>2)-on.level,1,100);w.evade=on.magicEvade;} // 800B9AFC
bool Blows::hits(int from,int whom,Sheet& w){ // 800B8390: first the hand, then the target's evasion
    const auto &by=f[std::size_t(from)],&on=f[std::size_t(whom)];
    if(by.now&(darkness|confused))w.hit=half(w.hit);
    if(by.now&(trance|vanish))w.evade=0;
    if(on.can(ability::distract))w.hit=half(w.hit);
    if(on.now&0x2021417)w.evade=0;
    if(on.now&defending)w.hit=half(w.hit);
    if(on.now&vanish)w.hit=0;
    if(percent()>=s16(w.hit))return miss(w);
    if(percent()<s16(w.evade)){
        if(from==whom)return true;
        return miss(w,sheet::missed|(on.still?0:sheet::dodged));
    }
    return true;
}
bool Blows::lands(Sheet& w){return percent()<s16(w.hit)&&s16(w.evade)<=percent()?true:miss(w);} // 800B8664
void Blows::bring(int on,const Deed& d,Sheet& w){ // 800BACB4
    const auto s=set(d.row.statuses)|(!d.shortened&&d.command==0x14?protect:0u);
    const int a=give(on,s);
    if(a<2)w.marks|=a==0?sheet::nothing:sheet::missed;
}
void Blows::maybe(int on,const Deed& d){if(percent()<d.row.rate)give(on,set(d.row.statuses));}      // 800BABAC
void Blows::heal(int on,std::uint32_t s,Sheet& w){if(lift(on,s)!=2)w.marks|=sheet::missed;}          // 800BAD64, 800BADD4
void Blows::kill(int whom,const Deed& d,Sheet& w){ // 800B8FF8: power 0 kills, else that many HP are left
    auto& on=f[std::size_t(whom)];
    if(d.row.power==0)fall(whom);
    else if(!(on.now&dead)){w.marks|=sheet::leavesFew;on.hp=d.row.power;on.turned=looksBack(on);}
    else miss(w);
}
void Blows::spell(int from,int whom,const Deed& d,Sheet& w){
    const auto &by=f[std::size_t(from)],&on=f[std::size_t(whom)];
    if(by.now&mini)w.factor=half(w.factor);
    if(on.now&shell)w.factor=half(w.factor);
    thin(d,w);dearer(by,d.row.element,w);
    if(spellElement(from,whom,d,w)&&onGround(on,d,w)){damage(d,w);maybe(whom,d);}
}
void Blows::pay(int from,const Sheet& w){if(!(w.marks&sheet::paysMp))return;auto& by=f[std::size_t(from)];const int n=by.mpMost>>3;by.mp=n&&by.mp>=n?by.mp-n:0;} // 800BAE44
void Blows::otherRow(int on){auto& u=f[std::size_t(on)];u.row=u.row?0:1;told(Told::row,on,u.row);}
void Blows::robs(int on,const Deed& d){if(owned(d.row.rate))told(Told::loses,on,d.row.rate);else told(Told::says,on,10);}
void Blows::steal(int from,int whom,Sheet& w){ // with 800B7F20
    auto &by=f[std::size_t(from)],&on=f[std::size_t(whom)];
    if(std::all_of(on.items.begin(),on.items.end(),[](int i){return i==Book::nothing;})){told(Told::says,whom,11);return;}
    if(!by.can(ability::bandit)){const int r=two();if(r%(by.level+by.spirit)<r%on.level){told(Told::says,whom,10);return;}}
    std::size_t i=0;
    const std::array<std::pair<std::size_t,int>,3> plain{{{3,1},{2,16},{1,64}}},master{{{3,32},{2,32},{1,64}}};
    if(!by.can(ability::masterThief)){for(const auto& [at,n]:plain)if(byte()<n){i=at;break;}}
    else for(const auto& [at,n]:master)if(on.items[at]!=Book::nothing&&byte()<n){i=at;break;} // passes over what is not there
    const int item=on.items[i];
    if(item==Book::nothing){told(Told::says,whom,10);return;}
    on.items[i]=Book::nothing;thefts=std::min(9999,thefts+1);told(Told::gets,whom,item);
    if(by.can(ability::mug)){w.their|=1;w.hp=two()%std::max(1,by.level*on.level>>1);}
    if(by.can(ability::stealGil))gil=std::min<long long>(9999999,gil+two()%((by.level*on.level>>2)+1));
}
void Blows::eat(int,int whom,const Deed& d,Sheet& w){
    const auto& on=f[std::size_t(whom)];
    if(!notUnmoved(on,w)||!lives(on,w)||on.of(1)){told(Told::says,whom,0x1D);return;}
    if(on.hpMost/d.row.power<on.hp){told(Told::says,whom,0x10);return;}
    fall(whom);told(Told::eaten,whom,on.blue);
}

// ---- the rules
void Blows::does(int rule,int by,int on,Deed& d){Sheet w;if(work(rule,by,on,d,w))apply(by,on,d,w);}

bool Blows::work(int rule,int from,int whom,Deed& d,Sheet& w){
    auto &by=f[std::size_t(from)],&on=f[std::size_t(whom)];
    const int P=d.row.power,e=d.row.element;
    const auto small=[&]{if(by.now&mini)w.factor=half(w.factor);};
    const auto shelled=[&]{if(on.now&shell)w.factor=half(w.factor);};
    const auto throughShell=[&]{if(on.now&shell)w.hit=half(w.hit);};                        // 800B9C30
    const auto thinner=[&]{if(d.spread&&d.row.oneOrAll())w.hit=half(w.hit);};               // 800B9C74
    const auto another=[&]{return from!=whom||miss(w);};
    const auto character=[&]{return on.ours||miss(w);};
    const auto levelOf=[&]{return on.level%d.row.rate==0||miss(w);};
    const auto open=[&]{return s16(w.power)-s16(w.guard)>0;};
    switch(rule){
    case 1:case 2:case 3:case 4:case 5:case 7:
        if(!awake(whom))return true;
        aimed(on,w);
        if(!by.can(ability::accuracy)&&!hits(from,whom,w))return true;
        byWeapon(by,on,w,rule);killers(by,on,w);raging(by,w);gambled(on,w);sheltered(on,w);
        if(by.now&trance&&by.number==3)w.factor=s16(w.factor*2); // Steiner
        places(by,on,w);dearer(by,by.weapon.element,w);
        if(!element(whom,by.weapon.element,w))return true;
        critical(by,w);turnedOver(w);blow(from,whom,w);trouble(whom);pay(from,w);
        if(by.can(ability::addStatus)&&percent()<by.weapon.rate)w.marks|=sheet::weaponStatuses;
        return true;
    case 6:
        if(!(another()&&lives(on,w)&&awake(whom)))return true;
        aimed(on,w);
        if(!by.can(ability::accuracy)&&!hits(from,whom,w))return true;
        byWeapon(by,on,w,1);killers(by,on,w);raging(by,w);gambled(on,w);sheltered(on,w);places(by,on,w);critical(by,w);turnedOver(w);swap(on,w);
        w.ownHp=w.hp=least(product(w));pay(from,w);
        return true;
    case 8:
        if(!awake(whom))return true;
        aimed(on,w);
        if(!hits(from,whom,w))return true;
        byStrength(by,on,d,w);raging(by,w);gambled(on,w);sheltered(on,w);places(by,on,w);dearer(by,e,w);
        if(spellElement(from,whom,d,w)){critical(by,w);blow(from,whom,w);trouble(whom);maybe(whom,d);}
        return true;
    case 9:bySpell(by,on,d,w);spell(from,whom,d,w);return true;
    case 10:
        bySpell(by,on,d,w);
        if(by.can(ability::concentrate))w.factor=more(w.factor);
        small();thin(d,w);cure(on,w);
        return true;
    case 11:case 108:case 109:
        if(rule==108&&!notUnmoved(on,w,sheet::nothing))return true;
        if(rule==109&&on.now&mini){bring(whom,d,w);return true;}
        cast(by,on,d,w);throughShell();thinner();
        if(lands(w))bring(whom,d,w);
        return true;
    case 12:heal(whom,set(d.row.statuses),w);return true;
    case 13:
        if(!canRise(on,w))return true;
        if(on.undead()){cast(by,on,d,w);if(lands(w))fall(whom);}
        else if(character()){w.hp=least(static_cast<long long>(on.hpMost)*(on.spirit+P)/(by.can(ability::concentrate)?50:100));w.their|=3;heal(whom,set(d.row.statuses),w);}
        return true;
    case 14:
        if(!notUnmoved(on,w,sheet::nothing))return true;
        if(on.undead()){if(lives(on,w))on.hp=on.hpMost;return true;}
        cast(by,on,d,w);
        if(lands(w))bring(whom,d,w);
        return true;
    case 15:{
        if(!(another()&&lives(on,w)))return true;
        bySpell(by,on,d,w);small();shelled();w.their|=8;w.own|=8;
        const int n=open()?least(product(w)>>2):0;
        int have=0;
        if(on.undead()){w.their|=0x10;have=by.mp;}else{w.own|=0x10;have=on.mp;}
        w.ownMp=w.mp=std::min(n,s16(have));
        return true;
    }
    case 16:
        if(!(another()&&lives(on,w)))return true;
        bySpell(by,on,d,w);small();shelled();swap(on,w);
        if(open())w.ownHp=w.hp=least(product(w));
        return true;
    case 17:case 91:
        if(!notUnmoved(on,w))return true;
        cast(by,on,d,w);throughShell();thinner();
        if(!lands(w))return true;
        w.factor=P;dearer(by,e,w);
        if(!(spellElement(from,whom,d,w)&&onGround(on,d,w)))return true;
        if(rule==17)portion(on,d,w);
        else{w.factor=std::min(100,s16(w.factor));w.hp=least(static_cast<long long>(on.hp)*w.factor/100);w.their|=w.marks&sheet::absorbed?3:1;}
        return true;
    case 18:
        if(d.row.shown(0x38)&&byte()>0xAA)return miss(w),true;
        if(d.number==0x2E&&d.failed)return miss(w),true;
        w.factor=upto(by.magic+by.level);w.guard=0;w.power=P;spell(from,whom,d,w);
        return true;
    case 19:
        bySkill(by,on,d,w);raging(by,w);sheltered(on,w);dearer(by,e,w);
        if(element(whom,by.weapon.element,w)){damage(d,w);maybe(whom,d);}
        return true;
    case 20:
        bySkill(by,on,d,w);w.guard=on.magicGuard;small();shelled();dearer(by,e,w);
        if(spellElement(from,whom,d,w)&&onGround(on,d,w)){damage(d,w);maybe(whom,d);}
        return true;
    case 21:
        bySpell(by,on,d,w);
        if(on.level==by.level){w.guard=0;w.factor+=by.level;}
        small();shelled();damage(d,w);
        return true;
    case 22:if(levelOf()&&lives(on,w))kill(whom,d,w);return true;
    case 23:
        if(!(levelOf()&&lives(on,w)))return true;
        bySpell(by,on,d,w);small();shelled();dearer(by,e,w);
        if(spellElement(from,whom,d,w))damage(d,w);
        return true;
    case 24:
        if(levelOf()&&lives(on,w)){if(on.guard)on.guard=upto(on.guard);if(on.magicGuard)on.magicGuard=upto(on.magicGuard);}
        return true;
    case 25:if(notUnmoved(on,w)&&lives(on,w))kill(whom,d,w);return true;
    case 28:if(by.hp!=1)return miss(w),true;[[fallthrough]];
    case 26:w.their=1;w.hp=d.row.rate+P*100;return true;
    case 27:
        if(!(notUnmoved(on,w)&&lives(on,w)))return true;
        cast(by,on,d,w);throughShell();
        if(lands(w))kill(whom,d,w);
        return true;
    case 29:w.their=1;w.hp=by.hpMost-by.hp;return true;
    case 30:w.their=on.now&zombie?1:3;w.hp=by.hpMost/3;return true;
    case 31:w.their=8;w.mp=on.mp?two()%on.mp:0;return true;
    case 32:
        bySkill(by,on,d,w);dearer(by,e,w);
        if(!spellElement(from,whom,d,w))return true;
        w.their|=1;
        if(!open())return true;
        w.hp=least(product(w));w.own|=1;w.ownHp=by.hpMost>>3;w.their|=w.marks&sheet::absorbed?3:1;
        return true;
    case 33:case 34:case 35:case 36:
        cast(by,on,d,w);throughShell();
        if(!lands(w))return true;
        if(rule==33)on.guard>>=1;
        if(rule==34)on.strength=on.strength*3>>2;
        if(rule==35)on.magicGuard>>=1;
        if(rule==36)on.magic=on.magic*3>>2;
        return true;
    case 37:{const int q=by.can(ability::powerUp)?50:100;w.their=0x1B;w.hp=on.hpMost*P/q;w.mp=on.mpMost*P/q;return true;}
    case 38:{
        const long long n=static_cast<long long>(P)*by.level;
        w.their=1;
        long long v=(n*n/10)*by.spirit/std::max(1LL,gil+n);
        if(d.command==0x1D)v/=std::max(1,standing(false));
        w.hp=least(v);
        return true;
    }
    case 39:
        bySkill(by,on,d,w);raging(by,w);sheltered(on,w);w.their|=9;
        if(open()){const auto n=product(w);w.mp=n>9999?0x270:int(n>>4);w.hp=least(n);}
        return true;
    case 40:
        w.their=1;w.hp=least(on.hpMost-on.hp);
        for(int i=0;i<placesAll;++i)if(f[std::size_t(i)].here&&f[std::size_t(i)].aimable&&!f[std::size_t(i)].ours)apply(from,i,d,w);
        return false;
    case 41:
        if(on.now&dead)return miss(w),true;
        w.own=0x18;w.ownMp=upto(std::max(1,on.level*2));
        for(int i=0;i<placesAll;++i)if(f[std::size_t(i)].here&&f[std::size_t(i)].aimable&&f[std::size_t(i)].ours)apply(i,whom,d,w);
        return false;
    case 42:{
        if(!awake(whom))return true;
        const int g=by.strength+upto((by.level+by.strength)/8+1);
        w.factor=by.can(ability::powerThrow)?g*3>>1:g;w.power=book_.weapons.at(std::size_t(d.number)).power*2;w.guard=on.guard;raging(by,w);sheltered(on,w);
        if(on.of(0x80))w.factor=more(w.factor);
        blow(from,whom,w);
        return true;
    }
    case 43:on.strength=std::min(99,on.strength+on.strength/std::max(1,P)&0xFF);return true;
    case 44:on.magic=std::min(99,on.magic+on.magic/std::max(1,P)&0xFF);return true;
    case 45:
        if(on.now&dead||by.now&(dead|petrified))miss(w);
        else{on.hp=on.hpMost;on.mp=on.mpMost;by.mp=0;fall(from);}
        return true;
    case 46:{
        if(by.wand<7||by.wand>=16)return miss(w),true; // only with a dagger of the thieves
        const auto s=set(by.weapon.statuses);
        if(s&dead&&!notUnmoved(on,w,sheet::nothing))return true;
        const int a=give(whom,s);
        if(a<2)w.marks|=a?sheet::missed:sheet::nothing;
        return true;
    }
    case 48:case 83:
        byWeapon(by,on,w,rule==48?1:5);w.factor=by.can(ability::highJump)?s16(w.factor*2):more(w.factor);small();sheltered(on,w);
        if(rule==48)blow(from,whom,w);
        else{const int n=std::max(1,s16(w.power)-s16(w.guard));w.their|=1;w.factor=std::max(4,s16(w.factor));w.hp=least(static_cast<long long>(n)*w.factor/std::max(1,standing(false)));}
        return true;
    case 49:{ // Phoenix: fire for them, life for us
        const int i=on.ours?0x49:0x48;
        Deed other=d;other.row=book_.actions[std::size_t(i)];other.number=i;other.spread=false;other.failed=false;other.thrown=0;
        does(on.ours?13:9,from,whom,other);
        return false;
    }
    case 50:{
        if(!lives(on,w))return true;
        const int r=percent();
        if(r<30)on.hp=on.hpMost;
        if(r<10||(r>=30&&r<50))on.mp=on.mpMost;
        if((r>=50&&r<65)||r>=80)on.hp=1;
        if(r>=65)on.mp=1;
        return true;
    }
    case 51:on.weak|=e;on.none&=~e;on.absorbs&=~e;on.half&=~e;told(Told::weak,whom,e);return true;
    case 52:{
        if(!owned(P))return miss(w),true;
        Deed other;other.row=book_.actions[0];other.command=0x0E;other.number=P;other.at=d.at;
        does(effect(P).rule,from,whom,other);told(Told::used,whom,P);
        return false;
    }
    case 53:{constexpr std::array<int,4> sevens{7,77,777,7777};w.their=1;w.hp=by.hp%10==7?sevens[std::size_t(byte()%4)]:1;return true;}
    case 54:
        if(!on.ours&&marks>>2&1)return miss(w),true;
        on.turned=by.ours?away:0;
        if(on.ours&&on.firstRow!=on.row)otherRow(whom);
        return true;
    case 55:otherRow(whom);return true;
    case 56:told(Told::tries,from,0);return true;
    case 57:told(Told::flees,from,0);return true;
    case 58:steal(from,whom,w);return true;
    case 59:if(notUnmoved(on,w))told(Told::scan,whom,0);return true;
    case 60:told(Told::detect,whom,0);return true;
    case 61:told(Told::charges,whom,0);return true; // everybody with few HP strikes
    case 62:case 73:
        if(rule==62&&on.of(0x20)){if(lives(on,w))fall(whom);told(Told::says,whom,0x19);}
        else heal(whom,effect(d.number).statuses,w);
        return true;
    case 63:
        w.factor=by.strength+upto((by.level+by.strength)/8+1);w.power=by.weapon.power+P;w.guard=on.guard;dearer(by,e,w);
        if(spellElement(from,whom,d,w)&&onGround(on,d,w))damage(d,w);
        return true;
    case 65:eat(from,whom,d,w);return true;
    case 66:w.their=1;w.hp=frogs?least(static_cast<long long>(frogs)*by.level):1;return true;
    case 67:w.their=1;w.hp=least(static_cast<long long>(thefts)*by.speed/2);return true;
    case 68:w.their=1;w.hp=least(static_cast<long long>(dragons)*dragons);return true;
    case 69:case 70:
        w.factor=by.can(ability::chemist)?30:15;w.power=effect(d.number).power;w.guard=0;
        if(rule==69)cure(on,w);
        else{w.mp=least(w.power*w.factor);w.their=on.undead()?8:0x18;}
        return true;
    case 71:
        if(!lives(on,w))return true;
        if(on.undead()){on.mp=0;fall(whom);}
        else{on.hp=on.hpMost;on.mp=on.mpMost;}
        return true;
    case 72:
        if(!canRise(on,w))return true;
        if(on.undead()){on.hp=byte()%10;if(!on.hp)fall(whom);}
        else if(character()){if(on.now&dead)on.hp=byte()%10+1;heal(whom,effect(d.number).statuses,w);}
        return true;
    case 74:case 75:w.their=rule==74?3:1;w.hp=effect(d.number).power*(owned(d.number)+1);return true;
    case 76:{
        w.their=0x1B;w.hp=on.hpMost>>1;w.mp=on.mpMost>>1;
        const auto& tent=effect(d.number);
        if(percent()>tent.rate){told(Told::says,whom,13);give(whom,tent.statuses);}
        return true;
    }
    case 77:if(lives(on,w)){w.hp=9999;w.their|=1;}return true;
    case 84:cast(by,on,d,w);throughShell();if(lands(w))told(Told::gets,whom,0xFE);return true;
    case 85:
        bySpell(by,on,d,w);small();shelled();dearer(by,e,w);
        if(!(spellElement(from,whom,d,w)&&onGround(on,d,w)))return true;
        if(jewel(d.number)>=0)w.power+=owned(jewel(d.number));else if(d.number==0x4A)w.power+=by.level;
        damage(d,w);maybe(whom,d);
        return true;
    case 86:
        if(!notUnmoved(on,w))return true;
        w.factor=P;dearer(by,e,w);
        if(spellElement(from,whom,d,w)&&onGround(on,d,w)){w.factor+=owned(0xE1);portion(on,d,w);}
        return true;
    case 87:
        if(notUnmoved(on,w,sheet::nothing)){cast(by,on,d,w);w.hit+=owned(0xFE)>>1;if(lands(w))bring(whom,d,w);}
        if(w.marks&(sheet::missed|sheet::nothing)&&by.can(ability::odinsSword)){w.marks&=0xFFBE;bySpell(by,on,d,w);w.power=P+100-owned(0xFE);damage(d,w);}
        return true;
    case 88:
        w.their=1;
        if(by.hp){by.lostHp=by.hp;fall(from);}
        w.hp=std::min(9999,s16(by.lostHp))&0xFFFF;
        return true;
    case 89:if(notUnmoved(on,w)&&lives(on,w)){const int a=by.hp,b=on.hp;by.hp=std::min(b,by.hpMost);on.hp=std::min(a,on.hpMost);}return true;
    case 90:on.guard>>=1;on.magicGuard>>=1;return true;
    case 92:told(Told::gets,whom,P);return true;
    case 93:if(notUnmoved(on,w)&&lives(on,w)){w.marks|=sheet::leavesFew;on.hp=byte()%9+1;give(whom,set(d.row.statuses));}return true;
    case 94:on.magic>>=1;by.magic=std::min(255,by.magic*2);return true;
    case 95:on.strength>>=1;by.strength=std::min(255,by.strength*2);return true;
    case 96:on.trance=255;add(whom,trance);return true;
    case 97:if(on.person&2)miss(w);else bring(whom,d,w);return true;
    case 98:if(on.person&8)miss(w);else{byStrength(by,on,d,w);damage(d,w);}return true;
    case 99:cast(by,on,d,w);throughShell();thinner();if(lands(w)){w.their|=1;w.hp=on.level*P;}return true;
    case 100:case 102:case 107:
        if(rule==100&&!awake(whom))return true;
        byStrength(by,on,d,w);raging(by,w);gambled(on,w);sheltered(on,w);places(by,on,w);
        if(rule==102){damage(d,w);robs(whom,d);return true;}
        dearer(by,e,w);
        if(!spellElement(from,whom,d,w))return true;
        damage(d,w);
        if(rule==107&&on.row)otherRow(whom);
        maybe(whom,d);
        return true;
    case 101:aimed(on,w);if(hits(from,whom,w))robs(whom,d);else told(Told::says,whom,10);return true;
    case 103:bring(whom,d,w);return true;
    case 104:w.their=1;w.hp=surge<14?1<<std::max(0,surge-1):9999;return true;
    case 105:
        if(!lives(on,w))return true;
        for(int i=0;i<32;++i){
            if(byte()>>5)continue;
            if(1u<<i&0x1B031D79)add(whom,1u<<i);
            else if(1u<<i==few&&!(on.now&dead)){w.marks|=sheet::leavesFew;on.hp=byte()%9+1;}
        }
        return true;
    case 106:told(Told::leaves,whom,0);return false;
    default:return true;
    }
}

// ---- what comes of it
void Blows::apply(int from,int whom,Deed& d,Sheet& w){
    auto &by=f[std::size_t(from)],&on=f[std::size_t(whom)];
    const bool answered=on.ours&&!by.ours&&answer(from,whom,d);
    if(w.marks&sheet::nothing)on.shown|=0x80;
    else if(w.marks&sheet::missed)on.shown|=0x20;
    else{
        if(d.row.how&8){remove(whom,confused);remove(whom,asleep);}
        if(d.row.how&0x10)remove(whom,vanish);
        if(!w.their){if(w.marks&sheet::leavesFew)struck(from,whom,d,w,answered);}
        else{
            on.shown|=w.their;
            if(w.their&1){
                if(d.thrown==1){w.hp=least(static_cast<long long>(w.hp)*d.reflections);if(by.can(ability::reflectTwice))w.hp=least(w.hp*2);}
                if(w.their&2)mend(whom,w.hp);
                else{
                    if(boosts_.oneHit&&by.ours&&!on.ours&&w.hp>0)w.hp=std::max(w.hp,on.hp);
                    hurt(whom,w.hp);struck(from,whom,d,w,answered);
                }
            }
            if(w.their&8)points(whom,w.mp,(w.their&0x10)!=0);
        }
        if(w.own){
            by.shown|=w.own;
            if(w.own&1){if(w.own&2)mend(from,w.ownHp);else hurt(from,w.ownHp);}
            if(w.own&8)points(from,w.ownMp,(w.own&0x10)!=0);
        }
        const auto s=set(by.weapon.statuses);
        if(w.marks&sheet::weaponStatuses&&on.hp&&!(s&dead&&on.now&unmoved))give(whom,s);
    }
    after(from,whom,d);
}
bool Blows::answer(int from,int whom,const Deed& d){
    const auto& on=f[std::size_t(whom)];
    if(on.now&0x42001103||d.command>0x2F)return false;
    if(on.can(ability::counter)&&d.row.how&8&&percent()<on.spirit*(on.can(ability::eyeForEye)?2:1)){told(Told::counter,whom,from);return true;}
    if(on.can(ability::returnMagic)&&d.row.how&0x80){told(Told::returns,whom,from);return true;}
    return false;
}
void Blows::hurt(int whom,int n){ // 800BDB20
    auto& u=f[std::size_t(whom)];
    if(boosts_.noDamage&&u.ours){u.lostHp=0;return;}
    if(u.now&dead){u.shown=0x20;return;}
    if(u.now&petrified){u.lostHp=0;return;}
    if(boosts_.oneHit&&!u.ours&&n>=u.hp){u.turned=looksBack(u);u.hp=0;u.lostHp=std::min(n,9999)&0xFFFF;fall(whom);return;}
    u.turned=looksBack(u);u.hp=s16(n)<u.hp?std::max(0,u.hp-s16(n)):0;u.lostHp=n&0xFFFF;
    if(u.hp==0)fall(whom);
}
void Blows::mend(int whom,int n){ // 800BDC04
    auto& u=f[std::size_t(whom)];
    if(u.now&dead)u.shown=0x20;
    else if(u.now&petrified)n=0;
    else u.hp=std::min(u.hpMost,u.hp+s16(n));
    u.lostHp=n&0xFFFF;
}
void Blows::points(int whom,int n,bool up){ // 800BDC64, 800BDCBC
    auto& u=f[std::size_t(whom)];
    n=s16(n);
    if(u.now&dead)u.shown=0x20;
    else if(u.now&petrified)n=0;
    else if(up)u.mp=std::min(u.mp+n,u.mpMost);
    else u.mp=n<u.mp?u.mp-n:0;
    u.lostMp=n&0xFFFF;
}
}
