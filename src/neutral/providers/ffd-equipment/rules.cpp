#include "rules.h"
#include <algorithm>
#include <tuple>

namespace seraph::neutral::ffdwear {
namespace {
const Item& of(const Items& all,int item){return all.at(std::size_t(item));}
bool weapon(int kind){return kind>=1&&kind<=thrown;}
int placeOf(int kind){return kind<firstHead?0:kind<firstBody?2:kind<accessory?3:kind==accessory?4:-1;}
int half(int v){return v>99?((v-100)>>1)+100:v;} // above 99 a point counts half
int sixteen(int v){return std::int16_t(v);}
}
bool holdsBoth(const Items& all,const Wearer& who,int item){
    const int marks=of(all,item).marks;
    return (marks&takesBoth)||(who.bothHands&&(marks&canTakeBoth));
}
bool open(const Items& all,const Wearer& who,const Worn& worn,int part){
    if(part<0||part>=parts||(who.fixed>>part&1U))return false;
    const int other=part<hands?worn[std::size_t(1-part)]:0;
    return !other||!holdsBoth(all,who,other);
}
bool mayWear(const Items& all,const Wearer& who,const Worn& worn,int part,int item,bool inBattle){
    if(item<1||std::size_t(item)>=all.size()||!open(all,who,worn,part))return false;
    const auto& it=of(all,item);
    if(it.jobs&&!(it.jobs>>(who.jobClass&31)>>1&1U))return false;
    if(it.kind<1||it.kind==thrown||(part<hands?placeOf(it.kind)!=0:placeOf(it.kind)!=part))return false;
    const int other=part<hands?worn[std::size_t(1-part)]:0,beside=other?of(all,other).kind:0;
    if(it.kind==shield){if(other&&beside==shield)return false;}
    else if(part<hands&&other){
        if((it.marks&takesBoth)&&(inBattle||(!who.twoWeapons&&beside!=shield)))return false; // outside battle the shield goes back to the bag
        if(weapon(beside)&&(!who.twoWeapons||(inBattle&&!(it.marks&oneInEach))))return false;
    }
    return it.jobs||(who.kinds>>((it.kind-1)&31)&1U);
}
Done wear(const Items& all,const Wearer& who,Worn& worn,Bag& bag,int part,int item){
    if(!mayWear(all,who,worn,part,item)||!bag.count(item))return Done::no;
    if(part<hands&&holdsBoth(all,who,item))if(int& other=worn[std::size_t(1-part)]){
        if(!bag.add(other))return Done::bagFull;
        other=0;
    }
    bag.take(item);
    int& here=worn[std::size_t(part)];
    if(here&&!bag.add(here)){bag.add(item);return Done::bagFull;}
    here=item;
    return Done::yes;
}
bool takeOff(const Items& all,Worn& worn,Bag& bag,int part){
    if(part<0||part>=parts)return false;
    int& here=worn[std::size_t(part)];
    if(!here||of(all,here).kind==keepsake||!bag.add(here))return false;
    here=0;
    return true;
}
bool canTakeAllOff(const Worn& worn,const Bag& bag){
    if(worn[0]>0&&worn[0]==worn[1]&&bag.count(worn[0])>mostOfOne-2)return false;
    return std::none_of(worn.begin(),worn.end(),[&](int item){return item>0&&bag.count(item)>mostOfOne-1;});
}
namespace {
void strip(const Wearer& who,Worn& worn,Bag& bag,int until){
    for(int part=0;part<until;++part)if(int& here=worn[std::size_t(part)];here>0&&!(who.fixed>>part&1U)){const int item=here;here=0;bag.add(item);}
}
}
bool takeAllOff(const Items&,const Wearer& who,Worn& worn,Bag& bag){
    if(!canTakeAllOff(worn,bag))return false;
    strip(who,worn,bag,parts);
    return true;
}
namespace {
enum {othersFirst=1,byKind=2,magicFirst=4}; // others: than weapons
}
int listOrder(int part,int order){
    constexpr std::array<int,3> forHands{0,othersFirst,byKind},else_{othersFirst,othersFirst|magicFirst,byKind};
    return (part<hands?forHands:else_).at(std::size_t(order));
}
// The original sorts three times, each time by the order before, a pair of numbers and the item's own; so it is one order by all of them.
void sort(std::vector<int>& items,int how,const Items& all){
    const auto key=[&](int item){
        const auto& it=of(all,item);
        const int group=((how&othersFirst)^int(!weapon(it.kind)))<<8|(how&byKind?it.kind:0);
        const int hard=-(it.strength[0]*256+it.strength[1]),magic=-(it.strength[2]*256+it.strength[3]);
        return how&magicFirst?std::tuple(group,magic,hard,item):std::tuple(group,hard,magic,item);
    };
    std::sort(items.begin(),items.end(),[&](int a,int b){return key(a)<key(b);});
}
bool strongest(const Items& all,const std::function<Wearer(const Worn&)>& again,Worn& worn,Bag& bag){
    if(std::any_of(worn.begin(),worn.end(),[&](int item){return item&&bag.count(item)>mostOfOne-1;}))return false;
    strip(again(worn),worn,bag,parts);
    const auto who=again(worn); // as they are now for all that follows
    const auto fixed=[&](int part){return (who.fixed>>part&1U)!=0;};
    const auto best=[&](int part,bool oneHanded){
        std::vector<int> can;
        for(const int item:bag.items())if(mayWear(all,who,worn,part,item)&&!(oneHanded&&(of(all,item).marks&takesBoth)))can.push_back(item);
        sort(can,part<hands?0:othersFirst,all);
        if(!can.empty())wear(all,who,worn,bag,part,can.front());
    };
    // The hand they use first; what is fixed is asked in the order of the two passes and not of the hands [as the original does].
    const auto fill=[&](bool oneHanded){for(int pass=0;pass<hands;++pass){const int part=who.leftHanded?1-pass:pass;if(!fixed(pass)&&!worn[std::size_t(part)])best(part,oneHanded);}};
    const auto sum=[&]{int many=0,strength=0;for(int part=0;part<hands;++part)if(const int item=worn[std::size_t(part)]){++many;strength+=of(all,item).strength[0];}return std::pair(many,strength);};
    fill(false);
    if(who.twoWeapons)if(const auto single=sum();single.first==1){ // it took both hands: are two for one hand each as good?
        const Worn before=worn;
        strip(who,worn,bag,hands);
        fill(true);
        if(const auto pair=sum();pair.first==1||single.second>pair.second*3/4){
            strip(who,worn,bag,hands);
            for(int part=0;part<hands;++part)if(!fixed(part)&&before[std::size_t(part)])wear(all,who,worn,bag,part,before[std::size_t(part)]);
        }
    }
    for(int part=hands;part<parts;++part)if(!fixed(part)&&!worn[std::size_t(part)])best(part,false);
    return true;
}
Totals totals(const std::array<int,5>& values,int level,const Wearer& who,const Worn& worn,const Items& all,std::uint32_t keepsOut,const std::array<int,32>& effects){
    Totals t;
    t.values=values;t.keepsOut=keepsOut;t.effects=effects;
    bool unarmed=true;
    std::array<std::array<int,3>,hands> says{}; // of each hand's weapon: elements, races, statuses
    for(int part=0;part<parts;++part){
        if(!worn[std::size_t(part)])continue;
        const auto& it=of(all,worn[std::size_t(part)]);
        const auto h=std::size_t(part);
        if(part<hands)t.hand[h].kind=it.kind;
        if(it.kind>=shield&&it.kind<=accessory){
            for(std::size_t k=0;k<4;++k)t.guards[k]+=it.strength[k];
            t.weakTo|=it.element;t.halves|=it.half;t.nothingFrom|=it.none;t.healedBy|=it.absorbed;t.guardsAgainst|=it.race;
            t.keepsOut|=std::uint32_t(sixteen(it.status));
        }else if(it.kind&&it.kind!=accessory+1&&it.kind!=keepsake){
            unarmed=false;
            if(part<hands){
                t.hand[h].attack=sixteen(it.strength[0]);t.hand[h].accuracy=sixteen(it.strength[1]);
                says[h]={it.element,it.race,it.status};
            }
        }
        for(std::size_t k=0;k<5;++k)t.values[k]=std::min(255,std::max(1,t.values[k]+it.lifts[k])); // item for item
        t.always|=it.always;
        if(it.effect>0&&it.effect<32){
            int& effect=t.effects[std::size_t(it.effect)];
            effect=(it.effect&~1)==26?std::max(effect,it.much):effect+it.much;
        }
    }
    int striking=0,accuracy=0;
    const int strength=half(t.values[0]),speed=half(t.values[1]);
    for(std::size_t h=0;h<hands;++h){
        auto& hand=t.hand[h];
        const int item=worn[h],other=worn[1-h];
        if(weapon(hand.kind)){
            hand.strikes=true;
            hand.attack=sixteen(hand.attack+(strength+level)/8+2);
            hand.accuracy=sixteen(hand.accuracy+(speed+level)/16);
            if(who.twoWeapons&&other){ // two weapons, each at three quarters
                const auto& there=of(all,other);
                if(weapon(there.kind)&&(of(all,item).marks&oneInEach)&&(there.marks&oneInEach))hand.attack=sixteen(hand.attack*3/4);
            }else if(who.bothHands&&!other&&(of(all,item).marks&canTakeBoth))hand.attack=sixteen(hand.attack*3/2); // one held in both
        }else if(unarmed&&int(h)==int(who.leftHanded)){
            hand.strikes=true;hand.kind=0;
            hand.attack=sixteen((strength+level)/8+2);
            hand.accuracy=sixteen((speed+level)/16+80);
        }
        hand.attack=std::max(0,hand.attack);hand.accuracy=std::max(0,hand.accuracy);
        if(!hand.strikes)continue;
        ++striking;
        accuracy+=hand.accuracy;t.attack+=hand.attack;
        t.hitsWith|=says[h][0];t.strongAgainst|=says[h][1];t.gives|=std::uint32_t(sixteen(says[h][2]));
    }
    t.accuracy=striking>1?accuracy/striking:accuracy;
    for(auto& v:t.guards)v=std::max(0,v);
    for(auto& v:t.values)v=std::min(255,v);
    return t;
}
int shownAttack(int attack,int strength,int level){return attack+level/4+half(strength)+3;}
}
