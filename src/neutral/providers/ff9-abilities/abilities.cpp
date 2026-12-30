// Final Fantasy IX: abilities. What is worn teaches them; with the points of
// battles they are learnt for good. Those that act are the lists of the
// commands; those that help are set, and magic stones pay for them.
//
// Equal, case for case, to FFSentinel tools/ff9_use.py (Menus: known, state,
// switch, changed), read from the menu of abilities and equipment (0/51:
// 801EF900, 801F0CC4, 801EFE2C, 801F26C4), and to tools/ff9_rules.py
// (Rules.wear, learn), read from 80032E84 and 0/101 (801F1A04).
#include "abilities.h"
#include <algorithm>
#include <array>
#include <stdexcept>

namespace seraph::neutral {
namespace {
constexpr std::string_view me="ff9-abilities";
constexpr std::size_t perSet=48;
constexpr int firstSupport=192;            // abilities from here on help, those before act
constexpr int eidolon=4;                   // of an action's `use`
constexpr int hpTenth=0xC5,hpFifth=0xC6,mpTenth=0xC7,mpFifth=0xC8;
constexpr std::array<int,4> always{1,14,4,7}; // attack; item; to either side: defend, change [MEDIUM: as the game is played]
constexpr int listed=1;                    // of a command's `kind`: it opens a list of actions

class Ff9Abilities final:public Provider,public AbilitiesDoor {
public:
    explicit Ff9Abilities(const Tables& t):
        teaches_(reads(t,me,"items","teaches")),ability_(reads(t,me,"ability_points","ability")),need_(reads(t,me,"ability_points","points")),
        cost_(reads(t,me,"support","stones")),mp_(reads(t,me,"actions","mp")),use_(reads(t,me,"actions","use")),aim_(reads(t,me,"actions","aim")),
        kind_(reads(t,me,"commands","kind")),many_(reads(t,me,"commands","many")),first_(reads(t,me,"commands","first")),name_(reads(t,me,"commands","name")),
        action_(reads(t,me,"command_lists","action")),two_(reads(t,me,"command_sets","commands")),learns_(reads(t,me,"characters","learns")),set_(reads(t,me,"starting_characters","set")){
        const auto wrong=[](const std::string& what){throw std::runtime_error("The module's table "+what+".");};
        dear_=t.table("new_game").rows>0&&reads(t,me,"new_game","eidolons_cost_more").number(0)!=0;
        if(t.table("starting_characters").rows<t.table("characters").rows)wrong("\"starting_characters\" has fewer rows than \"characters\"");
        for(std::size_t row=0;row<t.table("starting_characters").rows;++row){
            const auto set=std::size_t(set_.number(row));
            if((set+1)*perSet>t.table("ability_points").rows||set>=t.table("command_sets").rows)wrong("\"starting_characters\" names a set of commands that is not there");
            if(two_.listSize(set)!=2)wrong("\"command_sets\" has a row that is not two commands");
            for(std::size_t k=0;k<2;++k)if(std::size_t(two_.listValue(set,k))>=t.table("commands").rows)wrong("\"command_sets\" names a command that is not there");
        }
        for(std::size_t row=0;row<t.table("ability_points").rows;++row)if(const auto a=ability_.number(row);std::size_t(a)>=(a<firstSupport?t.table("actions").rows:firstSupport+t.table("support").rows))
            wrong("\"ability_points\" names an ability that is not there");
        for(std::size_t row=0;row<t.table("commands").rows;++row)if(kind_.number(row)==listed&&std::size_t(first_.number(row)+many_.number(row))>t.table("command_lists").rows)
            wrong("\"commands\" has a list that runs over \"command_lists\"");
        for(std::size_t row=0;row<t.table("command_lists").rows;++row)if(std::size_t(action_.number(row))>=t.table("actions").rows)wrong("\"command_lists\" names an action that is not there");
        for(const int command:always)if(std::size_t(command)>=t.table("commands").rows)wrong("\"commands\" has too few rows");
    }
    void bind(const ValueList& values) override {
        hp_=std::size_t(values.need("hp",me));points_=std::size_t(values.need("mp",me));stones_=std::size_t(values.need("magic_stones",me));
    }
    void stage(const Character& c,Stage& s) const override {
        auto& a=s.abilities;
        a.commands="commands";
        const auto set=setOf(c);
        const std::array<int,6> menu{always[0],int(two_.listValue(set,0)),int(two_.listValue(set,1)),always[1],always[2],always[3]};
        for(const int command:menu){
            a.menu.push_back(command?std::optional<Command>(Command{command}):std::nullopt);
            if(!command||kind_.number(std::size_t(command))!=listed)continue;
            SpellList list;list.command=command;
            list.name=std::string(name_.text(std::size_t(command)));list.table="actions";
            for(int k=0;k<int(many_.number(std::size_t(command)));++k){
                const int action=int(action_.number(std::size_t(first_.number(std::size_t(command))+k)));
                if(!here(c,action)){list.places.push_back(std::nullopt);continue;}
                Spell spell;
                spell.number=action;spell.targets=int(aim_.number(std::size_t(action))&0xFF);
                spell.cost=int(mp_.number(std::size_t(action)))<<(dear_&&(use_.number(std::size_t(action))&eidolon)?2:0); // while the story has it so, eidolons cost four times as much (801F1018)
                spell.all=(spell.targets&15)>=3&&(spell.targets&15)<=5;
                list.places.push_back(spell);
            }
            a.lists.push_back(std::move(list));
        }
        for(std::size_t place=0;place<perSet;++place)if(c.chosen[place])a.support.push_back(abilityAt(c,place));
    }
    void settle(const Character& c,const Stage&,Worth& w) const override { // one on the other, in this order (80032E84)
        const auto has=[&](int ability){for(std::size_t place=0;place<perSet;++place)if(c.chosen[place]&&abilityAt(c,place)==ability)return true;return false;};
        int &hp=w.values[hp_],&mp=w.values[points_];
        if(has(hpTenth))hp+=hp/10;
        if(has(hpFifth))hp+=hp/5;
        if(has(mpTenth))mp+=mp/10;
        if(has(mpFifth))mp+=mp/5;
        hp=std::min(hp,9999);mp=std::min(mp,999);
    }
    const AbilitiesDoor* learning() const override {return this;}

