// What a deed does to one of those it hits, by the rules of Final Fantasy
// VII: whether it hits, how much it takes or gives, which statuses come and
// go, and what else some deeds do. Read in BATTLE.X 800ABB0C (the whole of
// it), 800B0378 and 800B062C (hit or miss), 800AD944 to 800AE378 (damage by
// the low half of a rule), 800AE42C (elements) and 800A8E84 (the 36 extras).
#include "fight.h"
#include <algorithm>

namespace seraph::neutral::ff7 {
namespace {
constexpr int resistMost=0x200,surely=0xFC,summon=3,ofBeast=0x20,lucky=7777;
// What the high half of a damage rule means: how a hit is found ...
enum class Finds {nothing,blow,blowAndCritical,magic,byLevel,manipulating};
constexpr std::array<Finds,16> finds{Finds::nothing,Finds::blowAndCritical,Finds::magic,Finds::nothing,Finds::nothing,Finds::nothing,Finds::blowAndCritical,Finds::magic,
    Finds::byLevel,Finds::manipulating,Finds::blowAndCritical,Finds::blow,Finds::nothing,Finds::nothing,Finds::nothing,Finds::nothing};
// ... and what else: 1 a blow, 2 the second list of damages, 4 the low half is the number of an extra.
constexpr std::array<int,16> sorts{1,1,0,1,0,0,3,2,0,0,5,1,0,0,0,0};
constexpr std::array<int,16> extrasOfBlows{10,11,12,13,30,31,32,33,34,0x7F,3,0x34,0x1E,0x14,0x3C,0x1E};
// When each extra does something, a bit for each moment: 0 before and 1 after
// the damage is reckoned, 2 when the deed is made up, 3 before it is said to
// miss, 4 when it hits, 5 when all were hit.
constexpr std::array<std::uint8_t,36> moments{4,0x3C,4,0x20,1,0x24,0x10,0x10,4,2,2,2,2,1,0x20,4,0x24,0x10,0x10,4,0x20,0x10,0x10,0x10,0x30,0x10,0x20,0x10,0x10,0x14,1,1,1,1,1,0x18};
constexpr std::uint32_t cannotCover=status::dead|status::asleep|status::confused|status::stopped|status::frog|status::small|status::petrified|status::berserk|status::paralysed|status::blind|status::imprisoned;
constexpr std::uint32_t helpless=status::dead|status::asleep|status::confused|status::stopped|status::petrified|status::paralysed;
}

void Fight::strengthOf(){
    d_.high=d_.rule>>4;d_.low=d_.rule&15;
    const int sort=sorts[std::size_t(d_.high)];
    if(sort&1)d_.special&=~special::blow;
    if(sort&2)d_.low|=16;
    if(sort&4){d_.extra=extrasOfBlows[std::size_t(d_.low)];d_.low=1;}
    const auto& f=f_[std::size_t(d_.who)];
    d_.value=d_.force(special::blow)?int(lift(d_.who,f.strength,0)):int(lift(d_.who,f.magic,1));
}

// --- One of those it falls on ---------------------------------------------------------------
void Fight::strike(int from,int first){
    const int whom=covers(first);
    auto& to=f_[std::size_t(whom)];
    look(whom);
    h_.covered=whom!=first;
    h_.answers=answerTo(whom);
    answered();
    if(d_.elements&0x200)h_.healing=true;
    if(d_.force(special::onMp))h_.onMp=true;
    if(to.marks&mark::untouched)h_.missed=true;
    if(!h_.missed)reckon();
    extra(3);
    if(!d_.power)h_.silent=true;
    if(sealed(whom))h_.answers=answer::nothing;
    answeredThen();
    const bool mirrored=d_.force(special::mirrored)&&!(mirroredNow_&bit(whom))&&h_.before&status::mirrored;
    if(d_.force(special::alsoFallen)&&!mirrored&&!(h_.before&status::dead)&&!(h_.answers&(answer::dies|answer::takesIn|answer::wholly)))h_.missed=true;
    if(!h_.missed){
        ++d_.struckNow;
        extra(4);
        if(d_.who!=whom)d_.hitThem|=bit(whom);
        if(h_.steal&&d_.times<9)steal();
        if(mirrored){ // on to whoever sent it, or, within a side, to one of the other
            int back=from;
            if((from<4)==(whom<4)){
                auto& known=mirrors_[std::size_t(whom)];
                if(known<0){
                    const auto one=dice_.oneByRest(thereNow_&(whom<4?beastSide:partySide));
                    known=0;
                    while(known<placesAll-1&&one>>known>1)++known;
                }
                back=known;
            }
            bounced_=true;
            waves_[std::size_t(whom)]|=bit(back);
            clear();
            if(!(to.keepsOut&status::mirrored)){if(to.mirror)--to.mirror;else h_.heals|=status::mirrored;}
            else mirroredNow_|=bit(whom);
            h_.silent=true;
        }
    }else clear();

    const long long most=whom<partySize?(h_.onMp?to.mpBound:to.hpBound):h_.onMp?999:9999;
    h_.damage=untouched(whom)?0:std::min(h_.damage,most);
    if(h_.damage&&f_[std::size_t(d_.who)].shownHp==lucky)h_.damage=lucky;
    if(boosts_.noDamage&&whom<partySize&&!h_.healing&&!h_.onMp){
        h_.damage=0;
        if(h_.shown==-2)h_.shown=0;
        h_.gives&=~status::dead;
    }
    if(boosts_.oneHit&&d_.who<partySize&&whom>=firstBeast&&!h_.missed&&!h_.healing&&!h_.onMp&&h_.damage>0)
        h_.damage=std::max(h_.damage,to.hp);
    if(!h_.missed&&!h_.silent){
        if(!h_.healing&&d_.who!=whom)d_.struck|=bit(whom);
        if(h_.shown==-1)h_.shown=h_.damage;
    }
    h_.unchanged=true;
    if(!h_.missed)newStatuses();
    deduct();
    if(h_.missed&&h_.saysMiss)h_.silent=false;
    if(!h_.silent)show();
    else if(h_.unchanged&&(d_.gives|d_.heals|d_.turns)&~h_.out){h_.shown=-1;show();} // it could have done something, and has not
    if(d_.force(special::drains))drains(d_.wave,whom,h_.damage,(h_.onMp?1:2)|(d_.force(special::drainsBoth)?3:0));
    if(d_.drainsMp)drains(d_.wave,whom,h_.damage/100,1);
    if(d_.drainsHp)drains(d_.wave,whom,h_.damage/10,2);
    if(whom<partySize&&d_.who>3&&d_.as==0x0D)learn();
    if(to.statuses&status::dead){
        d_.felled|=bit(whom);
        if(d_.as==26){h_.shown=-2;h_.healing=h_.onMp=false;show();}
    }
}
// Somebody of the party steps in front of another when one alone is struck.
int Fight::covers(int whom){
    const auto& group=(sides_[0]&bit(whom))?sides_[0]:(sides_[1]&bit(whom))?sides_[1]:sides_[2];
    if(whom>=partySize||!d_.power||whom==d_.who||d_.aimed!=1||!d_.force(special::blow)||(d_.gives|d_.heals|d_.turns)&status::frog||(d_.as==ofBeast&&d_.show!=none8))return whom;
    std::uint32_t willing=0,party=0;
    for(int i=0;i<partySize;++i){
        const auto& f=f_[std::size_t(i)];
        if(f.who>=0)party|=bit(i);
        const int likely=seat_[std::size_t(i)]<0?0:party_[std::size_t(i)].worth.values.at(book_.value.cover)&255; // who was carried off still throws for it
        if(f.changed||!(group&bit(i))||!likely||i==d_.who||i==whom||f.statuses&cannotCover)continue;
        if(dice_.below(100)<likely)willing|=bit(i);
    }
    const auto one=dice_.oneOf(willing&party);
    if(!one)return whom;
    return one==1?0:one==2?1:2;
}
void Fight::look(int whom){
    const auto& to=f_[std::size_t(whom)];
    h_=Hit{};
    h_.whom=whom;h_.silent=d_.silent;h_.steal=d_.steals;h_.saysMiss=d_.saysMiss;
    h_.chance=d_.hit;h_.before=to.statuses;h_.level=to.level;h_.hpWas=to.hp;h_.mpWas=to.mp;
    if(statusHolds()){
        h_.gives=h_.before&status::petrified?0:d_.gives; // nothing new comes to somebody petrified
        h_.heals=d_.heals;h_.turns=d_.turns;
        h_.all=h_.gives|h_.heals|h_.turns;
    }else if(!d_.power)h_.missed=true;
    h_.out=immune(whom,true,h_.heals&status::dead);
    if(!d_.force(special::ignoresDefence))h_.defence=int(d_.force(special::blow)?lift(whom,to.defence,2):lift(whom,to.magicDefence,3));
    h_.defence=std::min(h_.defence,resistMost);
}
bool Fight::statusHolds(){
    const auto all=d_.gives|d_.heals|d_.turns;
    int chance=d_.chance;
    if((h_.before&status::frog)==all||(h_.before&status::small)==all)chance=surely;
    if(h_.whom<partySize&&all&(status::shielded|status::berserk|status::hasted))chance=surely;
    bool holds=true;
    if(chance<surely){
        chance+=chance*d_.dearer/100;
        if((d_.targets&0xC)!=4&&d_.aimed>1)chance=chance*2/3;
        if(d_.four)chance>>=1;
        if(chance<=dice_.below(100)+1)holds=false;
    }
    if(all&status::dead&&untouchable_&bit(h_.whom))holds=false;
    return holds;
}
bool Fight::sealed(int whom) const {return f_[std::size_t(whom)].marks&(d_.force(special::blow)?mark::noBlow:mark::noMagic);}
bool Fight::untouched(int whom) const {return sealed(whom)||f_[std::size_t(whom)].statuses&(status::peerless|status::petrified);}
std::uint32_t Fight::immune(int whom,bool notAThing,bool healsDeath) const {
    const auto& f=f_[std::size_t(whom)];
    std::uint32_t out=f.keepsOut;
    if(f.changed)out|=status::berserk|status::frog|status::confused;
    if(notAThing){
        if(f.statuses&status::resisting)out|=0x5FFFFFFF;
        if(f.statuses&status::deathForce)out|=status::dead;
    }
    if(f.statuses&status::peerless)out|=0x7FFFFFFF;
    if(out&(status::hasted|status::slowed))out|=status::hasted|status::slowed;
    if(whom<partySize&&healsDeath)out&=~status::dead;
    if(f.marks&mark::undying)out|=status::dead;
    if(out&status::dead)out|=status::sentenced;
    return d_.force(special::ignoresAnswers)?0:out;
}
// Eight kinds of answer to elements, then the same eight to statuses.
std::array<std::uint32_t,16> Fight::answersOf(int whom,std::uint32_t elements,std::uint32_t statuses,bool notAThing,bool healsDeath) const {
    std::array<std::uint32_t,16> out{};
    const auto& f=f_[std::size_t(whom)];
    if(f.who>=0){
        if(whom<partySize){
            const auto& w=party_[std::size_t(whom)].worth;
            out[4]=w.halves;out[5]=w.nothingFrom;out[6]=w.healedBy;
        }else if(whom>3){
            const auto& b=beast(whom);
            for(std::size_t i=0;i<8;++i)if(b.elements[i]!=none8)out[std::size_t((b.elements[i]>>5)*8+b.answers[i])&15]|=1u<<(b.elements[i]&31);
        }
    }
    out[13]|=immune(whom,notAThing,healsDeath);
    if(notAThing&&f.statuses&status::shielded){out[6]|=0x1FF;out[5]|=0x7E00;}
    out[6]|=f.takesIn;out[5]|=f.nothingFrom;
    if(out[5]&0x10||out[13]&status::poisoned){out[5]|=0x10;out[13]|=status::poisoned;} // poison as an element and as a status are one
    for(std::size_t i=0;i<8;++i){
        out[i]&=elements;out[i+8]&=statuses;
        if(i==5&&out[13]!=statuses)out[13]=0; // it counts only when nothing at all gets through
    }
    return out;
}
int Fight::answerTo(int whom){
    auto out=answersOf(whom,d_.elements,d_.gives|d_.heals|d_.turns,d_.command!=4,d_.heals&status::dead);
    if(d_.power)out[13]=0;
    int bits=0;
    for(std::size_t i=0;i<16;++i)if(out[i])bits|=1<<(i&7);
    return d_.force(special::ignoresAnswers)?0:bits;
}
void Fight::answered(){
    if(h_.answers&answer::takesIn){
        std::swap(h_.gives,h_.heals);
        if(h_.gives&status::dead){h_.gives&=~status::dead;h_.answers=answer::dies;}
        if(h_.heals&status::dead){h_.heals&=~status::dead;h_.answers=answer::wholly;}
    }
    if(h_.answers&answer::dies&&d_.low>=3&&d_.low<5&&d_.power<=dice_.below(32))h_.answers=(h_.answers&~answer::dies)|answer::nothing;
    if(!d_.power){
        if(h_.answers&answer::twice)h_.chance<<=1;
        if(h_.answers&answer::half)h_.chance>>=1;
    }
}
void Fight::answeredThen(){
    if(!(h_.answers&answer::takesIn)){
        if(h_.answers&answer::twice)h_.damage<<=1;
        if(h_.answers&answer::half)h_.damage=(h_.damage+1)>>1;
    }else h_.healing=!h_.healing;
    if(h_.answers&answer::dies){
        if(!(h_.before&status::dead)){
            h_.shown=-2;h_.gives|=status::dead;h_.heals&=~status::dead;h_.silent=h_.healing=false;
            return;
        }
        h_.missed=h_.silent=true;
        clear();
    }else if(h_.answers&answer::wholly){
        auto& to=f_[std::size_t(h_.whom)];
        to.hp=to.hpMost;to.mp=to.mpMost;
        h_.healing=true;h_.critical=h_.onMp=false;h_.shown=-3;h_.silent=false;h_.gives&=~status::dead;
    }else if(h_.answers&answer::nothing){
        if(h_.all||d_.elements&8)h_.missed=true;
        clear();
    }
}

// --- Hit or miss ---------------------------------------------------------------------------------
int Fight::nimble(int place) const {
    const auto& f=f_[std::size_t(place)];
    return int(lift(place,place<4?(f.dexterity>>2)+f.evade:f.evade,4));
}
void Fight::blowHits(){
    const auto& by=f_[std::size_t(d_.who)];
    const auto& to=f_[std::size_t(h_.whom)];
    positions();
    int chance=-1;
    if(h_.fromBehind||h_.answers&(answer::dies|answer::surely|answer::nothing|answer::takesIn))chance=255;
    if(h_.before&(helpless|status::manipulated)){h_.heals|=h_.before&(status::asleep|status::confused|status::manipulated);chance=255;} // it brings them round, too
    if(h_.covered)chance=255;
    const int quick=int(lift(d_.who,by.dexterity,5))/4;
    const int raw=h_.chance+quick+nimble(d_.who)-nimble(h_.whom);
    if(chance<0){chance=raw<255&&d_.statuses&status::furious?raw-raw*3/10:raw;}
    chance=std::max(chance,1);
    const int luck=dice_.below(100);
    if(luck<by.luck>>2)chance=255;
    else if(d_.who>3&&h_.whom<partySize&&luck<to.luck>>2)chance=0;
    if(dice_.hundredth()<chance){if(h_.turnsRound)f_[std::size_t(h_.whom)].marks^=mark::turned;}
    else h_.missed=true;
}
void Fight::magicHits(){
    const auto& to=f_[std::size_t(h_.whom)];
    int chance=h_.chance;
    const int dodges=dice_.below(100),luck=dice_.below(100);
    if(chance>=255||h_.answers&(answer::dies|answer::surely|answer::nothing|answer::takesIn)||(d_.force(special::mirrored)&&h_.before&status::mirrored)||(!d_.gives&&h_.before&helpless))return;
    if(d_.statuses&status::furious)chance-=chance*3/10;
    if(dodges<to.magicEvade||chance+d_.level-(to.level>>1)<=luck+1)h_.missed=true;
}
void Fight::criticals(){
    if(h_.missed)return;
    const auto& by=f_[std::size_t(d_.who)];
    int chance=255;
    if(!(d_.statuses&status::lucky)){
        const int raw=d_.level+by.luck-f_[std::size_t(h_.whom)].level;
        chance=raw<0?(raw+3)>>2:raw>>2;
        if(d_.who<partySize)chance+=party_[std::size_t(d_.who)].weapon.critical;
    }
    if(dice_.hundredth()<=chance)h_.critical=true;
}
void Fight::manipulates(){
    bool done=false;
    const int whom=h_.whom;
    if(std::none_of(party_.begin(),party_.end(),[&](const Member& m){return m.controls==whom;})&&whom>3&&d_.who<partySize&&!party_[std::size_t(d_.who)].controls&&
       !(h_.before&status::manipulated)&&f_[std::size_t(whom)].step&&!(h_.answers&answer::nothing)){
        int chance=std::max(0,d_.level-h_.level+50);
        if(d_.aimed>1)chance=chance*4/5;
        if(d_.four)chance>>=1;
        if(h_.answers&answer::surely)chance=255;
        if(f_[std::size_t(d_.who)].besides==5&&chance<100)chance=100;
        done=dice_.below(100)<chance;
    }
    if(done){party_[std::size_t(d_.who)].controls=whom;Happening h;h.kind=Happening::Kind::words;h.who=d_.who;h.whom=whom;h.text=at(std::size_t(whom)).name+" does as it is told.";tell(h);}
    else h_.missed=true;
}
// Who stands with his back to whom, and who turns round for it.
void Fight::positions(){
    const auto me=bit(d_.who),them=bit(h_.whom);
    const auto were=(f_[std::size_t(d_.who)].marks&mark::turned?me:0)|(f_[std::size_t(h_.whom)].marks&mark::turned?them:0);
    auto now=were;
    int mine=0,theirs=0;
    for(int i=0;i<3;++i){if(sides_[std::size_t(i)]&me)mine=i;if(sides_[std::size_t(i)]&them)theirs=i;}
    if(mine==1){ // between two groups: he turns to the one he strikes
        bool turn=theirs==0;
        if(theirs!=1){
            if(were&me)turn=!turn;
            if(turn)now^=me;
        }
    }
    bool facing=(now&me)!=0;
    if(now&them)facing=!facing;
    if(mine!=theirs&&!facing){now^=them;h_.fromBehind=true;}
    if((now^were)&me)f_[std::size_t(d_.who)].marks^=mark::turned;
    if((now^were)&them)h_.turnsRound=true;
}

// --- How much ----------------------------------------------------------------------------------------
void Fight::reckon(){
    switch(finds[std::size_t(d_.high)]){
    case Finds::blowAndCritical:blowHits();criticals();break;
    case Finds::blow:blowHits();break;
    case Finds::magic:magicHits();break;
    case Finds::byLevel:if(d_.hit&&h_.level%d_.hit)h_.missed=true;break;
    case Finds::manipulating:manipulates();break;
    case Finds::nothing:break;
    }
    if(!d_.power||(d_.low>10&&d_.low<16)||d_.low>=30)return;
    extra(0);
    damageOf(d_.low);
    extra(1);
}
long long Fight::spread(long long v,bool all) const { // on several at once, and four times over, it does less
    all=all||d_.aimed<2||d_.targets&0x80;
    return d_.four?v>>1:all?v:v*2/3;
}
long long Fight::behindWalls(long long v){
    if(h_.before&(d_.force(special::blow)?status::barrier:status::magicBarrier))h_.walled=true;
    if(h_.walled)v/=2;
    return d_.dearer?v+v*d_.dearer/100:v;
}
long long Fight::byChance(long long v){return std::max<long long>(1,v*(dice_.next()+0xF01)>>12);}
void Fight::blowDamage(){
    if(d_.force(special::critical))h_.critical=true;
    const long long value=d_.value,level=d_.level;
    long long v=((value*level/32)*((level+value)/32)+value)*(resistMost-h_.defence)*d_.power/8192;
    if(h_.critical)v*=2;
    if(d_.statuses&status::berserk)v=v*3>>1;
    const auto& by=f_[std::size_t(d_.who)];
    const auto& to=f_[std::size_t(h_.whom)];
    if((d_.targets&0x20||d_.as==ofBeast)&&(by.marks|to.marks)&mark::backRow)v/=2;
    if(to.marks&mark::defending)v/=2;
    if(h_.fromBehind)v=v*to.backDamage>>3;
    if(d_.statuses&status::frog)v>>=2;
    v=behindWalls(spread(saddened(v),false));
    if(d_.statuses&status::small)v=0;
    h_.damage=byChance(v);
}
void Fight::damageOf(int low){
    const auto& by=f_[std::size_t(d_.who)];
    const auto& to=f_[std::size_t(h_.whom)];
    const bool mp=d_.force(special::onMp);
    const auto share=[&](long long of){h_.damage=of*d_.power/32;if(d_.four)h_.damage=of*d_.power>>6;};
    switch(low){
    case 0:h_.silent=true;break;
    case 1:blowDamage();break;
    case 2:h_.damage=byChance(behindWalls(spread(saddened((long long)(d_.value+d_.level)*6*(resistMost-h_.defence)*d_.power/8192),(d_.targets&0xC)==4)));break;
    case 3:share(mp?to.mp:to.hp);break;
    case 4:share(mp?to.mpMost:to.hpMost);break;
    case 5:h_.damage=byChance(behindWalls(spread((d_.power*11LL+(d_.value+d_.level)*3)*2,false)));break;
    case 6:h_.damage=d_.power*20LL;break;
    case 7:h_.damage=byChance((long long)d_.power*(resistMost-h_.defence)/32);break;
    case 8:h_.answers=h_.answers&answer::takesIn?answer::dies:answer::wholly;break;
    case 9:d_.value=d_.thrown*2;blowDamage();break;
    case 10:{const int many=bitsOf(d_.at);h_.damage=many?(d_.power-1+many)/many:0;break;}
    case 16:h_.damage=by.shownHp;break;
    case 17:h_.damage=by.hpMost-by.shownHp;break;
    case 24:dicesDamage();break;
    case 25:h_.damage=fled_;break;
    case 26:h_.damage=to.hp-1;break;
    case 27:{const long long minutes=played_/60;h_.damage=minutes+minutes/60*40;break;}
    case 28:h_.damage=h_.whom<partySize?party_[std::size_t(h_.whom)].kills*10LL:0;break;
    case 29:
        h_.damage=0;
        if(h_.whom<partySize)for(const auto& stone:party_[std::size_t(h_.whom)].stones)if(stone.kind>=0)h_.damage+=1111;
        break;
    default:break;
    }
}
void Fight::dicesDamage(){ // one to six dice: their sum, times how many show the same
    const int many=std::clamp(d_.level/10,2,6);
    std::array<int,6> shown{};
    int sum=0,same=0;
    std::string text;
    for(int i=0;i<many;++i){
        const int n=dice_.below(6);
        ++shown[std::size_t(n)];sum+=n+1;
        text+=(i?" ":"")+std::to_string(n+1);
        dice_.turn();
    }
    for(const int n:shown)same=std::max(same,n);
    h_.damage=sum*100LL*same;
    Happening h;h.kind=Happening::Kind::words;h.who=d_.who;h.text="The dice: "+text;tell(h);
}

// --- What comes of it ------------------------------------------------------------------------------------
void Fight::newStatuses(){
    // Slow takes haste away and gives nothing else, and so for fury and sadness, but that the second of these can come only when the first has gone.
    constexpr std::array<std::array<std::uint32_t,2>,2> pairs{{{status::slowed,status::hasted},{status::sad,status::furious}}};
    auto out=h_.out;
    for(std::size_t k=0;k<2;++k)for(std::size_t i=0;i<2;++i)if(h_.gives&pairs[k][i]){
        const auto other=pairs[k][i^1];
        if(k==1&&h_.before&other)h_.gives&=~pairs[k][i];
        h_.heals|=other;
    }
    auto open=~out;
    if(h_.shown==-2)open|=status::dead;
    const auto now=((h_.before|(h_.gives&open))&~(h_.heals&open))^(h_.turns&open);
    f_[std::size_t(h_.whom)].statuses=now;
    h_.unchanged=now==h_.before;
    h_.before=now;
    if(!h_.unchanged&&now&h_.all&&d_.who!=h_.whom)d_.struck|=bit(h_.whom);
}
void Fight::deduct(){
    if(!h_.damage)return;
    auto& to=f_[std::size_t(h_.whom)];
    if(boosts_.noDamage&&h_.whom<partySize&&!h_.healing&&!h_.onMp)return;
    const auto after=[&](long long now,long long most){return h_.healing?std::min(most,now+h_.damage):std::max(0LL,now-h_.damage);};
    if(h_.onMp){to.mp=int(after(to.mp,to.mpMost));return;}
    const auto was=to.hp;
    to.hp=after(to.hp,to.hpMost);
    if(!to.hp&&was){to.statuses|=status::dead;if(d_.morphs)morph();}
    if(h_.whom<partySize&&d_.who>3&&!h_.healing&&doors_.limit&&!to.changed&&!party_[std::size_t(h_.whom)].noLimit){
        auto& c=people_[std::size_t(h_.whom)];
        c.mood=int(h_.before&(status::sad|status::furious));
        doors_.limit->struck(c,int(h_.damage),int(std::max(1LL,to.hpMost)));
    }
}
void Fight::show(){
    Happening h;
    h.who=d_.who;h.whom=h_.whom;h.magic=h_.onMp;h.critical=h_.critical;
    h.kind=h_.shown==-1?Happening::Kind::misses:h_.healing?Happening::Kind::heals:Happening::Kind::hurts;
    h.wholly=h_.shown<-1;h.number=std::max(0LL,h_.shown);
    tell(h);
}
// What is taken from one goes to another: a number below nothing is a gain.
void Fight::drains(int from,int whom,long long much,int which){
    const bool turned=h_.healing;
    auto& to=f_[std::size_t(from)];
    if(which&1){
        if(whom==h_.whom)much=std::min<long long>(much,h_.mpWas);
        if(turned)much=-much;
        to.mpDrained-=int(much);
    }
    if(which&2){
        if(whom==h_.whom)much=std::min(much,h_.hpWas);
        if(turned)much=-much;
        to.hpDrained-=much;
    }
}
void Fight::drink(int place,bool magic){
    auto& f=f_[std::size_t(place)];
    long long much=magic?f.mpDrained:f.hpDrained;
    (magic?f.mpDrained=0:f.hpDrained=0);
    if(f.statuses&status::dead)return;
    h_.whom=place;h_.onMp=magic;h_.critical=false;h_.healing=much<0;
    h_.damage=untouched(place)?0:much<0?-much:much;
    deduct();
    if(f.statuses&status::dead)d_.felled|=bit(place);
    h_.shown=h_.damage;
    show();
}
void Fight::steal(){
    const auto say=[&](const std::string& text){Happening h;h.kind=Happening::Kind::words;h.who=d_.who;h.text=text;tell(h);};
    if(h_.whom>3){
        const auto& b=beast(h_.whom);
        auto& to=f_[std::size_t(h_.whom)];
        if(spoilOf(b,0x80,true,0)>=0&&!to.robbed){
            int share=d_.level-h_.level+40;
            if(f_[std::size_t(d_.who)].besides==4&&share<100)share=100;
            const int thing=spoilOf(b,0x80,false,share*512/100);
            if(thing>=0){
                later_.push_back({Later::pocket,thing});to.robbed=true;
                Happening h;h.kind=Happening::Kind::takes;h.who=d_.who;h.whom=h_.whom;h.what=thing;tell(h);
            }else say("It did not let go.");
            return;
        }
    }
    say("There is nothing to steal.");
}
// One of what a monster has: `kind` 0 what it drops, 0x80 what can be stolen.
int Fight::spoilOf(const Beast& b,int kind,bool any,int share){
    for(std::size_t i=0;i<4;++i)if((b.chances[i]&~63)==kind){
        const int most=any?256:(b.chances[i]&63)*share/256;
        if((dice_.next()&63)<=most)return b.items[i]==none16?-1:b.items[i];
    }
    return -1;
}
void Fight::morph(){
    auto& to=f_[std::size_t(h_.whom)];
    if(h_.whom<=3||to.emptied)return;
    const int thing=beast(h_.whom).morphs;
    if(thing==none16)return;
    later_.push_back({Later::pocket,thing});to.emptied=true;
    Happening h;h.kind=Happening::Kind::takes;h.who=d_.who;h.whom=h_.whom;h.what=thing;tell(h);
}
void Fight::learn(){
    auto& m=party_[std::size_t(h_.whom)];
    if(m.skillStone<0||meeting_.kind==8)return;
    const auto which=1u<<((d_.attack-0x48)&31);
    if(m.learned&which)return;
    m.learned|=which;
    Happening h;h.kind=Happening::Kind::words;h.who=h_.whom;h.text=book_.attacks.at(std::size_t(d_.attack)).name+" is learned.";tell(h);
}

// --- What some deeds do besides -----------------------------------------------------------------------------
void Fight::extra(int moment){
    if(d_.extra<0||d_.extra>=int(moments.size())||!(moments[std::size_t(d_.extra)]>>moment&1))return;
    const int value=d_.extraValue,who=d_.who,whom=h_.whom;
    auto& by=f_[std::size_t(who)];
    auto& to=f_[std::size_t(whom)];
    constexpr std::uint32_t theFour=0xF,evading=0x10,striking=1,guarding=0xC;
    switch(d_.extra){
    case 0:d_.times=value;break;
    case 1: // a cut that kills or does nothing; one that fells nobody lets another follow
        if(moment==2)d_.saysMiss=true;
        else if(moment==3){if(h_.answers&answer::wholly)h_.missed=true;}
        else if(moment==4){if(whom>3)taken_|=bit(whom);}
        else if(!d_.struckNow){++d_.rounds;d_.named=0x61;follow(0x61);}
        break;
    case 2:if(dice_.next()<value){d_.attack=d_.named=0x60;load();}break; // now and then another comes instead
    case 3:beastForm();break;
    case 4:h_.critical=false;h_.fromBehind=((to.marks>>7&1)!=0)==(value!=0);break;
    case 5: // away from here, if there is a way
        if(moment==2){if(!(meeting_.flags&4))d_.message=3;}
        else ended_|=8;
        break;
    case 6:
        if(whom<partySize){
            const auto much=std::min<std::uint32_t>(gil_,std::uint32_t(d_.level*20)&0xFFFF);
            if(much&&by.hidden+much<0xFFFF){by.hidden+=much;gil_-=much;Happening h;h.kind=Happening::Kind::words;h.who=who;h.text="Stole "+std::to_string(much)+" gil.";tell(h);}
        }
        if(!d_.power)h_.silent=true;
        break;
    case 7:
        if(by.taken<0&&whom<partySize)robbed();
        if(!d_.power)h_.silent=true;
        break;
    case 8:{const int n=dice_.below(7);d_.power=(n+4)*8;break;}
    case 9:if(d_.level==h_.level)h_.damage*=8;break;
    case 10:{ // stronger the worse they fare
        auto s=d_.statuses;
        if(by.hp<=by.hpMost>>2)s|=status::nearDeath;
        h_.damage*=bitsOf(s&0x400029A)+2*bitsOf(s&0x202000)+1;
        break;}
    case 11:h_.damage*=(by.hp<=by.hpMost>>2?2:1)*(d_.statuses&status::sentenced?4:1);break;
    case 12:{int many=1;for(int i=0;i<partySize;++i)many+=(f_[std::size_t(i)].statuses&status::dead)!=0;h_.damage*=many;break;}
    case 13:{
        int sum=0,many=0;
        for(int i=firstBeast;i<placesAll;++i)if(d_.at&bit(i)){++many;sum+=f_[std::size_t(i)].level;}
        d_.power=many?sum/many:sum;
        break;}
    case 14:for(int i=0;i<partySize;++i)if(auto& f=f_[std::size_t(i)];f.statuses&status::dead){f.statuses&=~status::dead;f.hp=f.hpMost;}break;
    case 15:slots();break;
    case 16:
        if(moment==2){
            int many=0;
            for(int i=0;i<partySize;++i)many+=f_[std::size_t(i)].who>=0;
            if(many<2)d_.message=4;
        }else transform();
        break;
    case 17:if(whom<partySize)leaving_|=bit(whom);break;
    case 18:if(whom<partySize)leaving_|=bit(whom);untouchable_|=bit(whom);break;
    case 19:reels();break;
    case 20:
        if(doors_.limit)for(int i=0;i<partySize;++i)if(i!=who){
            people_[std::size_t(i)].limits.gauge=doors_.limit->full();
        }
        break;
    case 21:lifts(whom,value-100,theFour);break;
    case 22:lifts(who,value-100,evading);break;
    case 23:lifts(who,value-100,striking);break;
    case 24:
        if(moment==4){if(whom>3)taken_|=bit(whom);}
        else{d_.named=value;d_.kept=d_.at;++d_.rounds;follow(value);d_.noneFallen=true;}
        break;
    case 25:if(rowsOf(meeting_.kind)<3&&whom<partySize)to.marks^=mark::backRow;break;
    case 26:{ // then the same on all the others
        d_.kept=thereNow_&~deadNow_&(d_.at&partySide?partySide:beastSide)&~d_.at;
        ++d_.rounds;d_.named=value;follow(value);d_.noneFallen=d_.oneSide=true;
        break;}
    case 27:if(whom>=firstBeast)untouchable_|=bit(whom);break;
    case 28:lifts(whom,value-100,guarding);break;
    case 29:if(moment==2)d_.fallenToo=true;break;
    case 30:d_.power=int((long long)d_.powerFirst*by.shownHp*3/std::max(1LL,by.hpMost))+1;break;
    case 31:d_.power=int((long long)d_.powerFirst*by.shownMp*3/std::max(1,by.mpMost))+1;break;
    case 32:{ // by what its Materia have gathered, no further than their last level
        long long sum=0;
        if(who<partySize)for(std::size_t i=0;i<8&&i<party_[std::size_t(who)].stones.size();++i)if(const auto& stone=party_[std::size_t(who)].stones[i];stone.kind>=0){
            long long most=0;
            for(const int step:book_.stoneSteps.at(std::size_t(stone.kind)))if(step!=none16)most=step*100LL;
            sum+=std::min<long long>(most,stone.points);
        }
        d_.power=int(sum/10000*d_.powerFirst/16)+1;
        break;}
    case 33:d_.power=(who<partySize?int(party_[std::size_t(who)].kills>>7):0)*d_.powerFirst/16+10;break;
    case 34:{
        const int gauge=who<partySize?party_[std::size_t(who)].gaugeShown:0,level=who<partySize?people_[std::size_t(who)].limits.level:0;
        d_.power=(gauge*level>>4)*d_.powerFirst/16+1;
        break;}
    case 35:
        if(moment==3){if(h_.answers&answer::wholly)h_.missed=true;}
        else if(whom>3){taken_|=bit(whom);to.robbed=true;to.gil=0;}
        break;
    default:break;
    }
}
// Three wheels: which of seven lines they made says what comes.
void Fight::slots(){
    constexpr std::array<std::array<int,3>,7> lines{{{1,1,1},{0,0,0},{0,0,1},{2,2,2},{3,3,3},{4,4,4},{5,5,5}}};
    const std::array<int,3> now{dealt_[0],dealt_[1],dealt_[2]};
    const int line=int(std::find(lines.begin(),lines.end(),now)-lines.begin());
    if(!line){ // a summon: which, a throw says and the level a little
        int n=4;
        for(int i=0;i<4;++i){n+=dice_.below(10);dice_.turn();}
        d_.attack=0x38+std::clamp((n+d_.level/21)/2-4,0,15);
        d_.as=summon;
    }else d_.attack=0x68+line;
    d_.targets=none8;d_.named=d_.attack;
    load();
    d_.costs=0;
}
// A wheel for each break the character knows; those that stopped well follow each other.
void Fight::reels(){
    d_.at=0;d_.rounds=0;
    if(!doors_.limit||d_.who>=partySize)return;
    const auto& c=people_[std::size_t(d_.who)];
    int wheel=0;
    const int first=doors_.limit->at(c.row,1,0);
    for(int level=1;level<=doors_.limit->tiers()&&wheel<7;++level)for(int p=0;p<doors_.limit->places()&&wheel<7;++p)if(doors_.limit->knows(c,level,p)){
        const int shown=dealt_[std::size_t(wheel++)],number=doors_.limit->at(c.row,level,p)-first;
        if(shown&&number>=0&&number<7){follow(0x62+number+(shown>1?128:0));++d_.rounds;}
    }
}
void Fight::robbed(){
    std::vector<std::size_t> all;
    if(doors_.bag)for(std::size_t i=0;i<bag_.size();++i)if(bag_[i].number>=0)if(const auto* kind=doors_.bag->kindOf(bag_[i].number)){
        const auto at=book_.forbidden.find(kind->table);
        if(at!=book_.forbidden.end()&&!(at->second.at(std::size_t(bag_[i].number-kind->first))&1))all.push_back(i);
    }
    if(all.empty())return;
    const int thing=bag_[all[std::size_t(otherThrow(int(all.size())))]].number;
    spend(thing);
    f_[std::size_t(d_.who)].taken=thing;
    Happening h;h.kind=Happening::Kind::words;h.who=d_.who;h.what=thing;h.text="Something was stolen.";tell(h);
}
// Three become one, stronger than each and not as quick.
void Fight::transform(){
    std::array<long long,8> sums{};
    constexpr std::array<int,8> more{100,20,20,20,-20,-50,-50,0};
    long long hp=0,hpMost=0;int mp=0,mpMost=0,many=0;
    for(int i=0;i<partySize;++i){
        const auto& f=f_[std::size_t(i)];
        if(f.who<0)continue;
        const std::array<int,8> his{f.strength,f.magic,f.defence,f.magicDefence,f.evade,f.magicEvade,f.dexterity,f.luck};
        for(std::size_t k=0;k<8;++k)sums[k]+=his[k];
        hp+=f.hp;mp+=f.mp;hpMost+=f.hpMost;mpMost+=f.mpMost;++many;
        if(i!=d_.who)leaving_|=bit(i);
        transformed_|=bit(i);
    }
    if(!many)return;
    for(std::size_t k=0;k<8;++k){sums[k]/=many;sums[k]=std::min(255LL,sums[k]+sums[k]*more[k]/100);}
    auto& f=f_[std::size_t(d_.who)];
    f.strength=int(sums[0]);f.magic=int(sums[1]);f.defence=int(sums[2]);f.magicDefence=int(sums[3]);f.evade=int(sums[4]);f.magicEvade=int(sums[5]);f.dexterity=int(sums[6]);f.luck=int(sums[7]);
    f.hp=std::min<long long>(hp,f.hpBound);f.hpMost=std::min<long long>(hpMost,f.hpBound);f.mp=std::min(mp,f.mpBound);f.mpMost=std::min(mpMost,f.mpBound);
    party_[std::size_t(d_.who)].noLimit=true;
}
// The four shapes of somebody who fights on by himself.
void Fight::beastForm(){
    const int who=d_.who;
    auto& f=f_[std::size_t(who)];
    f.statuses&=~(status::berserk|status::frog|status::confused);
    f.marks|=mark::byItself;f.changed=true;
    form_=d_.extraValue;
    put({0,who,-1,0,0});
    switch(d_.extraValue){
    case 0:lifts(who,20,0x10);lifts(who,50,0x20);f.hpMost=f.hpMost*13/10;break;
    case 1:lifts(who,50,4);lifts(who,-70,8);lifts(who,-20,0x20);f.hpMost*=2;break;
    case 2:lifts(who,50,4);lifts(who,50,0x10);break;
    case 3:lifts(who,100,4);lifts(who,100,8);break;
    default:break;
    }
    f.hpMost=std::min<long long>(f.hpMost,f.hpBound);
    f.hp=f.hpMost;
    quicken(who);
}
}
