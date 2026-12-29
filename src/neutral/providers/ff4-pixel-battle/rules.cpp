// Equal, case for case, to FFSentinel tools/pr_rules.py (ff4_attack,
// ff4_magic, ff4_condition, ff4_adds, ff4_throw, ff4_steal, ff4_word,
// ff4_together) and tools/pr_rules_spoils.py (fallen_brings, shared), which
// are equal to the Steam program (Last.Battle.ClacExecuteFF4 and the plugs
// for rewards) on the bench, throw for throw.
#include "rules.h"
#include "../../core/provider.h"
#include <algorithm>
#include <stdexcept>

namespace seraph::neutral::ff4pixel {
namespace {
constexpr std::string_view me="ff4-pixel-battle";
// Statuses, as the program numbers their kinds.
enum {defends=1,fallen=5,blind=9,child=401,frog=402,cursed=406,berserk=410,gathers=421,paired=430,struckAlways=443,neverDodged=444};
enum {white=1,summon=9,darkness=14,aimed=18,twin=22}; // kinds of ability
enum {undead=4,slime=7};                              // kinds of monster
enum {gilContent=1};
bool in(const Numbers& list,int v){return std::find(list.begin(),list.end(),v)!=list.end();}
bool any(const Numbers& a,const Numbers& b){return std::any_of(a.begin(),a.end(),[&](int v){return in(b,v);});}
const int* of(const Pairs& list,int key){for(const auto& p:list)if(p.first==key)return &p.second;return nullptr;}
int many(int chance,int tries,const Throw& draw){int n=0;for(int i=0;i<tries;++i)n+=chance>draw(0,99);return n;}
int quarterMore(int v){return v*5/4;}
// The chance of a spell and that of its target to dodge.
std::pair<int,int> chances(const Caster& a,const Enchanted& b,const SpellRule& s,int intelligence){
    const int mind=a.monster?a.magic:s.kind==white?a.spirit:intelligence;
    int chance=std::min(255,s.accuracy+mind/2);
    if(in(a.statuses,blind))chance/=2;
    if(s.leads)chance=std::min(255,quarterMore(chance));
    int evasion=in(b.statuses,blind)?b.magicEvasion/2:b.magicEvasion;
    if(s.theyLead)evasion=quarterMore(evasion);
    return {chance,evasion};
}
}

BattleConstants BattleConstants::of(const Tables& t){
    const auto &key=reads(t,me,"game_constant_int","key_name"),&value=reads(t,me,"game_constant_int","value1");
    const auto number=[&](const std::string& name){
        for(std::size_t row=0;row<key.texts.size();++row)if(key.text(row)==name)return int(value.number(row));
        throw std::runtime_error("The module's table \"game_constant_int\" does not say "+name+".");
    };
    BattleConstants k;
    for(std::size_t i=0;i<3;++i)k.stealRates[i]=number("MONSTER_STEAL_RATE_"+std::to_string(i+1));
    for(std::size_t i=0;i<8;++i)k.dropRates[i]=number("MONSTER_DROP_RATE_"+std::to_string(i+1));
    return k;
}

Outcome strike(const Attacker& a,const Struck& b,const Blow& w,const Throw& draw){
    if(b.immune)return {};
    const auto half=[](int v){return v>=0x200?255:v/2;};
    int chance=std::min(255,w.chance?w.chance:a.accuracy);
    if(in(a.statuses,blind))chance=half(chance);
    const bool near=!w.reaches&&!w.jumps;
    if(near&&w.behind)chance=half(chance);
    if(w.leads)chance=std::min(255,quarterMore(chance));
    if(near&&w.theyBehind)chance=half(chance);
    const bool sure=in(a.statuses,struckAlways)||in(b.statuses,neverDodged);
    if(w.kind==aimed||sure)chance=100;
    const int hits=many(chance,std::max(1,a.blows),draw);
    int evasion=w.kind==aimed||sure?0:b.evasion;
    if(in(b.statuses,blind))evasion/=2;
    if(w.theyLead)evasion=quarterMore(evasion);
    const bool small=in(b.statuses,child)||in(b.statuses,frog);
    int defence=small?0:b.defence;
    const int landed=hits-many(evasion,std::max(1,small?0:b.dodges),draw);
    if(landed<1)return {};
    int attack=a.attack;
    if(w.kind==darkness){
        if(in(b.races,slime))return {};
        int damage=attack*a.blows/2+draw(0,attack+1);
        if(in(b.races,undead))damage/=4;
        return {std::max(0,damage),damage>0?Hit::hit:Hit::miss,1,{}};
    }
    if(in(a.statuses,berserk))attack=attack*3/2;
    if(w.jumps)attack*=2;
    if(in(a.statuses,gathers))attack*=w.bangles?3:2;
    if(in(a.statuses,cursed))attack/=2;
    if(!w.reaches&&w.theyBehind)defence*=2;
    if(in(b.statuses,cursed))defence/=2;
    bool critical=false;
    if(in(a.statuses,child)||in(a.statuses,frog))attack=1;
    else critical=a.critical*(a.monster?1:a.twoHanded?2:3)>draw(0,99);
    if(in(b.statuses,defends))defence*=2;
    if(in(b.statuses,gathers))defence/=w.theirBangles?3:2;
    if(small)attack*=2;
    int damage=attack+draw(0,std::min(255,attack/2)+1);
    // How the target stands to an element: 1 weak, 401 and 403 four times, 402 not at all, 2 and 4 half.
    const auto stands=[&](std::initializer_list<int> how){
        for(const auto& [element,v]:b.elements)if(std::find(how.begin(),how.end(),v)!=how.end()){
            if(a.monster?in(a.elements,element):std::any_of(a.weapons.begin(),a.weapons.end(),[e=element](const Weapon& x){return x.there&&in(x.elements,e);}))return true;
        }
        return false;
    };
    if(stands({1}))damage*=2;
    else if(stands({401,403}))damage*=4;
    else if(stands({402}))damage=0;
    else if(stands({2,4}))damage/=2;
    if(a.monster){if(any(a.races,b.races))damage/=2;}
    else if(std::any_of(a.weapons.begin(),a.weapons.end(),[&](const Weapon& x){return x.there&&any(x.races,b.races);}))damage*=4;
    if(critical){
        const auto own=[&](std::size_t hand){return a.weapons[hand].there?a.weapons[hand].attack:0;};
        if(a.monster)damage*=2;
        else if(a.twoHanded)damage+=a.luck+(own(0)+own(1))/2;
        else damage+=a.luck+(a.weapons[1].there?own(1):std::max(0,a.shield)); // the left hand's weapon, or what it holds up
    }
    Outcome out{int(std::clamp<std::int64_t>(std::int64_t(damage-defence)*landed,1,9999)),critical?Hit::critical:Hit::hit,landed,{}};
    if(!a.monster)for(const auto& x:a.weapons)if(x.there)for(const auto& [status,weight]:x.adds)
        if(!in(b.withstands,status)&&weight>draw(0,101))out.statuses.push_back(status);
    return out;
}

Outcome cast(const Caster& a,const Enchanted& b,const SpellRule& s,const Throw& draw){
    if(b.immune)return {};
    int own=a.intelligence;
    if(s.kind==twin)for(const int more:a.partners)own+=more;
    auto [chance,evasion]=chances(a,b,s,own);
    const int source=a.monster?a.magic:s.kind==white?a.spirit:own;
    const bool sure=in(a.statuses,struckAlways)||in(b.statuses,neverDodged);
    if(sure){chance=100;evasion=0;}
    const int hits=many(chance,s.worn?1:s.item?8:source/4+1,draw);
    const int dodged=many(evasion,std::max(1,b.party&&!in(b.statuses,frog)?b.guards:0),draw);
    const bool same=a.monster==!b.party; // of one side
    int landed=same?hits:hits-dodged;
    if(landed<=0)return {};
    if(s.fixed==2)return {std::min(9999,s.base),Hit::hit,landed,{}};
    std::int64_t damage=s.base;
    if(s.fixed!=1){damage*=s.kind==summon?8:4;damage+=draw(0,int(damage/2)+1);}
    const int* found=of(b.elements,s.element);
    const int how=found?*found:0;
    const bool absorbed=how==4||how==403;
    if(how==402)damage=0;
    else if(how==2)damage/=2;
    else if(how==401)damage*=4;
    else if(how==1)damage*=2;
    else if(how==3)return {};
    if(!same&&s.fixed!=1)damage-=b.magicDefence;
    if(s.fixed==1)landed=std::min(landed,1);
    std::int64_t total=std::min<std::int64_t>(0xFFFF,std::min<std::int64_t>(0xFFFF,damage)*landed);
    if(s.reach!=2&&s.reach!=4)total/=s.targets;
    total=std::clamp<std::int64_t>(total,1,9999);
    return {int(absorbed?-total:total),Hit::hit,landed,{}};
}
bool lays(const Caster& a,const Enchanted& b,const SpellRule& s,const Throw& draw){
    const auto [chance,evasion]=chances(a,b,s,a.intelligence);
    const int hits=many(chance,s.item&&!s.worn?8:1,draw);
    int dodged=b.party?many(evasion,1,draw):0; // a monster does not dodge
    if(a.monster==!b.party)dodged=0;           // one's own side: the dodge is thrown and does not count
    return hits>dodged;
}
bool blowLays(int withstands,int magicDefence,int damage,const Throw& draw){
    int chance=std::max(0,(withstands==1?0:100)-magicDefence);
    if(!damage)++chance;
    return chance>=draw(0,201);
}
int thrown(int level,int attack,const Throw& draw){return std::min(9999,level*attack+draw(0,99));}
Theft steal(const BattleConstants& k,int level,int theirLevel,int mostHp,const Throw& draw){
    int chance=(level-theirLevel)*4;
    chance=std::min(95,chance>=0?chance:5);
    if(chance>=draw(0,101)){
        int sum=0;
        for(const int rate:k.stealRates)sum+=rate;
        const int number=draw(0,sum);
        int reached=0;
        for(std::size_t i=0;i<k.stealRates.size();++i)if(number<(reached+=k.stealRates[i]))return {0,int(i)+1,Hit::hit};
        return {0,1,Hit::hit};
    }
    if(draw(0,101)<10)return {}; // nothing taken, and nobody noticed
    const int part=mostHp/256;
    return {part>=32?514:part>=16?258:part>=2?2:4,0,Hit::miss};
}
Outcome kick(int attack,int blows,int defence,const Throw& draw){
    const int blow=attack*blows/4+draw(0,attack+1);
    return {std::max(1,(2*blow-blows*defence)/2),Hit::hit,0,{}}; // the kicker's own number of blows, for the defence as well
}
Outcome oneOf(const Pairs& group,const Pairs& withstands,const Throw& draw){
    int sum=0,reached=0;
    for(const auto& g:group)sum+=g.second;
    if(group.empty())return {};
    const int number=draw(0,sum);
    for(const auto& [status,weight]:group)if(number<(reached+=weight)){
        const int* against=of(withstands,status);
        if(against&&*against==1)return {};
        return {0,Hit::hit,0,{status}};
    }
    return {};
}
int together(const Numbers& statuses,const std::vector<Partner>& party,const Pairing& m,const Throw& draw){
    if(!m.free||m.rows.empty())return 0;
    std::vector<Partner> two;
    for(const auto& p:party)if(p.paired)two.push_back(p);
    if(two.size()<2)return two.empty()?0:m.otherwise;
    int mine=0;
    for(const auto& row:m.rows){ // the first group, in the order of the rows, for which the caster bears a status
        const auto needs=std::find_if(m.needs.begin(),m.needs.end(),[&](const auto& n){return n.first==row.group;});
        if(needs!=m.needs.end()&&any(needs->second,statuses)){mine=row.group;break;}
    }
    int sum=0,reached=0,found=0;
    for(const auto& row:m.rows)if(row.group==mine)sum+=row.weight;
    const int number=draw(0,sum);
    for(const auto& row:m.rows)if(row.group==mine&&number<(reached+=row.weight)){found=row.ability;break;}
    const int* cost=of(m.costs,found);
    if(std::any_of(two.begin(),two.end(),[&](const Partner& p){return p.mp<(cost?*cost:0);}))return m.otherwise;
    return found?found:m.otherwise;
}

Spoils spoils(const BattleConstants& k,const std::vector<Fallen>& all,bool noGil,int stolen,const Throw& draw){
    Spoils out;
    int sum=0;
    for(const int rate:k.dropRates)sum+=rate;
    for(const auto& foe:all){ // one throw for each monster, one of its eight places at most
        if(!(draw(0,100)<foe.dropRate))continue;
        int left=draw(0,sum);
        std::size_t place=7;
        for(std::size_t i=0;i<8;++i)if((left-=k.dropRates[i])<0){place=i;break;}
        const auto [content,count]=foe.drops[place];
        const auto there=std::find_if(out.things.begin(),out.things.end(),[c=content](const auto& t){return t.first==c;});
        if(content!=gilContent&&there!=out.things.end())there->second+=count;
        else if(content)out.things.push_back({content,count}); // money is kept apart, monster by monster
    }
    for(const auto& foe:all){out.experience+=foe.experience;if(!noGil)out.gil+=foe.gil;}
    if(!noGil)out.gil+=stolen;
    for(const auto& [content,count]:out.things)if(content==gilContent)out.money+=count;
    return out;
}
int shareOf(int experience,int standing){return experience/std::max(1,standing);}
}