    std::size_t most() const override {return perSet;}
    std::vector<std::pair<int,OwnAbility>> list(const Character& c) const override {
        std::vector<std::pair<int,OwnAbility>> out;
        for(std::size_t place=0;place<perSet;++place){
            const int ability=abilityAt(c,place);
            if(!ability)continue;
            OwnAbility l;
            l.number=ability;l.settable=ability>=firstSupport;
            l.table=l.settable?"support":"actions";l.row=l.settable?ability-firstSupport:ability;
            l.need=needAt(c,place);l.points=c.learned[place];l.learnt=learnt(c,place);l.given=givers(c,ability);
            l.set=c.chosen[place];l.cost=l.settable?int(cost_.number(std::size_t(l.row))):0;
            out.push_back({int(place),std::move(l)});
        }
        return out;
    }
    std::string_view gathers() const override {return "AP";}
    std::string_view currency() const override {return "magic_stones";}
    int left(const Character& c,const Worth& w) const override {
        int free=w.values[stones_];
        for(std::size_t place=0;place<perSet;++place)if(c.chosen[place])free-=cost(c,place);
        return free;
    }
    std::string turn(Character& c,int which,const Worth& w) const override {
        const auto place=std::size_t(which);
        if(which<0||place>=perSet||abilityAt(c,place)<firstSupport)return "That is not an ability to be set.";
        if(c.chosen[place]){c.chosen[place]=false;return {};}
        if(!here(c,abilityAt(c,place)))return "It is not learnt, and nothing worn gives it.";
        if(cost(c,place)>left(c,w))return "There are not enough magic stones.";
        c.chosen[place]=true;
        return {};
    }
    void changed(Character& c) const override {
        if(!learns(c))return;
        for(std::size_t place=0;place<perSet;++place)
            if(c.chosen[place]&&givers(c,abilityAt(c,place)).empty()&&c.learned[place]<needAt(c,place))c.chosen[place]=false;
    }
    std::vector<int> gain(Character& c,int points) const override { // each thing worn gives them for itself: two that teach the same teach it twice as fast
        std::vector<int> out;
        for(const int item:c.worn)if(item>=0)for(std::size_t k=0;k<teaches_.listSize(std::size_t(item));++k){
            const int ability=int(teaches_.listValue(std::size_t(item),k));
            if(!ability)continue;
            for(std::size_t place=0;place<perSet;++place)if(abilityAt(c,place)==ability){
                const int need=needAt(c,place);
                if(c.learned[place]<need){
                    c.learned[place]=std::min(need,c.learned[place]+points);
                    if(c.learned[place]==need)out.push_back(int(place));
                }
                break;
            }
        }
        return out;
    }
private:
    std::size_t setOf(const Character& c) const {return std::size_t(set_.number(std::size_t(c.row)));}
    int abilityAt(const Character& c,std::size_t place) const {return int(ability_.number(setOf(c)*perSet+place));}
    int needAt(const Character& c,std::size_t place) const {return int(need_.number(setOf(c)*perSet+place));}
    int cost(const Character& c,std::size_t place) const {const int ability=abilityAt(c,place);return ability<firstSupport?0:int(cost_.number(std::size_t(ability-firstSupport)));}
    bool learns(const Character& c) const {return learns_.number(std::size_t(c.row))!=0;}
    bool learnt(const Character& c,std::size_t place) const {return !learns(c)||(c.learned[place]!=0&&c.learned[place]>=needAt(c,place));} // who gathers no points can do all of their list
    std::vector<std::size_t> givers(const Character& c,int ability) const {
        std::vector<std::size_t> out;
        for(std::size_t place=0;place<c.worn.size();++place)if(c.worn[place]>=0)
            for(std::size_t k=0;k<teaches_.listSize(std::size_t(c.worn[place]));++k)if(int(teaches_.listValue(std::size_t(c.worn[place]),k))==ability){out.push_back(place);break;}
        return out;
    }
    bool here(const Character& c,int ability) const { // something worn gives it, or it is of the character's own list and learnt
        if(!givers(c,ability).empty())return true;
        for(std::size_t place=0;place<perSet;++place)if(abilityAt(c,place)==ability)return learnt(c,place);
        return false;
    }
    const Column &teaches_,&ability_,&need_,&cost_,&mp_,&use_,&aim_,&kind_,&many_,&first_,&name_,&action_,&two_,&learns_,&set_;
    bool dear_=false;
    std::size_t hp_=0,points_=0,stones_=0;
};
}
std::unique_ptr<Provider> makeFf9Abilities(const Tables& tables){return std::make_unique<Ff9Abilities>(tables);}
}
