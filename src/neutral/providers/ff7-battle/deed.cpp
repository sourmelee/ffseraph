// An order of a battle of Final Fantasy VII while it is carried out: whom it
// is aimed at, what it is made of, how often it falls on whom. Read in
// BATTLE.X 800A1798 (the steps of each command, table at 800A0098), 800AF9C8
// (the aim), 800A79CC, 800A80DC, 800A81B8 (a spell, a thing, a weapon),
// 800ACB98 (what it costs) and 800AABBC (the waves of it).
#include "fight.h"
#include <algorithm>

namespace seraph::neutral::ff7 {
namespace {
constexpr int summonsFrom=0x38,skillsFrom=0x48,breaksFrom=0x80,ownFrom=0x100;
constexpr std::uint32_t atArmsLength=0x1C00; // elements: what cuts, hits or punches
enum Command {attack=1,magic=2,summon=3,item=4,theft=5,senses=6,coin=7,throws=8,morphing=9,deathblow=10,manipulate=11,mimes=12,skill=13,mug=17,
    changesRow=18,defends=19,limits=20,twoSpells=21,twoSummons=22,twoItems=23,slashAll=24,cutTwice=25,flash=26,cutFourTimes=27,
    ofBeast=32,says=33,asks=34,poisons=35,departs=37};
constexpr int luckyHp=7777;
}

// --- An order from its beginning to its end ------------------------------------------------
void Fight::carryOut(const Waiting& w){
    dice_.turn();
    if(w.row>1)passed_=bit(w.who);
    lastCommand_=w.command;lastWhat_=w.what;
    if(w.row)for(int i=0;i<placesAll;++i)script(i,7,0);
    d_=Deed{};h_=Hit{};
    if(w.wheels)dealt_=w.dealt;
    d_.row=w.row;d_.who=w.who;d_.command=w.command;d_.what=w.what;d_.at=w.at;
    auto& f=f_[std::size_t(w.who)];
    const bool member=w.who<partySize;
    int echo=-1;
    if(w.again&&member)for(auto& e:party_[std::size_t(w.who)].echo)if(e>=0){echo=e;e=-1;break;}
    if(member&&f.statuses&status::frog){ // a frog strikes one of them, and that is all
        const auto& menu=party_[std::size_t(w.who)].worth.abilities.menu;
        if(d_.command==(menu.empty()||!menu[0]?attack:menu[0]->number)){d_.command=attack;d_.at=dice_.oneOf(d_.at);}
    }
    d_.first=d_.at;
    d_.as=d_.command;d_.level=f.level;d_.statuses=f.statuses;d_.named=d_.what;
    if(w.who>3)d_.beast=f.who;
    d_.several=d_.first?bitsOf(d_.first)>1:member;
    switch(d_.command){ // what the command itself brings
    case theft:d_.silent=d_.steals=true;break;
    case senses:d_.silent=d_.anyReach=true;break;
    case coin:d_.rule=0x0A;break;
    case throws:d_.rule=0x09;break;
    case item:d_.rule=0x37;break;
    case morphing:d_.rule=0xB1;d_.morphs=true;break;
    case manipulate:d_.rule=0x90;break;
    case mug:d_.rule=0x11;d_.steals=true;break;
    case changesRow:case flash:d_.rule=0x11;d_.silent=true;break;
    case poisons:d_.rule=0x04;break;
    case attack:case deathblow:case slashAll:case cutTwice:case cutFourTimes:d_.rule=0x11;break;
    default:break;
    }
    if(d_.command<32)d_.targets=book_.aims.at(std::size_t(d_.command));
    if(echo>=0){ // done once more: with the stones it had then, and for nothing
        if(echo>>8){d_.fourUp=echo>>8;d_.four=std::min(8,d_.fourUp+3);}
        d_.support=echo&255;d_.again=true;
    }
    if(member)menuEntry();
    f.sevens=f.counters=false;
    if(d_.as==twoSpells)d_.as=magic;else if(d_.as==twoSummons)d_.as=summon;else if(d_.as==twoItems)d_.as=item;

    const auto spell=[&](int from){d_.attack=d_.what+from;load();perform();};
    const auto used=[&]{const auto p=std::find(promised_.begin(),promised_.end(),std::make_pair(w.who,d_.what));if(p!=promised_.end())promised_.erase(p);};
    switch(d_.command){
    case attack:case mug:case slashAll:loadWeapon();perform();break;
    case magic:case twoSpells:spell(0);break;
    case summon:case twoSummons:spell(summonsFrom);break;
    case skill:spell(skillsFrom);break;
    case item:case twoItems:used();d_.attack=d_.what;loadThing();perform();break;
    case theft:if(d_.targets==none8&&member)d_.targets=party_[std::size_t(w.who)].weapon.targets;perform();break;
    case senses:aim();sense();perform();break;
    case coin:coins();perform();break;
    case throws:
        if(d_.what==none16)d_.what=throwAway();
        if(d_.what==none16)d_.idle=true;
        else{
            used();
            d_.attack=d_.named=d_.what;d_.power=16;
            d_.thrown=book_.weapons.at(std::size_t(d_.what-128)).attack+(member?party_[std::size_t(w.who)].worth.values.at(book_.value.strength):0);
        }
        perform();
        break;
    case morphing:loadWeapon();d_.power=2;perform();break;
    case deathblow:loadWeapon();d_.special&=~special::critical;d_.hit/=3;perform();break;
    case manipulate:d_.gives=status::manipulated;perform();break;
    case mimes:mime();break;
    case changesRow:
        if(rowsOf(meeting_.kind)<3){
            f.marks^=mark::backRow;
            Happening h;h.who=w.who;h.command=changesRow;h.at=bit(w.who);tell(h);
        }
        d_.targets=0;d_.at=bit(w.who);
        break;
    case limits:
        d_.attack=d_.what;
        if(d_.what<0x60&&member){
            d_.attack=d_.what+breaksFrom;
            people_[std::size_t(w.who)].limits.gauge=0;party_[std::size_t(w.who)].broke=true;
            ++party_[std::size_t(w.who)].limitUses;
        }
        load();perform();break;
    case cutTwice:d_.rounds=2;loadWeapon();perform();break;
    case flash:loadWeapon();d_.chance=255;d_.rule=0xB0;d_.gives|=status::dead;d_.hit/=2;perform();break;
    case cutFourTimes:d_.rounds=4;loadWeapon();perform();break;
    case ofBeast: // the numbers below 256 are the kernel's spells, summons, skills
        d_.attack=d_.what;
        for(const auto& [from,below,as]:{std::array<int,3>{0,0x38,magic},{0x38,0x48,summon},{0x48,0x60,skill},{0x60,0x100,limits}})
            if(d_.attack>=from&&d_.attack<below){d_.as=as;d_.named=d_.attack-from;}
        load();perform();break;
    case asks:for(int i=0;i<placesAll;++i)if(d_.at&bit(i))script(i,d_.what,0);break;
    case poisons:d_.elements=0x10;d_.power=1;d_.targets=0;d_.idle=!(aimable_&bit(w.who));perform();break;
    case departs:
        if(w.who>2){d_.command=attack;d_.targets=0;d_.at=dice_.oneByRest(d_.at);for(int i=0;i<placesAll;++i)if(d_.at==bit(i))d_.who=i;}
        break;
    case says:message(d_.what);break;
    case defends:default:break;
    }

    if(member&&w.command!=mimes&&d_.command<32)for(std::size_t k=0;k<2;++k){ // what a Mime would do again
        auto& e=echoes_[k];
        if(w.row==3||(e.who==w.who&&e.order==f.orders&&d_.command>=twoSpells))continue;
        e={w.who,f.orders,d_.command,d_.what,d_.first,d_.support|d_.fourUp<<8};
        if(k==0)echoes_[1].who=nobody;
        break;
    }
    if(d_.cutsAfter)put({3,w.who,attack,0,d_.first});
    if(d_.as==senses)d_.hitThem=d_.struck=0;
    lastSpecial_=d_.special;lastCommand_=d_.command;lastWhat_=d_.what;lastAttack_=d_.attack;lastElements_=d_.elements;

    // Those it met now do what they do of themselves.
    const auto stays=~(taken_|untouchable_);
    const std::uint32_t met=d_.hitThem&stays,struck=d_.struck&stays,felled=d_.felled&stays;
    for(int i=0;i<placesAll;++i){
        auto& to=f_[std::size_t(i)];
        if(felled&bit(i)){to.lastBy=bit(w.who);beaten(w.who,i,false);continue;}
        if(!(met&bit(i))||(passed_&bit(i))||to.statuses&(status::paralysed|status::manipulated|status::petrified|status::stopped|status::asleep))continue;
        passed_|=bit(i);
        to.lastBy=bit(w.who);
        script(i,2,0);
        if(!(struck&bit(i)))continue;
        if(w.who>3)react(i,2);
        if(lastSpecial_&special::blow){to.lastMagic=bit(w.who);script(i,5,0);}
        else{to.lastBlow=bit(w.who);script(i,4,0);}
    }
    luckySevens();
    if(!mimed_&&w.row<3)++f.orders;
    mimed_=std::max(0,mimed_-1);
}
// Somebody with 7777 HP strikes by themselves, again and again.
void Fight::luckySevens(){
    for(int i=0;i<partySize;++i){
        auto& p=f_[std::size_t(i)];
        if(p.hp==luckyHp&&!p.sevens&&sevensLeft_>0){--sevensLeft_;p.sevens=true;put({1,i,attack,0,0});}
    }
}

// What the menu says of it: where it was chosen, whom it can be aimed at, what is beside it, how often it may still fall on all.
void Fight::menuEntry(){
    auto& a=party_[std::size_t(d_.who)].worth.abilities;
    const char* list=d_.command==magic||d_.command==twoSpells?"magic":d_.command==summon||d_.command==twoSummons?"summons":d_.command==skill?"skills":nullptr;
    if(list)for(const auto& l:a.lists)if(l.name==list)for(std::size_t k=0;k<l.places.size();++k)
        if(l.places[k]&&l.places[k]->number==d_.what){d_.entry=int(k);d_.list=l.name;break;}
    if(d_.again)return;
    for(std::size_t k=0;k<a.menu.size();++k)if(auto& c=a.menu[k];c&&c->number==d_.command){
        if(d_.row>4)d_.support=c->beside;
        if(d_.command==theft||d_.command==senses||d_.command==morphing||d_.command==deathblow||d_.command==manipulate||d_.command==mug){
            if(d_.several){if(!c->all)d_.spreadThin=true;else --c->all;}
            int aims=book_.aims.at(std::size_t(c->number));
            if(aims==none8)aims=party_[std::size_t(d_.who)].weapon.targets;
            if(party_[std::size_t(d_.who)].menuAll[k&15])aims|=0xC; // as the battle began, whatever is left of it
            if(d_.command==theft||d_.command==mug)aims|=0x10;
            d_.targets=aims;
        }
        break;
    }
}

// --- Whom it is aimed at --------------------------------------------------------------------
void Fight::aim(){
    int aims=d_.targets;
    std::uint32_t can=d_.fallenToo?aimable_|deadNow_:(aimable_&thereNow_)|((d_.special&(special::alsoFallen|special::noCover))!=(special::alsoFallen|special::noCover)?deadNow_&~untouchable_:0);
    for(int i=0;i<placesAll;++i)if(d_.at&~can&bit(i)&&f_[std::size_t(i)].standsFor>=0)d_.at|=bit(f_[std::size_t(i)].standsFor); // another has taken their place
    const std::uint32_t at=d_.at;
    if(!aims)d_.at=bit(d_.who);
    else if(aims&0x40)d_.at=thereNow_&~deadNow_;
    else{
        bool party=ours(d_.who)?!(aims&2):(aims&2)!=0,anybody=false;
        if(d_.as!=summon&&d_.as!=limits){
            const auto s=f_[std::size_t(d_.who)].statuses;
            if(s&(status::confused|status::manipulated))party=!party;
            anybody=s&status::confused;
        }
        const int how=aims&0xC;
        if(d_.four)aims|=4;
        std::uint32_t side=party?partySide:beastSide;
        if(anybody){d_.at=side;if(!d_.several)d_.at=dice_.oneOf(side);}
        else d_.at=at;
        if(aims&0x10)can&=side;else if(aims&0x20)can&=front_;
        const std::uint32_t wanted=d_.at;
        side&=can;
        d_.at&=can;
        if(!d_.oneSide){
            if(((wanted&can)&&bitsOf(d_.first)>1)||d_.four||how==4){
                can&=d_.at&partySide?partySide:beastSide;
                if(!(d_.at&sides_[0]))can&=~sides_[0];
                if(!(d_.at&sides_[2]))can&=~sides_[2];
                d_.at=can;
            }
            if(!d_.at){
                if((aims&4)&&(aims&8)&&!d_.several)side=dice_.oneOf(side);
                d_.at=side;
            }
            if(!(aims&4)||(d_.spreadThin&&d_.several))d_.at=dice_.oneOf(d_.at);
        }
        if((d_.at&sides_[0])&&(d_.at&sides_[2])){ // never both of two groups that stand apart
            const auto group=sides_[std::size_t(dice_.next()&2)];
            d_.at&=group;d_.kept&=group;
        }
    }
    if(!d_.first)d_.first=d_.at;
}
void Fight::reach(){
    if(d_.anyReach||d_.who>=partySize||!(d_.elements&atArmsLength||d_.as==theft))return;
    auto near=d_.at;
    for(int i=firstBeast;i<placesAll;++i)if(f_[std::size_t(i)].row>15)near&=~bit(i);
    if(near==d_.at)return;
    if(party_[std::size_t(d_.who)].worth.abilities.marks&4)d_.throughRows=true;
    else{d_.at=near;if(!near)d_.message=1;}
}

// --- What it is made of -----------------------------------------------------------------------
void Fight::change(int how,std::uint32_t statuses){
    d_.gives=d_.heals=d_.turns=0;
    if(how>>6>2)return;
    if(statuses&status::imprisoned){imprisonKind_=int(statuses&3);d_.gives=status::imprisoned;return;}
    d_.chance=(how&63)*4;
    (how>>6==0?d_.gives:how>>6==1?d_.heals:d_.turns)=statuses;
}
void Fight::extraOf(int number,int value){
    d_.extra=-1;
    if(number==none8)return;
    d_.extra=number;d_.extraValue=value;
    extra(2);
}
void Fight::support(int bits){
    if(bits&1)d_.drainsMp=true;
    if(bits&2)d_.drainsHp=true;
    if(bits&8)d_.steals=true;
    if(bits&16)d_.cutsAfter=true;
    if(bits>>5)d_.dearer=(bits>>5)*10;
}
void Fight::load(){
    d_.costs=-1;
    const Deal* a=nullptr;
    if(d_.as!=ofBeast&&d_.attack>=0x60&&d_.attack<breaksFrom)d_.entry=-1;
    if(d_.who<partySize&&d_.attack>=breaksFrom&&d_.attack<ownFrom){
        const auto n=std::size_t(d_.attack-breaksFrom);
        if(n<book_.breaks.size())a=&book_.breaks[n];
    }else a=deal(d_.attack);
    if(!a){d_.idle=true;d_.costs=0;return;}
    const bool sentence=d_.command==magic&&d_.attack==0x36;
    if(d_.entry>=0&&!d_.again)for(auto& l:party_[std::size_t(d_.who)].worth.abilities.lists)if(l.name==d_.list){
        auto& s=*l.places[std::size_t(d_.entry)];
        d_.costs=s.cost;
        if(!s.times||!s.fourfold){
            if(d_.as==summon){if(!s.all)d_.message=2;else if(s.all!=none8)--s.all;}
            else if(d_.several){if(!s.all){if(a->targets&8)d_.spreadThin=true;}else if(s.all!=none8)--s.all;}
        }else{ // four times at once
            --s.times;
            d_.fourUp=s.fourfold;d_.four=std::min(8,s.fourfold+3);
        }
        if(d_.row>4)d_.support=s.beside|s.turbo<<5;
    }
    d_.fated=sentence;
    if(d_.costs<0)d_.costs=a->mp;
    if(d_.row==3||d_.again)d_.costs=0;
    d_.hit=a->hit;d_.rule=a->rule;d_.elements=a->elements;d_.power=a->power;
    if(d_.targets==none8)d_.targets=a->targets;
    d_.special=a->special;d_.show=a->show;
    if(d_.force(special::blow)&&f_[std::size_t(d_.who)].statuses&status::blind)d_.hit/=2;
    change(a->change,a->statuses);
    if(sentence)f_[std::size_t(d_.who)].statuses&=~status::sentenced;
    extraOf(a->extra,a->extraValue);
}
void Fight::loadThing(){
    const auto& t=book_.things.at(std::size_t(d_.what));
    d_.hit=255;d_.rule=t.rule;d_.power=t.power;
    if(t.hasElements)d_.elements=t.elements;
    d_.special=t.special;
    if(d_.targets==none8)d_.targets=t.targets;
    change(t.change,t.statuses);
    extraOf(t.extra,t.extraValue);
}
void Fight::loadWeapon(){
    auto& f=f_[std::size_t(d_.who)];
    d_.power=16;
    if(d_.who<partySize){
        const auto& m=party_[std::size_t(d_.who)];
        d_.rule=m.weapon.rule;d_.hit=m.weapon.hit;d_.elements=m.weaponElements;
        change(5,m.weaponGives);
        d_.special=m.weapon.special;
        if(d_.targets==none8)d_.targets=m.weapon.targets;
    }
    if(f.statuses&status::blind)d_.hit/=2;
    if(f.shownHp==luckyHp)d_.elements=d_.gives=d_.heals=d_.turns=0;
}
// A tenth of the gil, no more than there is; `what` gil thrown, or as much as they are worth it.
void Fight::coins(){
    long long much=d_.what;
    if(much==none16){
        long long most=0;int many=0;
        for(int i=firstBeast;i<placesAll;++i)if(thereNow_&bit(i)){most=std::max(most,f_[std::size_t(i)].hp);++many;}
        much=std::min<long long>(most,10000)*many;
    }
    much=std::min<long long>(much*10,600000);
    if(!d_.again){much=std::min<long long>(much,gil_);gil_-=std::uint32_t(much);}
    d_.what=int(much/10);d_.power=int(much/10);
}
void Fight::sense(){
    for(int i=0;i<placesAll;++i)if(d_.at&bit(i)){
        const auto& f=f_[std::size_t(i)];
        if(f.hpMost>29999)continue;
        Happening h;h.kind=Happening::Kind::words;h.who=d_.who;h.whom=i;
        h.text=at(std::size_t(i)).name+": level "+std::to_string(f.level)+", HP "+std::to_string(f.hp)+"/"+std::to_string(f.hpMost)+", MP "+std::to_string(f.mp)+"/"+std::to_string(f.mpMost);
        tell(h);
    }
}
void Fight::mime(){
    auto& m=party_.at(std::size_t(d_.who));
    int many=0;
    for(std::size_t k=0;k<2;++k){
        m.echo[k]=-1;
        const auto& e=echoes_[k];
        if(e.who<0)continue;
        if(e.command==limits&&doors_.limit){ // only a break of their own
            bool own=false;
            const int who=f_[std::size_t(d_.who)].who;
            for(int level=1;level<=doors_.limit->tiers();++level)for(int p=0;p<doors_.limit->places();++p)own|=doors_.limit->at(who,level,p)==e.what;
            if(!own){refused("That limit break is not theirs.");continue;}
        }
        ++mimed_;++many;
        put({d_.row==1?1:4,d_.who,e.command,e.what,e.at,true});
        m.echo[k]=e.support;
    }
    if(!many)refused("There is nothing to mime.");
}
void Fight::refused(const char* why){Happening h;h.kind=Happening::Kind::words;h.who=d_.who;h.text=why;tell(h);}

// --- What it costs ---------------------------------------------------------------------------------
bool Fight::pays(){
    auto& f=f_[std::size_t(d_.who)];
    const int costs=(boosts_.freeMagic&&d_.who<partySize)?0:d_.costs;
    d_.costs=0;
    if(f.marks&mark::free||d_.fated)return true;
    bool cannot=false;
    if(d_.statuses&status::silent)cannot=d_.as==magic||d_.as==summon||d_.as==skill||(d_.as==ofBeast&&costs>0);
    if(d_.statuses&status::frog){
        if(d_.as==magic)cannot|=d_.attack!=10;      // but for Toad itself
        else if(d_.as==ofBeast)cannot|=costs>0;
        else if(d_.as!=attack&&d_.as!=item)cannot=true;
    }
    if(!cannot&&costs<=f.mp){f.mp-=costs;return true;}
    refused(cannot?"Nothing happens.":"Not enough MP.");
    return false;
}

// --- How often it falls on whom --------------------------------------------------------------------
void Fight::perform(){
    if(d_.idle)return;
    const auto why=[&]{return d_.message==2?"It cannot be called again.":d_.message==3?"There is no way out of here.":d_.message==4?"That takes more than one.":"That is out of reach.";};
    if(d_.message>=0){refused(why());return;}
    if(d_.as<=ofBeast&&!pays())return;
    if(d_.support)support(d_.support);
    d_.kept=d_.at;d_.powerFirst=d_.power;
    while(d_.rounds-->0){
        for(auto& next:d_.queue)if(next!=none8){ // one attack after the other
            const int number=next;next=none8;
            d_.attack=d_.named=number&127;
            d_.targets=none8;
            load();
            if(number&128)d_.special&=~special::critical;
            break;
        }
        mirroredNow_=0;
        d_.at=d_.kept;d_.timesFirst=d_.times;
        aim();
        reach();
        if(!d_.noneFallen){if(!d_.at){if(d_.message>=0)refused(why());break;}}
        else{
            for(int i=0;i<placesAll;++i)if(d_.at&bit(i)&&f_[std::size_t(i)].statuses&status::dead)d_.at&=~bit(i);
            if(!d_.at)break;
        }
        waves_.fill(0);mirrors_.fill(-1);
        strengthOf();
        waves_[std::size_t(d_.who)]=d_.at;
        Happening h;h.who=d_.who;h.command=d_.command;h.what=d_.attack;h.at=d_.at;h.text=deedName();tell(h);
        for(bool more=true;more;){
            bounced_=false;
            const auto now=waves_;
            waves_.fill(0);
            for(int from=0;from<placesAll;++from)if(now[std::size_t(from)])wave(from,now[std::size_t(from)]);
            for(int i=0;i<placesAll;++i){ // what was drained reaches who drained it
                auto& f=f_[std::size_t(i)];
                if(f.hpDrained)drink(i,false);
                if(f.mpDrained)drink(i,true);
            }
            more=bounced_;
            if(!bounced_&&d_.four&&--d_.four){
                auto next=d_.at;
                if(d_.as==summon)next=thereNow_&beastSide;
                if(next){
                    for(int i=0;i<placesAll;++i)if(f_[std::size_t(i)].statuses&status::dead)next&=~bit(i);
                    waves_[std::size_t(d_.who)]=next;
                    if(!next)d_.four=0;
                }
                more=d_.four>0;
            }
        }
        if(d_.command==cutTwice)d_.kept=d_.at; // the second cut goes where the first went
    }
}
void Fight::wave(int from,std::uint32_t whom){
    d_.wave=from;d_.struckNow=0;d_.times=d_.timesFirst;
    d_.aimed=bitsOf(whom);
    do{
        d_.at=whom;
        const bool one=d_.as!=summon&&(d_.times||(d_.four&&(d_.targets&0xC)!=4)||d_.targets&0x80);
        if(one)d_.at=dice_.oneOf(d_.at);
        const auto now=d_.at;
        for(int i=0;i<placesAll;++i)if(now&bit(i))strike(from,i);
    }while(d_.times&&--d_.times);
    extra(5);
}
}
