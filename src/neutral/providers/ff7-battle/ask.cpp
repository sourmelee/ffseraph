// What a screen asks a battle of Final Fantasy VII before an order is given:
// what a command is called, what it opens, whom it may be aimed at, which
// wheels it turns. Read in BATTLE.X 800DE46C to 800DF900 (the windows) and
// 800DDFEC (whom the hand gives it to).
#include "fight.h"
#include <algorithm>

namespace seraph::neutral::ff7 {
namespace {
enum Command7 {magic=2,summon=3,item=4,theft=5,coin=7,throws=8,mimes=12,skill=13,mug=17,changesRow=18,defends=19,limits=20,twoSpells=0x15,twoSummons=0x16,twoItems=0x17,flash=0x19,ofBeast=0x20};
constexpr int summonsFrom=0x38,skillsFrom=0x48,breaksFrom=0x80,slotsBreak=0x2C,wheelsBeside=19,wheelsMost=7;
constexpr int notInBattle=2,notThrown=8; // of `not_allowed`; that bit 3 keeps from being thrown is MEDIUM: read where a thing is thrown by lot
const char* listOf(int command){return command==magic||command==twoSpells?"magic":command==summon||command==twoSummons?"summons":command==skill?"skills":command==ofBeast?"told":nullptr;}
int firstOf(int command){return command==summon||command==twoSummons?summonsFrom:command==skill?skillsFrom:0;}
}
std::string Fight::called(std::size_t place,const Order& o) const {
    if(o.command==ofBeast){const auto* d=o.what<0?nullptr:deal(o.what);return d?d->name:std::string("Order");}
    if(o.what>=0){
        if(listOf(o.command))return book_.attacks.at(std::size_t(o.what+firstOf(o.command))).name;
        if(o.command==item||o.command==twoItems)return book_.things.at(std::size_t(o.what)).name;
        if(o.command==throws)return o.what>=128&&o.what<128+int(book_.weapons.size())?book_.weapons[std::size_t(o.what-128)].name:std::string();
        if(o.command==limits)return book_.breaks.at(std::size_t(o.what)).name;
        if(o.command==coin)return std::to_string(o.what);
    }
    (void)place;
    return o.command>=0&&o.command<int(book_.commands.size())?book_.commands[std::size_t(o.command)]:std::string();
}
std::vector<Command> Fight::besides(std::size_t place) const { // to the left of the menu's first column and to the right of its last
    if(puppet(place)!=nobody)return {};
    return {Command{changesRow,0,0},Command{defends,0,0}};
}
std::string Fight::help(std::size_t,const Command& c) const {
    return c.number>=0&&c.number<int(book_.commandHelp.size())?book_.commandHelp[std::size_t(c.number)]:std::string();
}
bool Fight::twice(std::size_t,const Order& o) const {return o.command==twoSpells||o.command==twoSummons||o.command==twoItems;}
long long Fight::sum(std::size_t,const Order& o) const {return o.command==coin?std::min<long long>(gil_,65534):0;} // an order holds no larger number
std::vector<Choice> Fight::choices(std::size_t place,const Order& o) const {
    std::vector<Choice> out;
    const auto& f=f_.at(place);
    const auto& a=abilities(place);
    const bool second=twice(place,o)&&o.what>=0;
    if(const char* list=listOf(o.command)){
        int left=f.mp;
        const auto costs=[&](const Spell& s){return boosts_.freeMagic&&place<std::size_t(partySize)?0:s.cost;};
        for(const auto& l:a.lists)if(l.name==list){
            if(second)for(const auto& s:l.places)if(s&&s->number==o.what)left-=costs(*s);
            for(const auto& s:l.places)if(s){
                const auto* d=o.command==ofBeast?deal(s->number):&book_.attacks.at(std::size_t(s->number+firstOf(o.command)));
                if(!d)continue;
                Choice c;c.number=s->number;c.name=d->name;c.help=d->help;c.cost=costs(*s);
                c.can=c.cost<=left&&(o.command==ofBeast||!(f.statuses&status::silent));
                if(o.command==summon||o.command==twoSummons){
                    if(s->all!=none8){c.held=s->all-(second&&s->number==o.what);c.can=c.can&&c.held>0;}
                }
                out.push_back(std::move(c));
            }
        }
        if(out.empty()&&o.command==ofBeast){Choice c;c.number=-1;c.name="Nothing";c.can=false;out.push_back(std::move(c));} // some can be led and still have nothing to do
    }else if(o.command==item||o.command==twoItems||o.command==throws){
        const std::string_view table=o.command==throws?"weapons":"items";
        for(const auto& p:bag_)if(p.number>=0&&p.count>0)if(const auto* kind=doors_.bag->kindOf(p.number);kind&&kind->table==table){
            const auto row=std::size_t(p.number-kind->first);
            const int not_=book_.forbidden.at(std::string(table)).at(row);
            if(o.command==throws&&not_&notThrown)continue;
            Choice c;c.number=p.number;c.held=p.count-(second&&p.number==o.what);
            c.name=o.command==throws?book_.weapons[row].name:book_.things[row].name;c.help=o.command==throws?book_.weapons[row].help:book_.things[row].help;
            c.can=c.held>0&&(o.command==throws||!(not_&notInBattle));
            out.push_back(std::move(c));
        }
    }else if(o.command==limits&&doors_.limit){
        const auto& c=people_.at(place);
        const auto add=[&](int row){if(row<0||row>=int(book_.breaks.size()))return;Choice n;n.number=row;n.name=book_.breaks[std::size_t(row)].name;n.help=book_.breaks[std::size_t(row)].help;out.push_back(std::move(n));};
        const int first=doors_.limit->at(c.row,1,0);
        if(first>=0&&first<int(book_.breaks.size())&&book_.breaks[std::size_t(first)].extra==wheelsBeside)add(first); // who has wheels turns those of all levels at once
        else for(int p=0;p<doors_.limit->places();++p)if(doors_.limit->knows(c,c.limits.level,p))add(doors_.limit->at(c.row,c.limits.level,p));
    }
    return out;
}
std::vector<Wheel> Fight::wheels(std::size_t place,const Order& o) const {
    std::vector<Wheel> out;
    if(o.command!=limits||o.what<0||o.what>=int(book_.breaks.size())||!doors_.limit)return out;
    if(o.what==slotsBreak)out.assign(3,{"",{"1","2","3","4","5","6"}});
    else if(book_.breaks[std::size_t(o.what)].extra==wheelsBeside){
        const auto& c=people_.at(place);
        for(int level=1;level<=doors_.limit->tiers();++level)for(int p=0;p<doors_.limit->places();++p)
            if(int(out.size())<wheelsMost&&doors_.limit->knows(c,level,p))out.push_back({book_.breaks.at(std::size_t(doors_.limit->at(c.row,level,p))).name,{"Miss","Hit","Yeah!"}});
    }
    return out;
}
// The game writes what is done above the field, but for a plain blow.
std::string Fight::deedName() const {
    if(d_.as==magic||d_.as==summon||d_.as==skill)return book_.attacks.at(std::size_t(d_.attack)).name;
    if(d_.command==ofBeast){const auto* d=deal(d_.what);return d?d->name:std::string();}
    if(d_.as==item)return d_.what<int(book_.things.size())?book_.things[std::size_t(d_.what)].name:std::string();
    if(d_.as==limits)return d_.attack>=breaksFrom&&d_.attack-breaksFrom<int(book_.breaks.size())?book_.breaks[std::size_t(d_.attack-breaksFrom)].name:deal(d_.attack)?deal(d_.attack)->name:std::string();
    if(d_.command==throws&&d_.what>=128&&d_.what<128+int(book_.weapons.size()))return book_.weapons[std::size_t(d_.what-128)].name;
    if(d_.command>=theft&&d_.command<int(book_.commands.size())&&d_.command!=ofBeast)return book_.commands[std::size_t(d_.command)];
    return {};
}
// Whom it can be aimed at: bit 0 the hand is given, 1 it begins on the other side, 2 it begins on all, 3 one or all is the player's choice, 4 one side only, 5 who stands behind others is out of reach, 7 by lot.
int Fight::targetsOf(std::size_t place,const Order& o) const {
    const auto& m=party_.at(place);
    if(o.command==ofBeast){const auto* d=puppet(place)==nobody?nullptr:deal(o.what);return d&&d->targets?d->targets^2:0;}
    if(o.command==changesRow||o.command==defends||o.command==mimes)return 0;
    if(o.command==item||o.command==twoItems)return o.what>=0&&o.what<int(book_.things.size())?book_.things[std::size_t(o.what)].targets:0;
    if(o.command==limits)return o.what>=0&&o.what<int(book_.breaks.size())?book_.breaks[std::size_t(o.what)].targets:0;
    const auto spell=[&](int attack,const char* list,int number){
        const int aims=book_.attacks.at(std::size_t(attack)).targets;
        int all=0;
        for(const auto& l:m.worth.abilities.lists)if(l.name==list)for(const auto& s:l.places)if(s&&s->number==number)all=s->all;
        return all?aims:aims&~0xC;
    };
    if(o.what>=0&&(o.command==magic||o.command==twoSpells))return spell(o.what,"magic",o.what);
    if(o.what>=0&&(o.command==summon||o.command==twoSummons))return book_.attacks.at(std::size_t(o.what+summonsFrom)).targets;
    if(o.what>=0&&o.command==skill)return book_.attacks.at(std::size_t(o.what+skillsFrom)).targets;
    int aims=o.command>=0&&o.command<int(book_.aims.size())?book_.aims[std::size_t(o.command)]:none8;
    if(aims==none8)aims=m.weapon.targets;
    for(const auto& c:m.worth.abilities.menu)if(c&&c->number==o.command&&c->all&&o.command!=flash)aims|=0xC;
    if(o.command==theft||o.command==mug)aims|=0x10;
    return aims;
}
Aims Fight::aims(std::size_t place,const Order& o) const {
    const int aims=targetsOf(place,o);
    Aims how;
    how.at=bit(int(place));
    if(!aims)return how;
    how.hand=aims&1;how.foes=aims&2;how.all=aims&4;how.either=(aims&0xC)==0xC;how.everybody=aims&0x40;how.lot=aims&0x80;
    auto& out=how.at;
    out=0;
    for(int i=0;i<placesAll;++i)if(i<partySize?f_[std::size_t(i)].who>=0:(aimable_&bit(i))!=0)out|=bit(i);
    if(aims&0x10)out&=aims&2?beastSide:partySide;
    if(aims&0x20&&aims&2)out&=front_|partySide;
    return how;
}
}
