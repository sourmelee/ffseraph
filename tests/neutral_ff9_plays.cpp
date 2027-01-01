// Final Fantasy IX: whole battles, fought from their first moment to what they
// bring, through the doors the game screen uses.
//
//   seraph_neutral_ff9_plays MODULE_FOLDER                    the battles of the made-up module, and what must hold in them
//   seraph_neutral_ff9_plays MODULE_FOLDER FROM TO [LEVEL]    battles of any module: does each come to an end
//
// That the course is the original's is another matter: seraph_neutral_ff9_battles
// fights again what the original program fought (it needs the owner's game).
#include "neutral/module.h"
#include "neutral/rules.h"
#include <algorithm>
#include <iostream>
#include <map>
#include <stdexcept>

using namespace seraph::neutral;
namespace {
void check(bool ok,const std::string& what){if(!ok)throw std::runtime_error(what);}
constexpr long long longest=60LL*60*20; // pictures: twenty minutes
struct Seen {
    Battle::End end=Battle::End::no;
    long long time=0;int deeds=0;
    std::vector<std::string> said;
    std::map<int,int> kinds;                // Happening::Kind: how many
    Spoils spoils;
    Game after;
    bool operator==(const Seen& b) const {return end==b.end&&time==b.time&&deeds==b.deeds&&said==b.said&&kinds==b.kinds&&spoils.experience==b.spoils.experience&&spoils.gil==b.spoils.gil&&spoils.items==b.spoils.items&&after.shared==b.after.shared;}
};
Game party(const Rules& rules,int level){
    Game g=rules.newGame();
    for(const int i:g.party)if(i>=0){
        auto& c=g.characters[std::size_t(i)];
        const auto needed=rules.levels()->experience(c.row,level-1);
        if(level>1&&needed>c.experience)rules.levels()->gain(c,needed-c.experience,[]{return 0;});
        for(const auto& own:rules.abilities()->list(c))rules.teach(g,i,own.first,true);
    }
    rules.heal(g,7);
    return g;
}
// `way`: 0 only strikes, else every other time anything the menus allow; `away`: the buttons to run are held.
Seen fight(const Rules& rules,const Game& game,int battle,std::uint32_t chance,int way,bool away=false){
    Game g=game;g.chance=chance;
    auto f=rules.fight(g,{battle,false},128);
    Seen seen;
    auto dice=chance|1u;
    const auto one=[&](std::size_t many){dice=dice*1664525u+1013904223u;return std::size_t(dice>>16)%many;};
    for(;seen.time<longest&&f->end()==Battle::End::no;++seen.time){
        f->tick(away);
        for(int n=0;n<64&&f->act();++n)++seen.deeds;
        for(const auto& h:f->take()){++seen.kinds[int(h.kind)];if(h.kind==Happening::Kind::words)seen.said.push_back(h.text);}
        const auto ready=f->ready();
        if(ready.empty())continue;
        Order o;o.who=ready[0];o.what=-1;
        std::vector<Order> all;
        for(const auto& c:f->abilities(std::size_t(o.who)).menu)if(c&&f->can(std::size_t(o.who),*c)){
            o.command=c->number;o.what=-1;
            const auto from=f->choices(std::size_t(o.who),o);
            if(from.empty())all.push_back(o);
            else for(const auto& q:from)if(q.can){o.what=q.number;all.push_back(o);}
        }
        check(!all.empty(),"somebody is asked and can do nothing");
        o=all[way&&one(2)?one(all.size()):0];
        const auto aims=f->aims(std::size_t(o.who),o);
        o.at=aims.at;
        if(aims.hand){const auto side=aims.at&(aims.foes?0xF0u:0xFu);o.at=side?side&-side:aims.at&-aims.at;}
        if(f->twice(std::size_t(o.who),o)){o.second=o.what;o.secondAt=o.at;}
        if(f->order(o))continue;
        o=all[0]; // what the menu lets one choose can still be refused; a blow is always possible
        for(std::size_t i=4;i<8;++i)if(f->at(i).there&&!f->at(i).down)o.at=1u<<i;
        check(f->order(o),"a plain blow was refused");
    }
    seen.end=f->end();
    seen.spoils=f->settle(g);
    seen.after=g;
    return seen;
}
const char* word(Battle::End e){return e==Battle::End::won?"won":e==Battle::End::lost?"lost":e==Battle::End::escaped?"got away":"goes on";}
bool said(const Seen& s,const std::string& what){for(const auto& t:s.said)if(t.find(what)!=std::string::npos)return true;return false;}

void madeUp(const Rules& rules){
    const auto& actions=*rules.actions();
    check(actions.battles()==6&&actions.about(0).empty()&&!actions.about(1).empty(),"the example has six battles, the first of them empty");
    const Game strong=party(rules,40);
    Game weak=party(rules,1);
    for(auto& c:weak.characters)c.hp=std::min(c.hp,1);
    std::map<std::string,int> ends;
    for(int b=1;b<6;++b)for(std::uint32_t seed=1;seed<=4;++seed)for(int way=0;way<2;++way){
        const auto a=fight(rules,strong,b,seed*7919u,way);
        check(a.end!=Battle::End::no,"battle "+std::to_string(b)+" does not come to an end");
        check(a==fight(rules,strong,b,seed*7919u,way),"the same chance made another battle");
        ++ends[word(a.end)];
        if(a.end!=Battle::End::won)continue;
        check(a.spoils.experience>0&&a.spoils.points>0,"a battle that was won brings nothing");
        check(a.after.gil>=strong.gil||way,"a battle that was won costs gil");
        check(said(a,"A made-up cry!"),"nobody said what their script says when something is done to them");
        check(said(a,"has something to say")==(b==3),"the story's battle, and no other, begins with what its script says");
        check(a.kinds.count(int(Happening::Kind::falls))==1&&a.kinds.at(int(Happening::Kind::ends))==1,"somebody fell, and it ended once");
    }
    check(ends["won"]>30,"a strong party hardly wins");
    int left=0; // two of one kind in battle 1, which leave thing 100 now and then: a battle gives it once
    for(std::uint32_t seed=1;seed<=60;++seed){
        const auto a=fight(rules,strong,1,seed*7919u,0);
        const auto many=std::count(a.spoils.items.begin(),a.spoils.items.end(),100);
        check(many<2,"a kind of monster leaves the same rare thing twice");
        left+=int(many);
    }
    check(left>10,"nobody ever leaves anything rare");
    int lost=0,away=0;
    for(std::uint32_t seed=1;seed<=6;++seed){
        const auto a=fight(rules,weak,4,seed*104729u,0);
        check(a.end!=Battle::End::no,"a battle with a weak party does not end");
        if(a.end==Battle::End::lost){++lost;check(a.spoils.experience==0,"a battle that was lost brings experience");}
        const auto flight=fight(rules,strong,1,seed*104729u,0,true);
        away+=flight.end==Battle::End::escaped;
        if(flight.end==Battle::End::escaped)check(flight.after.fled==strong.fled+1,"a flight is not counted");
        check(fight(rules,strong,5,seed*104729u,0,true).end!=Battle::End::escaped,"somebody got away from where nobody can");
    }
    check(lost>0,"who has one HP left never loses");
    check(away>0,"nobody ever gets away");
    // Boosts parity on ff9-battle: noDamage + oneHit + fullGauge + rate scaling + healAfter.
    {
        Game boosted=weak;
        boosted.boosts.noDamage=true;
        boosted.boosts.oneHit=true;
        boosted.boosts.fullGauge=true;
        boosted.boosts.expRate=4;
        boosted.boosts.apRate=2;
        boosted.boosts.gilRate=3;
        boosted.boosts.healAfter=true;
        const auto base=fight(rules,strong,1,7919u,0);
        const auto won=fight(rules,boosted,1,7919u,0);
        check(won.end==Battle::End::won,"weak 1-HP party wins FF9 battle with boosts");
        check(won.spoils.experience==base.spoils.experience*4&&won.spoils.points==base.spoils.points*2&&won.spoils.gil==base.spoils.gil*3,"FF9 battle boosts scale EXP/AP/Gil");
        check(won.after.characters[std::size_t(won.after.party[0])].hp>1,"FF9 healAfter restores full HP");
    }
    std::cout<<"battles of the example: "<<ends["won"]<<" won, "<<ends["lost"]<<" lost by the strong; "<<lost<<" of 6 lost by the weak, "<<away<<" of 6 got away\n";
}
}

