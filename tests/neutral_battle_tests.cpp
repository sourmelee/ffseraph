// Battles of a module fought by lot through the core's own interface
// (core/battle.h), as a screen does it: whoever is ready gets an order from
// what is offered. Nothing of one game stands here.
//
//   seraph_neutral_battle_tests MODULE_FOLDER [HOW_MANY [SEED]]
//
// What is offered must be taken, what is not must be refused; nobody has
// more than their most; a battle ends, leaves the game sound, and goes the
// same way again with the same throws.
#include "neutral/core/battle.h"
#include "neutral/module.h"
#include "neutral/rules.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <map>
#include <random>
#include <stdexcept>

using namespace seraph::neutral;
namespace {
void check(bool ok,const std::string& what){if(!ok)throw std::runtime_error(what);}
struct Fought {std::uint64_t sum=1469598103934665603ull;Battle::End end=Battle::End::no;int orders=0,pictures=0;std::map<int,int> commands;std::string named;};
class Player {
public:
    Player(const Rules& rules,unsigned seed):rules_(rules),lot_(seed){}
    Fought fight(Game& game,std::size_t number){
        Fought out;
        const auto note=[&](long long v){out.sum=(out.sum^std::uint64_t(v))*1099511628211ull;};
        const auto battle=rules_.fight(game,number,int(any(256)));
        const bool runs=!any(4);
        long long quiet=0;
        for(;battle->end()==Battle::End::no&&out.pictures<60000;++out.pictures){
            battle->tick(runs&&out.pictures>600);
            for(int deeds=0;deeds<200&&battle->act();++deeds){
                for(const auto& h:battle->take()){
                    note(int(h.kind));note(h.who);note(h.whom);note(h.command);note(h.what);note(h.at);note(h.number);
                    check(h.who<int(battle->places())&&h.whom<int(battle->places()),"something happens to somebody who stands there");
                    if(h.kind==Happening::Kind::acts&&!h.text.empty())out.named=h.text;
                }
                sound(*battle);
                if(battle->end()!=Battle::End::no)break;
            }
            const auto ready=battle->ready();
            if(ready.empty()||battle->end()!=Battle::End::no){if(++quiet==20000)break;continue;} // two who are confused can go on for ever
            quiet=0;
            if(any(3))continue; // the player takes their time
            const int who=ready[any(ready.size())];
            if(const auto o=chosen(*battle,who)){
                check(battle->order(*o),"what is offered is taken: "+battle->called(std::size_t(who),*o));
                ++out.orders;++out.commands[o->command];note(o->command);note(o->what);note(o->at);
                Order again=*o;
                const auto now=battle->ready();
                if(std::find(now.begin(),now.end(),who)==now.end())check(!battle->order(again),"one order for a full gauge");
            }
        }
        out.end=battle->end();
        if(out.end==Battle::End::no){ // a battle nobody wins by lot
            bool can=false;
            for(std::size_t i=0;i<battle->places();++i)if(const auto s=battle->at(i);s.there&&!s.down)can=true;
            check(can,"somebody still stands"+standing(*battle));
            return out;
        }
        check(!battle->act()&&battle->ready().empty(),"when it is over it is over");
        const auto before=game;
        const auto got=battle->settle(game);
        note(got.experience);note(got.points);note(got.gil);for(const int t:got.items)note(t);
        if(out.end!=Battle::End::won)check(!got.experience&&!got.gil&&got.items.empty(),"only who wins gets something");
        for(const auto& grown:got.grown)check(grown.to>=grown.from,"nobody falls to a lower level");
        for(std::size_t i=0;i<game.characters.size();++i){
            const auto& c=game.characters[i];
            const auto w=rules_.worth(game,int(i));
            check(c.hp>=0&&c.mp>=0&&c.level>=before.characters[i].level&&c.experience>=before.characters[i].experience,"the characters are sound");
            note(c.hp);note(c.mp);note(c.level);note(c.experience);(void)w;
        }
        const auto twice=battle->settle(game);
        check(!twice.experience&&!twice.gil&&twice.items.empty()&&twice.grown.empty(),"what it brings is given once");
        return out;
    }
    std::size_t any(std::size_t n){return n?std::size_t(lot_()%n):0;}
private:
    void sound(const Battle& b){
        for(std::size_t i=0;i<b.places();++i){
            const auto s=b.at(i);
            if(!s.there)continue;
            check(s.hp>=0&&s.hp<=s.hpMost&&s.mp>=0&&s.gauge>=0&&s.gauge<=1000&&s.limit>=0&&s.limit<=1000,"nobody has more than their most");
            check(s.foe?s.monster>=0&&!s.name.empty():s.character>=0,"who stands there is somebody");
        }
    }
    static std::string standing(const Battle& b){
        std::string out;
        for(std::size_t i=0;i<b.places();++i)if(const auto s=b.at(i);s.there)out+="\n    "+std::to_string(i)+" "+s.name+": HP "+std::to_string(s.hp)+"/"+std::to_string(s.hpMost)+", gauge "+std::to_string(s.gauge)+", statuses "+std::to_string(s.statuses);
        return out;
    }
    std::optional<Order> chosen(const Battle& b,int who){
        const auto place=std::size_t(who);
        const auto menu=b.abilities(place).menu;
        std::vector<Command> can;
        for(const auto& c:menu)if(c&&b.can(place,*c))can.push_back(*c);
        if(can.empty()||!any(8))for(const auto& c:b.besides(place))if(b.can(place,c))can.push_back(c);
        if(can.empty()){std::string why="nothing is left to do for "+std::to_string(who)+":";for(const auto& c:menu)if(c)why+=" "+std::to_string(c->number);throw std::runtime_error(why+standing(b));}
        const auto c=can[any(can.size())];
        Order o;o.who=who;o.command=c.number;
        check(!b.called(place,o).empty(),"a command has a name");
        const auto pick=[&](int& to){
            std::vector<int> may;
            for(const auto& line:b.choices(place,o)){check(!line.name.empty(),"a line has a name");if(line.can)may.push_back(line.number);}
            if(may.empty())return false;
            to=may[any(may.size())];
            return true;
        };
        const bool opens=!b.choices(place,o).empty();
        if(opens&&!pick(o.what))return std::nullopt;
        if(const auto most=b.sum(place,o))o.what=int(1+any(std::size_t(most)));
        o.at=aimed(b,place,o);
        if(!o.at)return std::nullopt; // the only one there was is out of sight just now
        if(opens&&b.twice(place,o)){
            int second=-1;
            if(pick(second)){Order next=o;next.what=second;o.second=second;o.secondAt=aimed(b,place,next);}
        }
        for(const auto& wheel:b.wheels(place,o))o.stops.push_back(int(any(wheel.faces.size())));
        return o;
    }
    std::uint32_t aimed(const Battle& b,std::size_t place,const Order& o){
        const auto all=b.aims(place,o).at;
        if(!all)for(std::size_t i=0;i<b.places();++i)if(const auto s=b.at(i);s.there&&s.foe&&!s.down)throw std::runtime_error("it can be aimed at nobody: "+b.called(place,o)+standing(b));
        std::vector<std::uint32_t> each;
        for(std::uint32_t k=0;k<32;++k)if(all>>k&1)each.push_back(1u<<k);
        return each.empty()?0:each[any(each.size())];
    }
    const Rules& rules_;
    std::mt19937 lot_;
};
void outfit(const Rules& rules,Game& game,Player& lot){
    rules.everything(game);
    for(std::size_t i=0;i<game.characters.size();++i)rules.join(game,int(i));
    std::vector<int> all;
    for(std::size_t i=0;i<game.characters.size();++i)all.push_back(int(i));
    for(auto& who:game.party){who=-1;if(!all.empty()){const auto k=lot.any(all.size());who=all[k];all.erase(all.begin()+long(k));}}
    for(const int who:game.party)if(who>=0){
        auto& c=game.characters[std::size_t(who)];
        if(const auto* e=rules.equipment())for(std::size_t place=0;place<e->places().size();++place)rules.wear(game,who,place,int(lot.any(std::size_t(e->count(place)))));
        for(std::size_t socket=0;rules.sockets()&&socket<c.stones.size();++socket)if(lot.any(2))rules.put(game,who,socket,int(lot.any(game.stock.size())));
        if(const auto* l=rules.limit())for(int level=1;level<=l->tiers();++level)for(int p=0;p<l->places();++p)if(l->at(c.row,level,p)>=0&&lot.any(2)){l->teach(c,level,p,true);l->choose(c,level);if(lot.any(2))c.limits.gauge=l->full();}
        const auto w=rules.worth(game,who);
        c.hp=std::max(1,int(lot.any(std::size_t(w.hp?w.hp:1)))+w.hp/2);c.mp=w.mp;
        const auto now=rules.worth(game,who);c.hp=std::min(c.hp,now.hp);c.mp=std::min(c.mp,now.mp);
    }
}
}
int main(int argc,char** argv){
    if(argc<2){std::cerr<<"seraph_neutral_battle_tests MODULE_FOLDER [HOW_MANY [SEED]]\n";return 2;}
    try{
        const Module module=loadModule(argv[1]);
        const Rules rules(module.ruleset,module.tables);
        check(rules.actions()!=nullptr,"these rules have battles");
        const int many=argc>2?std::atoi(argv[2]):100;
        const unsigned seed=argc>3?unsigned(std::atoi(argv[3])):1;
        std::vector<std::size_t> there;
        for(std::size_t i=0;i<rules.actions()->battles();++i)if(!rules.actions()->about(i).empty())there.push_back(i);
        check(!there.empty(),"somebody waits somewhere");
        {
            auto game=rules.newGame();
            bool refused=false;
            try{rules.fight(game,rules.actions()->battles());}catch(const std::exception&){refused=true;}
            check(refused,"a battle there is not is refused");
        }
        std::map<Battle::End,int> ends;
        std::map<int,int> commands;
        long long orders=0,pictures=0;
        std::string named;
        for(int n=0;n<many;++n){
            const unsigned lot=seed*7919u+unsigned(n);
            const auto number=there[std::size_t(n*31+int(seed))%there.size()];
            const auto once=[&]{
                Player player(rules,lot);
                auto game=rules.newGame(lot|1);
                outfit(rules,game,player);
                try{return player.fight(game,number);}
                catch(const std::exception& e){throw std::runtime_error("battle "+std::to_string(number)+", lot "+std::to_string(n)+": "+e.what());}
            };
            const auto fought=once();
            if(n%8==0)check(once().sum==fought.sum,"battle "+std::to_string(number)+", lot "+std::to_string(n)+": the same throws, the same battle");
            ++ends[fought.end];orders+=fought.orders;pictures+=fought.pictures;
            for(const auto& [c,k]:fought.commands)commands[c]+=k;
            if(!fought.named.empty())named=fought.named;
        }
        std::cout<<many<<" battles by lot: "<<ends[Battle::End::won]<<" won, "<<ends[Battle::End::lost]<<" lost, "<<ends[Battle::End::escaped]<<" left, "<<ends[Battle::End::no]
                 <<" without an end; "<<orders<<" orders of "<<commands.size()<<" commands, "<<pictures<<" pictures; the last deed with a name: "<<named<<"\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAILED: "<<e.what()<<"\n";return 1;}
}
