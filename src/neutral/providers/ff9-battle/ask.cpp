// What the player can order, and at whom.
#include "fight.h"
#include <algorithm>

namespace seraph::neutral::ff9 {
using namespace status;
namespace {
constexpr int aList=1,things=2,throws=3; // the kinds of a command
}

Standing Fight::at(std::size_t place) const {
    Standing s;
    const auto& u=f.at(place);
    s.foe=place>=std::size_t(partySize);
    s.there=u.here&&!u.hidden;
    if(u.who<0)return s;
    if(u.ours){s.character=u.who;}else{s.monster=u.who;s.name=book_.beasts[std::size_t(u.who)].name;}
    s.down=(u.now&dead)||!u.hp;
    s.level=u.level;s.hp=u.hp;s.hpMost=u.hpMost;s.mp=u.mp;s.mpMost=u.mpMost;s.statuses=u.now|u.always;
    if(!u.ours&&beast_[place]->scriptEnds()&&s.hpMost>10000){s.hpMost-=10000;s.hp=std::max(0LL,s.hp-10000);} // it seems to have as much
    s.backRow=u.ours&&u.row==0;s.ready=u.ready;
    s.gauge=int(static_cast<long long>(u.gauge)*1000/std::max(1,doors_.time->full({u.speed,u.ours,u.now})));
    s.limit=doors_.trance?u.trance*1000/doors_.trance->full():0;
    if(s.foe){s.across=std::clamp(spots_[place].x*1000/1500,-1000,1000);s.away=std::clamp(spots_[place].z*1000/2000,0,1000);}
    static constexpr std::array<const char*,32> said{"Petrified","Venom","Virus","Silence","Darkness","Trouble","Zombie",nullptr,nullptr,nullptr,"Confused","Berserk","Stop","Auto-Life","Trance","Defending",
        "Poison","Asleep","Regen","Haste","Slow","Float","Shell","Protect","Heat","Freeze","Vanish","Doom","Mini","Reflect","In the air","Turning to stone"};
    for(int i=0;i<32;++i)if(s.statuses>>i&1&&said[std::size_t(i)])s.ailments.emplace_back(said[std::size_t(i)]);
    return s;
}

// ---- the menu
std::array<int,2> Fight::commandsOf(int place) const { // in Trance others stand there
    const auto& u=f[std::size_t(place)];
    const auto set=std::size_t(book_.setOf.at(std::size_t(u.who)));
    return u.now&trance?book_.inTrance[set].commands:book_.own[set].commands;
}
const Abilities& Fight::abilities(std::size_t place) const {
    auto& a=shownAbilities_.at(place);
    a=worths_[place].abilities;
    a.menu.clear();a.columns=1;
    if(f[place].who<0)return a;
    a.menu.push_back(Command{command::attack});
    for(const int n:commandsOf(int(place)))a.menu.push_back(n?std::optional<Command>(Command{n}):std::nullopt);
    a.menu.push_back(Command{command::item});
    return a;
}
std::vector<Command> Fight::besides(std::size_t) const {return {Command{command::defend},Command{command::change}};}
const Action* Fight::actionOf(int number,int what) const {
    if(number<=0||std::size_t(number)>=book_.commands.size())return nullptr;
    const Kind& kind=book_.commands[std::size_t(number)];
    if(kind.kind==things)return nullptr;
    const int row=kind.kind==throws?190:kind.kind==aList?what:kind.first;
    return row>=0&&std::size_t(row)<book_.actions.size()?&book_.actions[std::size_t(row)]:nullptr;
}
std::vector<Choice> Fight::choices(std::size_t place,const Order& o) const {
    std::vector<Choice> out;
    if(o.command<=0||std::size_t(o.command)>=book_.commands.size())return out;
    const Kind& kind=book_.commands[std::size_t(o.command)];
    const auto& u=f.at(place);
    const bool again=twice(place,o)&&o.what>=0; // the second of two
    if(kind.kind==things||kind.kind==throws){
        for(int i=kind.kind==things?Book::firstThing:0;i<(kind.kind==things?Book::nothing:88);++i){
            const int held=stock[std::size_t(i)]-kept_[std::size_t(i)]-(again&&i==o.what);
            if(held<=0||std::size_t(i)>=book_.things.size()||book_.things[std::size_t(i)].empty())continue;
            Choice c;c.number=i;c.name=book_.things[std::size_t(i)];c.help=book_.thingHelps[std::size_t(i)];c.held=held;
            c.can=kind.kind==throws||book_.effects[std::size_t(i-Book::firstThing)].rule!=0;
            out.push_back(std::move(c));
        }
        return out;
    }
    if(kind.kind!=aList)return out;
    // What Trance puts in a command's place has a list beside the command's own: who can do the one can do the other.
    const auto now=commandsOf(int(place));
    const auto& own9=book_.own[std::size_t(book_.setOf.at(std::size_t(u.who)))].commands;
    int asked=o.command;
    for(std::size_t i=0;i<2;++i)if(now[i]==o.command)asked=own9[i];
    const SpellList* known=nullptr;
    for(const auto& l:worths_[place].abilities.lists)if(l.command==asked)known=&l;
    if(!known)return out;
    int left=u.mp;
    if(again)if(const auto* first=actionOf(o.command,o.what))left-=costOf(int(place),*first);
    for(int k=0;k<kind.many&&std::size_t(k)<known->places.size();++k){
        if(!known->places[std::size_t(k)])continue;
        const int action=book_.lists[std::size_t(kind.first+k)];
        const Action& row=book_.actions[std::size_t(action)];
        if(row.name.empty()||row.name=="None")continue;
        Choice c;c.number=action;c.name=row.name;c.help=row.help;c.cost=costOf(int(place),row);
        c.can=c.cost<=left&&!(u.now&silence&&row.how&2);
        out.push_back(std::move(c));
    }
    return out;
}
bool Fight::twice(std::size_t,const Order& o) const {return o.command==command::twoWhite||o.command==command::twoBlack;}
bool Fight::can(std::size_t place,const Command& c) const {
    if(c.number<=0||std::size_t(c.number)>=book_.commands.size())return false;
    if(book_.commands[std::size_t(c.number)].kind==0)return true;
    Order o;o.who=int(place);o.command=c.number;
    return !choices(place,o).empty();
}
std::string Fight::called(std::size_t,const Order& o) const {
    if(o.command<=0||std::size_t(o.command)>=book_.commands.size())return {};
    if(o.what<0)return book_.commands[std::size_t(o.command)].name;
    const int kind=book_.commands[std::size_t(o.command)].kind;
    if(kind==things||kind==throws)return std::size_t(o.what)<book_.things.size()?book_.things[std::size_t(o.what)]:std::string{};
    const auto* a=actionOf(o.command,o.what);
    return a?a->name:std::string{};
}
std::string Fight::help(std::size_t,const Command& c) const {return c.number>0&&std::size_t(c.number)<book_.commands.size()?book_.commands[std::size_t(c.number)].help:std::string{};}

// ---- at whom
Aims Fight::aims(std::size_t place,const Order& o) const {
    Aims a;
    if(o.command<=0||std::size_t(o.command)>=book_.commands.size())return a;
    const Kind& kind=book_.commands[std::size_t(o.command)];
    std::uint32_t word=0;
    if(kind.kind==things){if(o.what<Book::firstThing||o.what>=Book::nothing)return a;word=book_.effects[std::size_t(o.what-Book::firstThing)].aim;}
    else if(const auto* row=actionOf(o.command,o.what))word=row->aim;
    const int whom=int(word&15);
    const bool oursFirst=(word>>4&1)!=0;
    std::uint32_t us=0,them=0;
    for(int i=0;i<placesAll;++i){const auto& u=f[std::size_t(i)];if(!u.here||!u.aimable)continue;if(u.ours)us|=bit(i);else if(!(u.now&dead))them|=bit(i);} // the hand finds the fallen of us, too
    switch(whom){
    case 1:a.hand=true;a.at=us;break;
    case 2:a.hand=true;a.at=them;a.foes=true;break;
    case 4:a.hand=a.either=true;a.at=us;break;
    case 5:a.hand=a.either=true;a.at=them;a.foes=true;break;
    case 3:a.hand=a.either=true;a.at=us|them;a.foes=!oursFirst;break;
    case 7:case 10:a.at=us;a.all=true;break;
    case 8:case 11:a.at=them;a.all=true;a.foes=true;break;
    case 6:case 9:case 12:a.at=us|them;a.all=a.everybody=true;break;
    case 13:a.at=bit(int(place));break;
    case 14:case 15:a.at=bit(int(place));break;
    default:a.hand=true;a.at=us|them;a.foes=!oursFirst;break;
    }
    return a;
}
bool Fight::order(const Order& o){
    if(o.who<0||o.who>=partySize)return false;
    const auto place=std::size_t(o.who);
    auto& u=f[place];
    if(!u.ready||state_!=4||o.command<=0||std::size_t(o.command)>=book_.commands.size())return false;
    const Kind& kind=book_.commands[std::size_t(o.command)];
    const auto fits=[&](int what,const Order& asked){
        if(kind.kind==0)return true;
        const auto all=choices(place,asked);
        return std::any_of(all.begin(),all.end(),[&](const Choice& c){return c.number==what&&c.can;});
    };
    const auto mine=commandsOf(o.who);
    if(o.command!=command::attack&&o.command!=command::item&&o.command!=command::defend&&o.command!=command::change&&o.command!=mine[0]&&o.command!=mine[1])return false;
    Order first=o;first.what=-1;
    if(!fits(o.what,first))return false;
    const bool two=twice(place,o)&&o.second>=0;
    if(two){first.what=o.what;if(!fits(o.second,first))return false;}
    const auto give=[&](int which,int what,std::uint32_t at){
        Order one;one.who=o.who;one.command=o.command;one.what=what;
        const Aims how=aims(place,one);
        if(!at)at=how.at;
        const bool spread=how.all||bitsOf(at)>1;
        const int number=kind.kind==0?kind.first:what;
        gives(o.who,which==second,o.command,number,at,spread);
    };
    give(own,o.what,o.at);
    if(two)give(second,o.second,o.secondAt);
    return true;
}
void Fight::gives(int place,bool secondOfTwo,int number,int what,std::uint32_t at,bool spread){
    auto& u=f[std::size_t(place)];
    u.ready=false;u.waiting=true;drop(ready_,place);
    if(number==command::item||number==command::thrown)++kept_[std::size_t(what&255)];
    put(place,secondOfTwo?second:own,number,what,at,spread);
}
}
