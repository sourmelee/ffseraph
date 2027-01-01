// The course of a battle of Final Fantasy VII: who stands there, the gauges,
// the orders that wait, the statuses that come and go, the end. Read in
// BATINI.X 801B0050 (the beginning), BATTLE.X 800A16CC (the round), 800A23E0
// (whose order is next), 800A38FC (the gauges), 800AF65C (statuses), 800AFECC
// (what wears off) and BATRES.X 801B0000 (what it brings).
#include "fight.h"
#include <algorithm>
#include <stdexcept>

namespace seraph::neutral::ff7 {
namespace {
// What wears off after so many beats, and which status it is.
constexpr std::array<int,wearing> lasts{30,20,60,30,127,127,10,100,127,127,64,64,0,0,0,0};
constexpr std::array<int,wearing> wears{10,25,21,13,16,17,3,2,15,27,20,24,-1,-1,-1,-1};
int slotOf(int statusNumber){for(int i=0;i<12;++i)if(wears[std::size_t(i)]==statusNumber)return i;return -1;}
constexpr std::uint32_t keptByTheDead=status::imprisoned|status::small|status::frog|status::dead;
constexpr std::uint32_t moods=status::sad|status::furious;
constexpr int commandAttack=1,commandItem=4,commandThrow=8,commandDefend=0x13,commandLimit=0x14,commandTwoItems=0x17,commandOfBeast=0x20,commandLast=0x25,commandPoison=0x23;
constexpr int skillKind=7;       // of Materia: what learns from enemies
constexpr int noBackTurned=0x3D6;  // the one battle between two groups in which the middle one of the party has nobody behind them
constexpr int slotsBreak=0x2C;    // the break whose three wheels are pictures
constexpr int sentenceDone=0x36; // the attack that a death sentence is
constexpr int canBeSurprised=0x10; // of a battle's flags: the party may have the first strike
enum Ended {lostAll=2,gotAway=4,sentAway=8,finished=0x20};
constexpr int duel=8; // of the flags a script sets: one against one, with nothing but limit breaks
constexpr int speedOfDuel=0x80; // whatever the player has set
}
int bitsOf(std::uint32_t m){int n=0;for(;m;m&=m-1)++n;return n;}
std::uint32_t Dice::oneOf(std::uint32_t mask){
    const int many=bitsOf(mask);
    if(!many)return 0;
    int which=next()*many>>8;
    for(int i=0;i<32;++i)if((mask>>i&1)&&which--==0)return 1u<<i;
    return 0;
}
std::uint32_t Dice::oneByRest(std::uint32_t mask){
    mask&=0xFFFF;
    const int many=bitsOf(mask);
    if(!many)return 0;
    int which=next()%many;
    for(int i=0;i<16;++i)if((mask>>i&1)&&which--==0)return 1u<<i;
    return 0;
}

// --- Who stands there -----------------------------------------------------------
Fight::Fight(const Book& book,const Doors7& doors,const Game& game,const std::vector<Worth>& worths,std::size_t battle,std::uint32_t chance,int speed,bool surprise):
    book_(book),doors_(doors),boosts_(game.boosts),dice_(book.chances,chance),meeting_(book.meetings.at(battle)),battle_(int(battle)),bag_(game.bag),gil_(game.gil){
    shared_=game.shared;fled_=int(game.fled);played_=game.seconds;otherChance_=chance|1;
    if(surprise&&meeting_.flags&canBeSurprised&&!meeting_.kind)meeting_.kind=1; // BATINI.X 801B23E0
    clock_=doors_.time->clock(speed);
    stand(game,worths);
    meet(battle);
    begin();
}
void Fight::stand(const Game& game,const std::vector<Worth>& worths){
    seat_.fill(-1);
    std::vector<int> quick;
    int place=0;
    for(std::size_t i=0;i<game.party.size()&&place<partySize;++i){
        const int here=place++; // an empty place stays one: the others keep theirs
        if(game.party[i]<0)continue;
        const auto& c=game.characters[std::size_t(game.party[i])];
        auto& f=f_[std::size_t(here)];
        auto& m=party_[std::size_t(here)];
        const auto& w=worths.at(i);
        seat_[std::size_t(here)]=int(i);
        m.worth=w;m.stones=c.stones;
        const auto& at=book_.value;
        const auto v=[&](std::size_t k){return w.values.at(k);};
        f.who=c.row;f.standsFor=-1;f.level=c.level;f.figure=c.row+16;f.hurt=5;
        f.dexterity=v(at.dexterity);f.luck=v(at.luck);
        f.hpMost=v(at.hp);f.mpMost=v(at.mp);
        f.strength=std::max(1,v(at.attack)&255);f.defence=v(at.defence);f.magic=v(at.magicAttack)&255;f.magicDefence=v(at.magicDefence);
        f.hp=w.hp;f.mp=w.mp;
        m.hpBorn=f.hpMost;m.mpBorn=f.mpMost;
        const bool turnedRound=w.abilities.marks&8;
        f.hpBound=turnedRound?999:9999;f.mpBound=turnedRound?9999:999;
        f.marks=mark::there|(c.back?mark::backRow:0);
        f.statuses=std::uint32_t(c.mood)&moods;
        f.keepsOut=w.keepsOut;
        m.weapon=book_.weapons.at(std::size_t(c.worn.at(0)));
        if(w.abilities.marks&4)m.weapon.targets&=~0x20;
        f.longArm=!(m.weapon.targets&0x20);
        m.weaponGives=w.gives;m.weaponElements=std::uint32_t(m.weapon.element)|w.hitsWith;
        f.evade=book_.armour.at(std::size_t(c.worn.at(1)))[0];f.magicEvade=book_.armour.at(std::size_t(c.worn.at(1)))[1];
        f.besides=c.worn.at(2)<0?none8:book_.accessories.at(std::size_t(c.worn.at(2)));
        switch(f.besides){ // what is worn gives a status for good
        case 0:f.statuses|=status::hasted;f.keepsOut|=status::hasted;break;
        case 1:f.statuses|=status::berserk;f.keepsOut|=status::berserk;break;
        case 2:f.statuses|=status::sentenced;f.keepsOut|=status::sentenced;f.wear[sentence]=255;break;
        case 3:f.statuses|=status::mirrored;f.keepsOut|=status::mirrored;break;
        case 6:f.statuses|=status::barrier|status::magicBarrier;break;
        default:break;
        }
        // What each command can be aimed at, and how often at all of them.
        auto& a=m.worth.abilities;
        for(std::size_t k=0;k<a.menu.size()&&k<16;++k)if(a.menu[k]){
            auto& command=*a.menu[k];
            if(command.number>=0x18&&command.number<=0x1B)command.all=none8;
            m.menuAll[k]=command.all;
        }
        for(auto& list:a.lists)for(auto& spell:list.places)if(spell){
            const int attack=(list.name=="summons"?0x38:list.name=="skills"?0x48:0)+spell->number;
            if(list.name!="summons"&&!(book_.attacks.at(std::size_t(attack)).targets&8))spell->all=0;
        }
        for(std::size_t k=0;k<c.stones.size();++k)if(const auto& stone=c.stones[k];stone.kind>=0&&book_.stoneKinds.at(std::size_t(stone.kind))==skillKind){if(m.skillStone<0)m.skillStone=int(k);m.learned|=stone.points&0xFFFFFF;}
        m.knew=m.learned;
        if(doors_.limit){
            people_[std::size_t(here)]=c;
            m.gaugeShown=m.bar=c.limits.gauge;
        }
        m.kills=std::uint32_t(c.limits.beaten);
        if(f.hp==0)f.statuses|=status::dead;
        quick.push_back(c.own.at(at.dexterity)); // by itself, without what is worn
        present_|=bit(here);
    }
    middle_=doors_.time->middle(quick);
}
void Fight::meet(std::size_t battle){
    if(battle>=book_.meetings.size())throw std::runtime_error("There is no battle "+std::to_string(battle)+".");
    int place=firstBeast;
    for(const auto& p:meeting_.places){
        if(place>=placesAll)break;
        auto& f=f_[std::size_t(place)];
        const auto& b=book_.beasts.at(std::size_t(p.monster));
        f.who=p.monster;f.standsFor=-1;f.level=b.level;f.strength=b.strength;f.magic=b.magic;f.evade=b.evade;f.dexterity=b.dexterity;f.luck=b.luck;
        f.defence=2*b.defence;f.magicDefence=2*b.magicDefence;f.backDamage=b.backDamage;
        f.hp=f.hpMost=b.hp;f.mp=f.mpMost=b.mp;f.hpBound=9999;f.mpBound=999;
        f.experience=b.experience;f.gil=b.gil;f.marks=p.flags&31;f.row=p.row&255;f.keepsOut=~b.allowed;
        int same=0,more=0;
        for(std::size_t k=0;k<meeting_.places.size();++k)if(meeting_.places[k].monster==p.monster){if(int(k)<place-firstBeast)++same;++more;}
        f.letter=more>1?same:-1;f.figure=same;f.hurt=1;
        present_|=bit(place);
        ++place;
    }
}
void Fight::begin(){
    {const int kind=rowsOf(meeting_.kind);escapes_=kind==1||kind==3?1:meeting_.escapes;}
    escapesSeen_=escapes_;
    for(int i=0;i<placesAll;++i)quicken(i);
    // The sides as they stand, who has his back to whom, and that rows count for little when the party is not in front.
    const std::uint32_t party=present_&partySide,beasts=present_&beastSide;
    const int kind=rowsOf(meeting_.kind);
    if(kind>0&&kind<5){
        Happening h;h.kind=Happening::Kind::words;
        h.text=std::array<const char*,5>{"","Pre-emptive attack!","Back attack!","Side attack!","Attack from both sides!"}[std::size_t(kind)];
        tell(h);
    }
    std::uint32_t turned=0;
    const std::uint32_t middleOnly=meeting_.kind==7?0xFFFFFFFA:5;
    switch(kind){
    case 0:turned=beasts;sides_={party,beasts,0};break;
    case 1:sides_={party,beasts,0};break;
    case 2:sides_={beasts,party,0};turned=party;break;
    case 4:
        sides_={0,party,0};
        for(int i=firstBeast;i<placesAll;++i)if(beasts&bit(i))sides_[f_[std::size_t(i)].marks&mark::second?2:0]|=bit(i);
        turned=sides_[2]|(battle_==noBackTurned?0:party&2);
        break;
    default:
        sides_={party&middleOnly,beasts,party&~middleOnly};
        turned=sides_[2];
        for(int i=firstBeast;i<placesAll;++i)if((beasts&bit(i))&&meeting_.places[std::size_t(i-firstBeast)].z>=0)turned|=bit(i);
        break;
    }
    for(int i=0;i<placesAll;++i){
        auto& marks=f_[std::size_t(i)].marks;
        marks&=~(mark::second|mark::turned);
        if(sides_[2]&bit(i))marks|=mark::second;
        if(turned&bit(i))marks|=mark::turned;
        if(i<partySize&&kind>1)marks=kind==2?marks^mark::backRow:marks&~mark::backRow;
    }
    count();
    for(int i=0;i<partySize;++i)if(f_[std::size_t(i)].who>=0&&!(f_[std::size_t(i)].statuses&status::dead))script(i,0,0);
    for(int i=firstBeast;i<placesAll;++i)if(present_&bit(i))script(i,0,0);
    for(int i=firstBeast;i<placesAll;++i)f_[std::size_t(i)].before=f_[std::size_t(i)].statuses;
    battleScripts();
    count();
    std::vector<bool> there;
    for(int i=0;i<placesAll;++i)there.push_back(aimable_>>i&1);
    auto gauges=doors_.time->begin(meeting_.kind,there,[&]{return dice_.wide();});
    if(flags_&duel)clock_=doors_.time->clock(speedOfDuel); // from here on: who is not touched keeps the pace of the player's own setting
    if(flags_&duel)for(int i=0;i<placesAll;++i)gauges[std::size_t(i)]=i<partySize?doors_.time->full()-1:0;
    for(int i=0;i<placesAll;++i){auto& f=f_[std::size_t(i)];f.gauge=gauges[std::size_t(i)];f.shownHp=int(f.hp);f.shownMp=f.mp;}
    for(int i=0;i<partySize;++i)react(i,1);
}

// --- Who can be aimed at ----------------------------------------------------------
void Fight::count(){
    thereNow_=actors_=petrified_=deadNow_=0;
    for(int i=0;i<placesAll;++i){
        const auto& f=f_[std::size_t(i)];
        if(f.marks&mark::there)thereNow_|=bit(i);
        if(f.marks&mark::byItself)actors_|=bit(i);
        if(f.statuses&status::petrified)petrified_|=bit(i);
        if(f.statuses&status::dead||(f.statuses&status::imprisoned&&(imprisonKind_==0||imprisonKind_==3)))deadNow_|=bit(i);
    }
    // Who stands behind another cannot be reached at arm's length; who is not in the foremost row of all stands in a back row.
    std::uint32_t hidden=0;
    int foremost=0xFFFF;
    const auto cover=[&](int i){return std::size_t(i-firstBeast)<meeting_.places.size()?std::uint32_t(meeting_.places[std::size_t(i-firstBeast)].cover):0u;};
    for(int i=firstBeast;i<placesAll;++i)if(thereNow_&bit(i)){
        auto& f=f_[std::size_t(i)];
        std::uint32_t before=0;
        f.marks&=~(mark::behindOther|mark::backRow);
        for(int k=firstBeast;k<placesAll;++k)if((thereNow_&bit(k))&&f_[std::size_t(k)].row<f.row)before|=cover(k);
        if(cover(i)&before){hidden|=bit(i);f.marks|=mark::behindOther;}
        foremost=std::min(foremost,f.row);
    }
    for(int i=firstBeast;i<placesAll;++i)if((thereNow_&bit(i))&&f_[std::size_t(i)].row!=foremost)f_[std::size_t(i)].marks|=mark::backRow;
    front_=thereNow_^hidden;
    aimable_=present_&((~deadNow_&partySide)|((actors_|thereNow_)&beastSide));
}

// --- The clock ----------------------------------------------------------------------
void Fight::quicken(int place){
    auto& f=f_[std::size_t(place)];
    auto s=f.statuses;
    if(s&status::imprisoned)s|=imprisonKind_==1?status::paralysed:imprisonKind_==0||imprisonKind_==3?status::stopped:0;
    f.pace=doors_.time->pace(clock_,s);
    f.beat=doors_.time->beat(s);
    f.step=doors_.time->gain(f.pace,middle_,{place<partySize?int(lift(place,f.dexterity,5)):f.dexterity,place<partySize,s});
}
void Fight::tick(bool away){
    if(end_!=End::no)return;
    // Running: held for more than half of a stretch of the clock, one chance in four takes one from the battle's number.
    if(escapes_&&escapes_==escapesSeen_){
        awayHeld_+=away;++awayPictures_;awayClock_+=clock_;
        if(awayClock_>0x2000){
            if(awayPictures_<2*awayHeld_&&(rowsOf(meeting_.kind)==1||rowsOf(meeting_.kind)==3||otherThrow(0x10000)<0x4000))--escapes_;
            awayPictures_=awayHeld_=0;awayClock_-=0x2000;
        }
    }
    ++pictures_;
    catchUp();
    timeGone_[std::size_t(timeSide_)]+=clock_;
    for(int i=0;i<placesAll;++i){auto& f=f_[std::size_t(i)];f.paceGone+=f.pace;f.beatGone+=f.beat;}
    for(int i=0;i<placesAll;++i)if((aimable_|beastSide)&(actors_|7)&bit(i)){
        auto& f=f_[std::size_t(i)];
        const int most=doors_.time->full();
        if(f.gauge>=most)continue;
        if(boosts_.fullGauge&&i<partySize&&!(still_&bit(i))&&f.step>0)f.gauge=most;
        else f.gauge=std::min(most,f.gauge+(still_&bit(i)?0:f.swift?4*f.step:f.step));
        if(f.gauge==most){full(i);f.swift=false;}
    }
    if(flags_&duel){ // the bars rise with the time a script has set
        const long long most=words_[0x30]|words_[0x31]<<8,to=most?std::min<long long>(255,pictures_*255LL/most):255;
        for(auto& m:party_)m.gaugeShown=int(to);
    }
    if(doors_.limit)for(int i=0;i<partySize;++i)if(auto& m=party_[std::size_t(i)];m.bar<m.gaugeShown){ // the bar of the limit rises to where the gauge stands; when it is full the turn comes four times as fast
        m.bar=std::min(m.bar+4,m.gaugeShown);
        if(m.bar==doors_.limit->full()&&!m.noLimit)f_[std::size_t(i)].swift=true;
    }
    if(!ended_&&away&&meeting_.flags&4){ // a battle whose number is 0 from the first cannot be run from
        std::uint32_t held=0;
        for(int i=0;i<partySize;++i)if((present_&bit(i))&&!f_[std::size_t(i)].step)held|=bit(i);
        const bool between=meeting_.kind==4&&(aimable_&beastSide&sides_[0])&&(aimable_&beastSide&sides_[2]);
        if(held!=(present_&7)&&!between){
            if(escapes_!=escapesSeen_&&!escapes_)ended_=gotAway;
            escapesSeen_=escapes_;
        }
    }
    handOver();
}
void Fight::catchUp(){
    const auto now=std::move(later_);
    later_.clear();
    for(const auto& [what,place]:now)afterwards(what,place);
    for(const int thing:arrives_)give(thing);
    arrives_.clear();
}
void Fight::handOver(){
    for(const auto& w:hand_)put(w);
    hand_.clear();
}
void Fight::noGauge(int place){
    people_[std::size_t(place)].limits.gauge=0;
    party_[std::size_t(place)].gaugeShown=party_[std::size_t(place)].bar=0;
    f_[std::size_t(place)].swift=false;
}
void Fight::full(int place){
    const auto& f=f_[std::size_t(place)];
    if(place>=partySize||f.marks&mark::byItself){given_|=bit(place);given({6,place,-1,0,0,false,{}});return;}
    full_|=bit(place);
    if(byThemselves_&bit(place)){full_&=~bit(place);given_|=bit(place);given({6,place,party_[std::size_t(place)].worth.abilities.menu.at(0)?party_[std::size_t(place)].worth.abilities.menu[0]->number:commandAttack,0,0,false,{}});}
    else if(!ended_&&std::find(ready_.begin(),ready_.end(),place)==ready_.end())ready_.push_back(place);
}
// A full limit gauge puts the break in the place of the first command.
const Abilities& Fight::abilities(std::size_t place) const {
    const auto& m=party_.at(place);
    if(const int who=puppet(place);who!=nobody){ // it is the other's attacks that are offered
        auto& shown=shown_[place];
        shown=Abilities{};
        shown.commands=m.worth.abilities.commands;
        shown.menu.push_back(Command{commandOfBeast,0,0});
        SpellList told;told.name="told";
        for(const int number:beast(who).manipulated){
            const auto* d=number==none16?nullptr:deal(number);
            told.places.emplace_back();
            if(!d)continue;
            Spell s;s.number=number;s.cost=0;s.targets=d->targets?d->targets^2:0;
            told.places.back()=s;
        }
        shown.lists.push_back(std::move(told));
        return shown;
    }
    if(!doors_.limit||((m.bar<doors_.limit->full()||f_[place].statuses&status::frog)&&!(flags_&duel)))return m.worth.abilities;
    auto& shown=shown_[place];
    shown=m.worth.abilities;
    if(flags_&duel)shown.menu.clear();
    if(shown.menu.empty())shown.menu.emplace_back();
    shown.menu[0]=Command{commandLimit,0,0};
    return shown;
}
// Somebody who is led by another has no turn of their own: it is the other's gauge that is emptied.
int Fight::puppet(std::size_t place) const {
    const int who=place<party_.size()?party_[place].controls:0;
    return who>3&&still_&bit(who)?who:nobody;
}
int Fight::leader(int place) const {
    if(place>3&&still_&bit(place))for(int i=0;i<partySize;++i)if(party_[std::size_t(i)].controls==place)return i;
    return place;
}
void Fight::emptyGauge(int place){const int whose=leader(place);f_[std::size_t(whose)].gauge=0;given_&=~bit(whose);}

// --- Orders that wait ------------------------------------------------------------------
void Fight::put(const Waiting& w){
    if(orders_.size()>=64)return;
    orders_.push_back(w);
    queued_=true;
    if(w.row<2||w.who<0)return;
    auto& marks=f_[std::size_t(w.who)].marks;
    marks=w.command==commandDefend?marks|mark::defending:marks&~mark::defending;
}
void Fight::dropOrders(int place,int fromRow){ // they stay as nobody's, and one of the rounds goes by with each
    for(auto& w:orders_)if(w.who==place&&w.row>=fromRow)w.who=nobody;
}
// The next order; true when none waits in the rows asked for.
bool Fight::takeOrder(int rows){
    const auto turnTo=[&](int who){ // whoever acted before is done when no order of theirs waits
        if(acting_!=nobody&&acting_!=who&&std::none_of(orders_.begin(),orders_.end(),[&](const Waiting& w){return w.row==6&&w.who==acting_;})){
            ++f_[std::size_t(acting_)].orders;
            later_.push_back({Later::acted,acting_});
            for(auto p=promised_.begin();p!=promised_.end();)if(p->first==acting_){give(p->second);p=promised_.erase(p);}else ++p;
        }
        acting_=who;
    };
    for(int round=0;round<64;++round){
        auto next=orders_.end();
        for(int row=0;row<rows&&next==orders_.end();++row)next=std::find_if(orders_.begin(),orders_.end(),[&](const Waiting& w){return w.row==row;});
        if(next==orders_.end()){turnTo(nobody);return true;}
        Waiting w=*next;
        orders_.erase(next);
        if(w.who<0)return false;
        auto& f=f_[std::size_t(w.who)];
        if(w.who!=3){
            if(f.who<0||(w.row>0&&f.statuses&status::dead))return false;
            if(w.row>4){
                if(!f.step){held_[std::size_t(w.who)]=w;isHeld_[std::size_t(w.who)]=true;return false;}
                turnTo(w.who);
            }
        }
        if(w.command>=0){
            if(w.who<partySize&&w.row>4&&f.statuses&status::berserk){
                const auto& menu=party_[std::size_t(w.who)].worth.abilities.menu;
                w.command=menu.empty()||!menu[0]?commandAttack:menu[0]->number;w.what=0;w.at=0;w.again=false;
                dropOrders(w.who,6);
            }
            carryOut(w);
            battleScripts();
            return false;
        }
        int forced=-1;
        if(w.who>3&&w.who!=3){
            const auto& b=beast(w.who);
            if((f.statuses&status::silent&&!(b.silence&1))||f.statuses&status::berserk)forced=b.manipulated[0];
        }
        if(f.statuses&status::manipulated)return false;
        if(forced>=0){put({2,w.who,commandOfBeast,forced,0});battleScripts();return false;}
        if(!(f.marks&mark::byItself)){battleScripts();return false;}
        script(w.who,1,2);
        if(std::none_of(orders_.begin(),orders_.end(),[](const Waiting& o){return o.row==2;}))turnTo(w.who);
        battleScripts();
    }
    return false;
}
bool Fight::act(){
    if(end_!=End::no)return false;
    const auto before=orders_.size();
    const bool idle=takes();
    finishes(idle);
    return !idle||before>0;
}
bool Fight::takes(){const bool idle=takeOrder(ended_&(finished|gotAway|1)?1:7);queued_=false;return idle;}
void Fight::finishes(bool idle){
    wearOff();
    for(int i=0;i<partySize;++i)if(leaving_&bit(i))leaves(i);
    arrives_.insert(arrives_.end(),pocket_.begin(),pocket_.end()); // what was won goes into the bag at the picture after the deed
    pocket_.clear();
    leaving_=0;
    settleStatuses();
    count();
    standsThere();
    for(auto& f:f_){f.shownHp=int(f.hp);f.shownMp=f.mp;}
    for(int i=0;i<partySize;++i)if(auto& m=party_[std::size_t(i)];m.broke){m.broke=false;noGauge(i);}
    for(int i=0;i<partySize;++i)party_[std::size_t(i)].gaugeShown=people_[std::size_t(i)].limits.gauge;
    ended_&=~(lostAll|finished);
    if(!(aimable_&~petrified_&partySide))ended_|=lostAll|finished;
    else if(!(aimable_&~petrified_&beastSide))ended_|=finished;
    if(ended_&sentAway||(ended_&&idle&&!queued_)){
        end_=ended_&lostAll?End::lost:ended_&finished?End::won:End::escaped;
        if(ended_&sentAway&&!(ended_&lostAll))end_=End::escaped;
        for(const auto& p:promised_)give(p.second);
        promised_.clear();ready_.clear();
        Happening h;h.kind=Happening::Kind::ends;tell(h);
    }
}

// --- Statuses -----------------------------------------------------------------------------
void Fight::settleStatuses(){
    // What to do when a status comes (its first number) and goes; the same thing is done once for all that changed at once, but for clocks.
    for(int again=0;again<16;++again){
        bool changed=false;
        for(auto& f:f_)if(f.statuses&status::dead)f.statuses&=f.keepsOut|keptByTheDead;
        for(int i=0;i<placesAll;++i){
            auto& f=f_[std::size_t(i)];
            const auto now=f.statuses,was=f.before;
            f.before=now;
            if(f.who<0||now==was)continue;
            done_=0;
            for(int s=0;s<32;++s)if((now^was)>>s&1){if(now>>s&1)came(i,s);else went(i,s);}
            Happening h;h.kind=Happening::Kind::statuses;h.whom=i;h.number=(long long)now;tell(h);
            changed|=f.statuses!=f.before;
        }
        if(!changed)return;
    }
}
void Fight::came(int i,int s){
    auto& f=f_[std::size_t(i)];
    const auto once=[&](int what){const bool first=!(done_>>what&1);done_|=1u<<what;return first;};
    const auto clocked=[&]{const int slot=slotOf(s);if(slot>=0)f.wear[std::size_t(slot)]=std::uint8_t(lasts[std::size_t(slot)]);};
    const auto held=[&]{ // cannot move: no turn, nobody's puppet
        quicken(i);clocked();
        ready_.erase(std::remove(ready_.begin(),ready_.end(),i),ready_.end());
        f.statuses&=~status::manipulated;
        if(s==14)f.statuses&=0xF7BF7FB3;
    };
    switch(s){
    case 0:if(once(0))falls(i);break;
    case 2:case 10:case 14:case 25:if(once(4))held();break;
    case 3:case 13:case 16:case 17:case 20:case 21:case 24:clocked();break;
    case 6:case 23:if(once(8)){ // acts by itself now
        ready_.erase(std::remove(ready_.begin(),ready_.end(),i),ready_.end());
        later_.push_back({Later::byItself,i});
        }break;
    case 8:case 9:if(once(2))quicken(i);break;
    case 15:case 27:if(once(6)){drifts(i);clocked();}break;
    case 18:if(once(7))f.mirror=3;break;
    case 22:if(once(12)){
        later_.push_back({Later::led,i});
        if(acting_==i)acting_=nobody;
        }break;
    case 31:if(once(11)){
        if(imprisonKind_==1){drifts(i);clocked();}
        if(imprisonKind_!=2)held();
        }break;
    default:break;
    }
}
void Fight::went(int i,int s){
    auto& f=f_[std::size_t(i)];
    const auto once=[&](int what){const bool first=!(done_>>what&1);done_|=1u<<what;return first;};
    const auto unclocked=[&]{const int slot=slotOf(s);if(slot>=0)f.wear[std::size_t(slot)]=0;};
    switch(s){
    case 0:if(once(1))rises(i);break;
    case 2:case 10:case 14:case 25:if(once(5)){quicken(i);unclocked();resume(i);}break;
    case 3:case 13:case 16:case 17:case 20:case 21:case 24:unclocked();break;
    case 6:case 23:if(once(10)&&!(f.statuses&(status::berserk|status::confused))){byThemselves_&=~bit(i);resume(i);}break;
    case 8:case 9:if(once(2))quicken(i);break;
    case 15:case 27:if(once(6)){drifts(i);unclocked();}break;
    case 22:if(once(12)){
        later_.push_back({Later::freed,i});
        for(int k=0;k<partySize;++k)if(party_[std::size_t(k)].controls==i){party_[std::size_t(k)].controls=0;later_.push_back({Later::readies,k});}
        }break;
    case 31:if(once(11)){
        if(imprisonKind_==1){drifts(i);unclocked();}
        if(imprisonKind_!=2){quicken(i);unclocked();resume(i);}
        }break;
    default:break;
    }
}
// Somebody of the party is carried off: until the battle is over nothing is there.
void Fight::leaves(int i){
    auto& f=f_[std::size_t(i)];
    if(f.who<0)return;
    Happening h;h.kind=Happening::Kind::leaves;h.whom=i;tell(h);
    present_&=~bit(i);
    f.who=nobody;f.figure=255;f.statuses=f.before=0;f.marks=0;f.drift=0;f.wear.fill(0);
    dropOrders(i,0);
    quicken(i);
    f.gauge=0;f.swift=false;party_[std::size_t(i)].bar=0;
    ready_.erase(std::remove(ready_.begin(),ready_.end(),i),ready_.end());
    full_&=~bit(i);byThemselves_&=~bit(i);given_&=~bit(i);isHeld_[std::size_t(i)]=false;
    for(auto p=promised_.begin();p!=promised_.end();)if(p->first==i){give(p->second);p=promised_.erase(p);}else ++p;
}
void Fight::drifts(int i){ // HP that come or go with the clock
    auto& f=f_[std::size_t(i)];
    auto s=f.statuses;
    if(s&status::imprisoned&&imprisonKind_==1)s|=status::drained;
    f.drift=(s&status::regenerating?int(f.hpMost>>5):0)-(s&status::drained?int(f.hpMost>>5):0);
}
void Fight::resume(int i){
    const auto& f=f_[std::size_t(i)];
    if(!(f.statuses&(status::paralysed|status::berserk|status::petrified|status::stopped|status::confused|status::asleep)))later_.push_back({Later::readies,i});
    if(!(f.statuses&(status::paralysed|status::petrified|status::stopped|status::asleep))&&(given_&bit(i))&&isHeld_[std::size_t(i)]){
        isHeld_[std::size_t(i)]=false;
        put(held_[std::size_t(i)]);
    }
}
// What the game does only when its clock goes on.
void Fight::afterwards(int what,int i){
    const auto unready=[&]{ready_.erase(std::remove(ready_.begin(),ready_.end(),i),ready_.end());};
    switch(what){
    case Later::byItself:
        unready();byThemselves_|=bit(i);
        if(full_&bit(i))full(i);
        break;
    case Later::freed:
        still_&=~bit(i);
        if(full_&bit(i)){full_&=~bit(i);given_|=bit(i);given({6,i,-1,0,0,false,{}});}
        break;
    case Later::readies:
        unready();
        if(full_&bit(i)){
            if(f_[std::size_t(i)].gauge==doors_.time->full()){if(!ended_)ready_.push_back(i);}
            else full_&=~bit(i);
        }
        break;
    case Later::acted:emptyGauge(i);break;
    case Later::stopped:case Later::led:
        emptyGauge(i);unready();
        full_&=~bit(i);byThemselves_&=~bit(i);
        if(i<partySize){party_[std::size_t(i)].bar=0;f_[std::size_t(i)].swift=false;}
        if(what==Later::led)still_|=bit(i);
        break;
    case Later::pocket:pocket_.push_back(i);break;
    default:break;
    }
}
void Fight::falls(int i){
    auto& f=f_[std::size_t(i)];
    if(i<partySize){
        auto& m=party_[std::size_t(i)];
        noGauge(i);
        if(f.changed){f.changed=false;f.marks&=~mark::byItself;}
        f.hpMost=m.hpBorn;
        if(m.controls>3){f_[std::size_t(m.controls)].statuses&=~status::manipulated;m.controls=0;}
    }else f.marks&=~(mark::there|mark::byItself);
    f.hp=0;
    quicken(i);
    f.drift=0;isHeld_[std::size_t(i)]=false;
    for(auto p=promised_.begin();p!=promised_.end();)if(p->first==i){give(p->second);p=promised_.erase(p);}else ++p;
    f.wear.fill(0);f.lifted.fill(0);
    if(!(untouchable_&bit(i))){ // what it took from the party comes back
        gil_+=f.hidden;f.hidden=0;
        if(f.taken>=0){later_.push_back({Later::pocket,f.taken});Happening h;h.kind=Happening::Kind::takes;h.who=d_.who;h.what=f.taken;tell(h);f.taken=-1;}
    }
    later_.push_back({Later::stopped,i});
    Happening h;h.kind=Happening::Kind::falls;h.whom=i;tell(h);
    dropOrders(i,1);
}
void Fight::rises(int i){
    auto& f=f_[std::size_t(i)];
    if(!f.hp)f.hp=f.hpMost;
    if(i>2)f.marks|=mark::there|mark::byItself;
    f.marks&=~mark::fallen;
    quicken(i);
    if(f.statuses&status::sentenced)f.wear[sentence]=std::uint8_t(lasts[sentence]);
    if(f.statuses&status::berserk)later_.push_back({Later::byItself,i});
    taken_&=~bit(i);
    Happening h;h.kind=Happening::Kind::rises;h.whom=i;tell(h);
}
void Fight::lifts(int place,int by,std::uint32_t which){
    auto& f=f_[std::size_t(place)];
    for(std::size_t k=0;k<8;++k)if(which>>k&1)f.lifted[k]=std::clamp(f.lifted[k]+by,-100,100);
}
void Fight::wearOff(){
    const long long all=timeGone_[std::size_t(timeSide_)];
    timeGone_[std::size_t(timeSide_)]=all&0x1FFF;
    timeSide_^=1;
    const int time=int(all>>13);
    for(int i=0;i<placesAll;++i){
        auto& f=f_[std::size_t(i)];
        const long long pace=f.paceLeft+f.paceGone,beat=f.beatLeft+f.beatGone,drift=f.driftLeft+f.paceGone*f.drift;
        f.paceLeft=int(pace&0x1FFF);f.beatLeft=int(beat&0xFFF);f.driftLeft=drift&0x7FFF;
        f.paceGone=f.beatGone=0;
        if(!(f.statuses&status::dead)){
            const long long hp=f.hp+(drift>>15);
            if(hp<0){f.statuses|=status::dead;f.hp=0;beaten(i,i,true);battleScripts();f.hp=0;}
            else f.hp=std::min(hp,f.hpMost);
        }
        for(int slot=0;slot<wearing;++slot)if(f.wear[std::size_t(slot)]){
            const int gone=slot==stop?time:slot==sentence||slot==numbness?int(beat>>12):int(pace>>13);
            f.wear[std::size_t(slot)]=std::uint8_t(std::max(0,int(f.wear[std::size_t(slot)])-gone));
            if(!f.wear[std::size_t(slot)])overdue_.push_back({i,slot});
        }
    }
    auto now=std::move(overdue_);
    overdue_.clear();
    for(const auto& [place,slot]:now)due(place,slot);
}
void Fight::due(int place,int slot){
    auto& f=f_[std::size_t(place)];
    switch(slot){
    case sentence:put({3,place,2,sentenceDone,0});break;
    case numbness:if(f.statuses&status::numbing)f.statuses=(f.statuses&~status::numbing)|status::petrified;break;
    case poison:if(f.statuses&status::poisoned){f.wear[poison]=10;put({3,place,commandPoison,0,0});}break;
    default:if(wears[std::size_t(slot)]>=0)f.statuses&=~(1u<<wears[std::size_t(slot)]);break;
    }
}

// --- What somebody does of themselves ------------------------------------------------------
void Fight::script(int place,int event,int row){
    lastEvents_|=1<<event;
    if(!doors_.minds||place==3)return;
    const auto whose=place<partySize?MindsDoor::Whose::character:MindsDoor::Whose::monster;
    const int who=f_[std::size_t(place)].who;
    if(who<0||!doors_.minds->has(whose,who,event))return;
    scriptRow_=row;
    words(place);
    doors_.minds->run(*this,place,whose,who,event);
}
void Fight::battleScripts(){
    scriptRow_=0;
    for(int event=0;event<8;++event)if(lastEvents_>>event&1){
        lastEvents_&=~(1<<event);
        if(doors_.minds&&doors_.minds->has(MindsDoor::Whose::battle,battle_,event)){wordsThatLive();doors_.minds->run(*this,3,MindsDoor::Whose::battle,battle_,event);}
    }
}
void Fight::beaten(int by,int place,bool late){
    auto& f=f_[std::size_t(place)];
    if(place>3&&!f.counted){f.counted=true;if(by<partySize)++party_[std::size_t(by)].beaten;}
    if(f.marks&mark::fallen)return;
    f.marks|=mark::fallen;
    const auto last=[&]{return std::count_if(orders_.begin(),orders_.end(),[](const Waiting& w){return w.row==0;});};
    const auto before=last();
    if(by>3)react(place,0);
    f.lastBy=by==place?0:bit(by);
    script(place,3,0);
    if((last()!=before||late)&&!(f.marks&mark::undying)){f.lastOrder=bit(place);put({0,place,commandLast,0,bit(place),false,{}});}
}
// What a stone lets somebody do unasked: 0 when beaten, 1 as the battle begins, 2 when struck.
void Fight::react(int place,int moment){
    if(place>=partySize)return;
    auto& f=f_[std::size_t(place)];
    if(moment&&f.statuses&(status::imprisoned|status::paralysed|status::berserk|status::petrified|status::frog|status::stopped|status::confused|status::asleep))return;
    if(f.who<0||f.marks&mark::byItself)return;
    for(auto& r:party_[std::size_t(place)].worth.abilities.reactions)for(int kind=0;kind<3;++kind){
        if(r.when!=3*moment+1+kind||!r.chance)continue;
        int chance=r.chance;
        if(!moment){chance=100;--r.chance;}
        if(dice_.below(100)>=chance)continue;
        int command=0,what=0;
        const int aims=reactionOf(kind,r.number,command,what);
        std::uint32_t at=aims&2?f.lastBy:bit(place);
        int row=1;
        if(moment==1){f.counters=true;at=0;}
        else if(moment==0){row=0;at&=partySide;}
        put({row,place,command,what,at});
    }
}
int Fight::reactionOf(int kind,int number,int& command,int& what){
    constexpr std::array<int,7> any{5,6,8,9,10,11,12};
    what=none16;
    if(kind==2){command=commandAttack;return 3;}
    if(number==0xFD)number=any[std::size_t(dice_.below(7))];
    else if(number==0xFE)number=dice_.below(0x36);
    else if(number==0xFF)number=dice_.below(16)+0x38;
    if(kind==1){command=number;return book_.aims.at(std::size_t(number));}
    const int aims=book_.attacks.at(std::size_t(number)).targets;
    command=number>0x37?3:2;what=number>0x37?number-0x38:number;
    return aims;
}

// --- The bag of the battle --------------------------------------------------------------------
bool Fight::give(int thing){
    if(!doors_.bag)return false;
    Game g;g.bag=std::move(bag_);
    const bool in=doors_.bag->add(g,thing,1)>0;
    bag_=std::move(g.bag);
    return in;
}
bool Fight::spend(int thing){
    for(auto& p:bag_)if(p.number==thing&&p.count>0){if(!--p.count)p=BagPlace{};return true;}
    return false;
}
int Fight::otherThrow(int below){
    if(heldOther_>=0)return heldOther_%below;
    otherChance_^=otherChance_<<13;otherChance_^=otherChance_>>17;otherChance_^=otherChance_<<5;
    return int((otherChance_>>8)%std::uint32_t(below));
}
int Fight::throwAway(){ // a weapon of the bag, by a throw; none16: there is none
    std::vector<int> all;
    if(doors_.bag)for(const auto& p:bag_)if(p.number>=0)if(const auto* kind=doors_.bag->kindOf(p.number)){
        const auto at=book_.forbidden.find(kind->table);
        if(at!=book_.forbidden.end()&&!(at->second.at(std::size_t(p.number-kind->first))&9))all.push_back(p.number);
    }
    if(all.empty())return none16;
    const int thing=all[std::size_t(dice_.below(int(all.size())))];
    if(thing<0x80||thing>=0x100)return none16;
    spend(thing);
    return thing;
}
const Deal* Fight::deal(int attack) const {
    if(attack<int(book_.attacks.size()))return attack<0?nullptr:&book_.attacks[std::size_t(attack)];
    const auto at=book_.own.find(attack);
    return at==book_.own.end()?nullptr:&at->second;
}

// --- What a screen asks --------------------------------------------------------------------------
Standing Fight::at(std::size_t place) const {
    const auto& f=f_.at(place);
    Standing s;
    if(f.who<0)return s;
    s.foe=place>3;
    s.there=!s.foe||f.marks&mark::there;
    s.down=f.statuses&status::dead;
    (s.foe?s.monster:s.character)=f.who;
    if(s.foe){s.name=beast(int(place)).name;if(f.letter>=0)s.name+=std::string(" ")+char('A'+f.letter);}
    s.level=f.level;s.hp=f.hp;s.hpMost=f.hpMost;s.mp=f.mp;s.mpMost=f.mpMost;s.statuses=f.statuses;
    s.backRow=f.marks&mark::backRow;
    constexpr std::array<std::string_view,32> words{"Down","Near death","Sleep","Poison","Sadness","Fury","Confusion","Silence","Haste","Slow","Stop","Frog","Small","Slow-numb","Petrify","Regen",
        "Barrier","MBarrier","Reflect","Dual","Shield","Death sentence","Manipulate","Berserk","Peerless","Paralysis","Darkness","Dual drain","Death force","Resist","Lucky girl","Imprisoned"};
    for(std::size_t i=0;i<words.size();++i)if(f.statuses>>i&1&&!(1u<<i&(status::nearDeath|status::dual)))s.ailments.emplace_back(words[i]);
    s.ready=std::find(ready_.begin(),ready_.end(),int(place))!=ready_.end();
    s.gauge=int((long long)f.gauge*1000/doors_.time->full());
    // Whoever has acted: the clock empties the gauge when it goes on.
    const bool done=acting_>=0&&leader(acting_)==int(place)&&std::none_of(orders_.begin(),orders_.end(),[&](const Waiting& w){return w.who==acting_;});
    if(done||std::any_of(later_.begin(),later_.end(),[&](const Later& l){return l.what==Later::acted&&leader(l.place)==int(place);}))s.gauge=0;
    if(!s.foe&&doors_.limit)s.limit=people_[place].limits.gauge*1000/doors_.limit->full();
    if(s.foe&&place-4<meeting_.places.size()){ // the party stands around the middle, 1,200 is as near as they come
        const auto& p=meeting_.places[place-4];
        s.across=std::clamp(p.x*1000/1800,-1000,1000);s.away=std::clamp((std::abs(p.z)-1200)*1000/2200,0,1000);
        const int kind=rowsOf(meeting_.kind);
        s.behind=(kind==3||kind==4)&&p.z>0;
    }
    return s;
}
bool Fight::can(std::size_t place,const Command& c) const {
    const auto& f=f_.at(place);
    if(c.number==commandOfBeast)return puppet(place)!=nobody;
    if(f.statuses&status::frog)return c.number==commandAttack||c.number==commandItem||c.number==commandDefend;
    if(f.statuses&status::silent&&(c.number==2||c.number==3||c.number==0x0D||c.number==0x15||c.number==0x16))return false;
    return true;
}
// Wheels nobody stopped: a cat's six pictures, a boxer's miss, hit and good hit.
int Fight::dealt(const Order& o,std::size_t wheel){return o.command!=commandLimit?0:wheel<3&&o.what==slotsBreak?otherThrow(6):otherThrow(3);}
bool Fight::order(const Order& o){
    const auto at=std::find(ready_.begin(),ready_.end(),o.who);
    if(at==ready_.end()||o.command<0)return false;
    const int other=puppet(std::size_t(o.who)),does=other==nobody?o.who:other;
    if((other!=nobody)!=(o.command==commandOfBeast))return false;
    if(other!=nobody){const auto& may=beast(other).manipulated;if(std::find(may.begin(),may.end(),o.what)==may.end())return false;}
    const bool thing=o.command==commandItem||o.command==commandTwoItems||o.command==commandThrow;
    const bool twice=o.second>=0&&(o.command==commandTwoItems||o.command==0x15||o.command==0x16);
    if(thing){
        if(!spend(o.what))return false;
        if(twice&&!spend(o.second)){give(o.what);return false;}
        promised_.push_back({o.who,o.what});
        if(twice)promised_.push_back({o.who,o.second});
    }
    ready_.erase(at);
    given_|=bit(does);full_&=~bit(does);
    Waiting w{o.command==commandLimit?5:6,does,o.command,o.what<0?none16:o.what,o.at,false,{},o.command==commandLimit};
    if(!o.stops.empty()&&o.stops[0]<0)w.wheels=false;
    else for(std::size_t k=0;k<w.dealt.size();++k)w.dealt[k]=std::uint8_t(k<o.stops.size()?o.stops[k]:o.stops.empty()?dealt(o,k):0);
    given(w);
    if(twice){w.what=o.second;w.at=o.secondAt;given(w);}
    handOver();
    return true;
}
int Fight::next() const {return end_==End::won&&meeting_.next!=none16?meeting_.next:-1;}
}