int main(int argc,char** argv){
    try{
        check(argc==2||argc==4||argc==5,"usage: seraph_neutral_ff9_plays MODULE_FOLDER [FROM TO [LEVEL]]");
        const Module module=loadModule(argv[1]);
        const Rules rules(module.ruleset,module.tables);
        check(rules.actions()!=nullptr,"the module has no battles");
        if(argc==2){madeUp(rules);return 0;}
        const Game g=party(rules,argc>4?std::stoi(argv[4]):45);
        std::map<std::string,int> ends;
        for(int b=std::stoi(argv[2]);b<std::min(std::stoi(argv[3]),int(rules.actions()->battles()));++b){
            const auto who=rules.actions()->about(std::size_t(b));
            if(who.empty())continue;
            for(std::uint32_t seed=1;seed<=3;++seed){
                const auto a=fight(rules,g,b,seed*7919u,int(seed)-1);
                ++ends[word(a.end)];
                if(a.end==Battle::End::no||argc>4)std::cout<<b<<" "<<who<<", "<<seed<<": "<<word(a.end)<<" after "<<a.time/60<<" s, "<<a.deeds<<" deeds, "<<a.spoils.experience<<" experience\n";
            }
        }
        for(const auto& [end,many]:ends)std::cout<<end<<": "<<many<<"\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
