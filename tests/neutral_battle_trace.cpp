// The battles FFSentinel's bench let the original program of Final Fantasy
// VII fight (tools/ff7_battle_bench.py), fought again by FFSeraph's rules.
//
//   seraph_neutral_battle_trace MODULE_FOLDER FILE [MOST]
//
// Every half round the fighters, the orders that wait, the gauges and the
// row of chances must be the same. A battle is left at its first difference;
// MOST differences are told. The lines of the file are explained there.
#include "neutral/module.h"
#include "neutral/providers/ff7-battle/fight.h"
#include "neutral/rules.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>

using namespace seraph::neutral;
namespace {
const std::vector<std::string> ofFighter{"statuses","marks","hp","hp most","mp","mp most","gauge","step","drift","beat","strength","magic","evade","dexterity","luck","defence","magic defence","magic evade","keeps out","hidden","taken","aimed at","last by","last blow","last magic",
    "stop","paralysis","sentence","numbness","barrier","magic barrier","poison","sleep","regeneration","drain","shield","peerless","lift strength","lift magic","lift defence","lift magic defence","lift evade","lift dexterity"};
const std::vector<std::string> ofRest{"ended","gil","aimable","there","down","front","limit 0","limit 1","limit 2","beaten 0","beaten 1","beaten 2","uses 0","uses 1","uses 2","controls 0","controls 1","controls 2","chance 0","chance 1","chance 2","chance 3","chance 4","chance 5","chance 6","chance 7","chance now","chance count"};
struct Read {
    std::array<std::vector<long long>,10> fighters;
    std::vector<std::array<long long,5>> waiting;
    std::vector<long long> rest;
};
std::vector<long long> numbers(std::istringstream& in){std::vector<long long> out;for(long long n;in>>n;)out.push_back(n);return out;}
std::string words(const std::vector<Happening>& all){
    static const char* const kinds[]{"acts","hurts","heals","misses","falls","rises","statuses","words","takes","leaves","joins","ends"};
    std::string out;
    for(const auto& h:all){
        out+=std::string("      ")+kinds[int(h.kind)]+" who "+std::to_string(h.who)+" whom "+std::to_string(h.whom)+" command "+std::to_string(h.command)+" what "+std::to_string(h.what)+" at "+std::to_string(h.at)+" number "+std::to_string(h.number)+(h.magic?" MP":"")+(h.critical?" critical":"")+" "+h.text+"\n";
    }
    return out;
}
std::string differs(const Read& game,const ff7::Fight::State& ours){
    std::string out;
    const auto line=[&](const std::string& what,long long a,long long b){out+="    "+what+": the game "+std::to_string(a)+", here "+std::to_string(b)+"\n";};
    for(std::size_t i=0;i<10;++i){
        const auto &a=game.fighters[i],&b=ours.fighters[i];
        if(a.size()!=b.size()){line("fighter "+std::to_string(i)+" there",(long long)a.size(),(long long)b.size());continue;}
        for(std::size_t k=0;k<a.size();++k)if(a[k]!=b[k]&&ofFighter[k]!="taken")line("fighter "+std::to_string(i)+" "+ofFighter[k],a[k],b[k]);
    }
    for(std::size_t k=0;k<ofRest.size();++k)if(game.rest[k]!=ours.rest[k])line(ofRest[k],game.rest[k],ours.rest[k]);
    const auto list=[](const std::vector<std::array<long long,5>>& all){std::string t;for(const auto& w:all){t+="[";for(const auto n:w)t+=std::to_string(n)+" ";t.back()=']';}return t;};
    if(game.waiting!=ours.waiting)out+="    waiting: the game "+list(game.waiting)+", here "+list(ours.waiting)+"\n";
    return out;
}
}
int main(int argc,char** argv){
    if(argc<3){std::cerr<<"seraph_neutral_battle_trace MODULE_FOLDER FILE [MOST]\n";return 2;}
    try{
        const Module module=loadModule(argv[1]);
        const Rules rules(module.ruleset,module.tables);
        std::ifstream file(argv[2]);
        if(!file)throw std::runtime_error("no such file");
        const int most=argc>3?std::atoi(argv[3]):3;
        std::string text;
        Game game=rules.newGame();
        std::unique_ptr<Battle> battle;
        ff7::Fight* fight=nullptr;
        long long number=0,chance=0,speed=0,surprise=0,at=0,rounds=0,same=0,wrong=0,battles=0,all=0;
        bool left=false,idle=true,started=false;
        std::string last;
        Read now;
        std::map<int,int> bag;
        int other=0;
        bool results=false;
        std::string after;
        long long settled=0;
        while(std::getline(file,text)){
            ++at;
            std::istringstream in(text);
            std::string word;
            in>>word;
            if(word=="battle"){
                in>>number>>chance>>speed;
                surprise=0;in>>surprise;
                game=rules.newGame();game.party={-1,-1,-1};
                left=false;started=false;idle=true;rounds=0;battle.reset();fight=nullptr;++battles;
            }else if(word=="member"||word=="other"){
                const auto n=numbers(in);
                std::size_t k=0;
                const auto place=word=="other"?0:std::size_t(n[k++]);
                const int who=int(n[k++]);
                auto& c=game.characters.at(std::size_t(who));
                if(word=="member")game.party[place]=who;
                game.known.assign(game.characters.size(),true);
                c.level=int(n[k++]);c.experience=std::uint32_t(n[k++]);
                static const char* const six[]{"strength","vitality","magic","spirit","dexterity","luck"};
                const auto of=[&](const char* name){return std::size_t(rules.values().need(name,"the test"));};
                for(const char* name:six)c.own[of(name)]=int(n[k++]);
                c.own[of("hp")]=int(n[k++]);c.own[of("mp")]=int(n[k++]);
                for(const char* name:six)c.added[of(name)]=int(n[k++]);
                c.hp=int(n[k++]);c.mp=int(n[k++]);c.mood=int(n[k++]);c.back=n[k++]!=0;
                c.limits.level=int(n[k++]);c.limits.gauge=int(n[k++]);c.limits.known=std::uint32_t(n[k++]);c.limits.beaten=int(n[k++]);
                for(auto& used:c.limits.used)used=int(n[k++]);
                for(auto& worn:c.worn)worn=int(n[k++]);
                for(auto& stone:c.stones){stone.kind=int(n[k++]);stone.points=std::uint32_t(n[k++]);}
            }else if(word=="time"){in>>game.seconds>>game.fled>>other;
            }else if(word=="bag"){
                const auto n=numbers(in);
                game.gil=std::uint32_t(n[0]);
                for(auto& p:game.bag)p=BagPlace{};
                for(std::size_t k=1,p=0;k+1<n.size();k+=2)game.bag[p++]={int(n[k]),int(n[k+1])};
            }else if(word=="begun"||word=="round"){
                if(!left){
                    if(word=="begun"){
                        std::vector<Worth> worths;
                        for(const int who:game.party)worths.push_back(who<0?Worth{}:rules.worth(game,who));
                        battle=rules.actions()->met(game,worths,{int(number),surprise!=0},std::uint32_t(chance),int(speed));
                        fight=dynamic_cast<ff7::Fight*>(battle.get());
                        if(!fight)throw std::runtime_error("the module's battles are not Final Fantasy VII's");
                        fight->holdOther(other);
                    }else{
                        if(started)fight->finishes(idle);
                        idle=fight->takes();started=true;++rounds;
                    }
                }
                now.waiting.clear();
                if(word=="begun")now=Read{};
            }else if(word=="f"){int i=0;in>>i;now.fighters.at(std::size_t(i))=numbers(in);}
            else if(word=="gone"){int i=0;in>>i;now.fighters.at(std::size_t(i)).clear();}
            else if(word=="d"){ // what has changed of a row that was there
                std::string which;in>>which;
                auto& row=which=="s"?now.rest:now.fighters.at(std::size_t(std::stoi(which)));
                const auto n=numbers(in);
                for(std::size_t k=0;k+1<n.size();k+=2)row.at(std::size_t(n[k]))=n[k+1];
            }
            else if(word=="q"){const auto n=numbers(in);now.waiting.push_back({n[0],n[1],n[2],n[3],n[4]});}
            else if(word=="b"){const auto n=numbers(in);bag.clear();for(std::size_t k=0;k+1<n.size();k+=2)bag[int(n[k])]+=int(n[k+1]);}
            else if(word=="s")now.rest=numbers(in);
            else if(word=="."){
                if(left)continue;
                ++all;
                fight->catchUp(); // the bench lets the game do so before it writes
                auto what=differs(now,fight->state());
                std::map<int,int> ours;
                for(const auto& p:fight->bag())if(p.number>=0)ours[p.number]+=p.count;
                if(ours!=bag){what+="    bag:";for(const auto& [n,c]:bag)if(ours[n]!=c)what+=" "+std::to_string(n)+" the game "+std::to_string(c)+", here "+std::to_string(ours[n]);for(const auto& [n,c]:ours)if(!bag.count(n)&&c)what+=" "+std::to_string(n)+" only here";what+="\n";}
                const auto happened=fight->take();
                if(what.empty()){++same;continue;}
                left=true;
                if(++wrong<=most)std::cout<<"battle "<<number<<" ("<<battles<<"), line "<<at<<", round "<<rounds<<": after \""<<last<<"\"\n"<<what<<words(happened);
            }else if(word=="clock"||word=="away"){int n=0;in>>n;if(!left)while(n-->0)fight->tick(word=="away");}
            else if(word=="over"){
                int how=0;in>>how;
                if(left||!fight)continue;
                if(started)fight->finishes(idle);
                const auto ours=fight->state().rest.at(0);
                if((fight->end()!=Battle::End::no)!=(how!=0)||ours!=how){left=true;if(++wrong<=most)std::cout<<"battle "<<number<<" ("<<battles<<"), line "<<at<<": over with "<<how<<", here "<<ours<<(fight->end()==Battle::End::no?" and not over":"")<<"\n";}
            }else if(word=="after"){
                const auto n=numbers(in);
                results=!left&&fight;
                if(!results)continue;
                const auto gil=game.gil;
                const auto got=fight->settle(game);
                std::vector<long long> ours{(long long)got.experience,(long long)got.points,(long long)got.gil};
                ours.insert(ours.end(),got.items.begin(),got.items.end());
                auto theirs=n;
                std::sort(theirs.begin()+3,theirs.end());std::sort(ours.begin()+3,ours.end());
                ++settled;
                after.clear();
                for(std::size_t k=0;k<std::max(theirs.size(),ours.size());++k)if(k>=theirs.size()||k>=ours.size()||theirs[k]!=ours[k])
                    after+="    spoils "+std::to_string(k)+": the game "+(k<theirs.size()?std::to_string(theirs[k]):"-")+", here "+(k<ours.size()?std::to_string(ours[k]):"-")+"\n";
                (void)gil;
            }else if(word=="c"){
                if(!results)continue;
                const auto n=numbers(in);
                const auto& c=game.characters.at(std::size_t(n[0]));
                std::vector<long long> ours{n[0],c.level,(long long)c.experience};
                static const std::vector<std::string> names{"row","level","experience","strength","vitality","magic","spirit","dexterity","luck","hp own","mp own","hp","mp","mood","gauge","known","beaten","used 1","used 2","used 3"};
                for(const char* name:{"strength","vitality","magic","spirit","dexterity","luck","hp","mp"})ours.push_back(c.own[std::size_t(rules.values().need(name,"the test"))]);
                for(const long long v:{(long long)c.hp,(long long)c.mp,(long long)c.mood,(long long)c.limits.gauge,(long long)c.limits.known,(long long)c.limits.beaten})ours.push_back(v);
                for(const int u:c.limits.used)ours.push_back(u);
                for(const auto& stone:c.stones){ours.push_back(stone.kind);ours.push_back(stone.kind<0?0:stone.points);}
                for(std::size_t k=0;k<n.size();++k)if(ours.at(k)!=n[k])after+="    character "+std::to_string(n[0])+" "+(k<names.size()?names[k]:"stone "+std::to_string((k-names.size())/2)+(k%2?" points":" kind"))+": the game "+std::to_string(n[k])+", here "+std::to_string(ours[k])+"\n";
            }else if(word=="chances"){
                if(!results)continue;
                const auto n=numbers(in);
                const auto rest=fight->state().rest;
                for(std::size_t k=0;k<10;++k)if(rest[rest.size()-10+k]!=n[k])after+="    chance "+std::to_string(k)+": the game "+std::to_string(n[k])+", here "+std::to_string(rest[rest.size()-10+k])+"\n";
                if(!after.empty()&&++wrong<=most)std::cout<<"battle "<<number<<" ("<<battles<<"), line "<<at<<": what it brought\n"<<after;
            }else if(word=="order"){
                const auto n=numbers(in);
                last=text;
                if(left)continue;
                Order o;o.who=int(n[0]);o.command=int(n[1]);o.what=n[2]==0xFFFF?-1:int(n[2]);o.at=std::uint32_t(n[3]);
                for(std::size_t k=4;k<n.size()&&k<11;++k)o.stops.push_back(int(n[k]));
                if(n.size()>12){o.second=int(n[11]);o.secondAt=std::uint32_t(n[12]);}
                if(std::all_of(o.stops.begin(),o.stops.end(),[](int n){return !n;}))o.stops.assign(1,-1); // no wheels turned: they stand as they did
                if(!fight->order(o)){left=true;if(++wrong<=most)std::cout<<"battle "<<number<<" ("<<battles<<"), line "<<at<<", round "<<rounds<<": \""<<text<<"\" cannot be given\n";}
            }
        }
        std::cout<<battles<<" battles, "<<all<<" states compared, "<<same<<" the same, "<<settled<<" times what it brought; "<<wrong<<" battles differ\n";
        return wrong?1:0;
    }catch(const std::exception& e){std::cerr<<"Wrong: "<<e.what()<<"\n";return 1;}
}
