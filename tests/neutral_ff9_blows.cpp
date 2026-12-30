// Deeds of Final Fantasy IX, worked out by FFSentinel's reference rules
// (tools/ff9_rules.py --vectors, equal to the game's own program), worked out
// again by FFSeraph's.
//
//   seraph_neutral_ff9_blows MODULE_FOLDER FILE
//
// Everything a deed can change must be the same, and so must the chance it
// uses. The lines of the file are explained there.
#include "neutral/module.h"
#include "neutral/providers/ff9-battle/blows.h"
#include "neutral/rules.h"
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>

using namespace seraph::neutral;
namespace {
class Bench final:public ff9::Blows {
public:
    using Blows::Blows;
    std::vector<int> chance;
    std::size_t used=0;
    int byte() override {if(used>=chance.size()){++used;return 0;}return chance[used++];}
};
struct Reader {
    std::istringstream in;
    long long next(){long long n=0;if(!(in>>n))throw std::runtime_error("a line ends too soon");return n;}
    int one(){return int(next());}
};
const std::vector<std::string> names{"speed","strength","magic","spirit","guard","evade","magic guard","magic evade","none","absorbs","half","weak","trance","stronger","level","tempo","never","always","now","hp","mp","shown","lost hp","lost mp"};
std::vector<long long> all(const ff9::Fighter& u){
    std::vector<long long> v;
    for(const int n:{u.speed,u.strength,u.magic,u.spirit,u.guard,u.evade,u.magicGuard,u.magicEvade,u.none,u.absorbs,u.half,u.weak,u.trance,u.stronger,u.level,u.tempo})v.push_back(n&0xFF);
    for(const auto n:{u.never,u.always,u.now})v.push_back(n);
    for(const int n:{u.hp,u.mp,u.shown,u.lostHp,u.lostMp})v.push_back(n&0xFFFF);
    for(const int n:u.ticks)v.push_back(n);
    for(const int n:u.last)v.push_back(n);
    for(const int n:u.items)v.push_back(n);
    v.push_back(u.row);
    return v;
}
}

int main(int argc,char** argv){
    if(argc<3){std::cerr<<"seraph_neutral_ff9_blows MODULE_FOLDER FILE\n";return 2;}
    try{
        const Module module=loadModule(argv[1]);
        const ff9::Book book(module.tables);
        std::ifstream file(argv[2]);
        if(!file)throw std::runtime_error("no such file");
        std::map<int,int> wrong;
        int many=0,bad=0;
        for(std::string text;std::getline(file,text);++many){
            Reader r{std::istringstream(text)};
            Bench b(book);
            const int rule=r.one(),by=r.one(),on=r.one();
            ff9::Deed d;
            d.command=r.one();d.number=r.one();d.spread=r.one()!=0;
            const int marks=r.one();
            d.shortened=(marks&0x400)!=0;d.failed=(marks&0x200)!=0;d.at=std::uint32_t(r.one());
            d.row.aim=std::uint32_t(r.next());d.row.power=r.one();d.row.element=r.one();d.row.rate=r.one();d.row.how=r.one();d.row.statuses=r.one();d.row.mp=r.one();
            b.gil=r.next();b.frogs=r.one();b.thefts=r.one();b.dragons=r.one();b.marks=std::uint32_t(r.one());b.surprised=r.one()!=0;b.combo=r.one();b.surge=r.one();
            for(int n=r.one();n>0;--n){const int item=r.one();b.stock[std::size_t(item)]=r.one();}
            for(int n=r.one();n>0;--n)b.chance.push_back(r.one());
            const int fighters=r.one();
            // The three of us stand at 0 to 2 and theirs at 4 to 6 here, in the file one after the other.
            const auto place=[](int i){return std::size_t(i<3?i:i+1);};
            for(int i=0;i<fighters;++i){
                auto& u=b.f[place(i)];
                u.here=u.aimable=true;u.ours=r.one()!=0;u.number=r.one();
                for(int* p:{&u.speed,&u.strength,&u.magic,&u.spirit,&u.guard,&u.evade,&u.magicGuard,&u.magicEvade,&u.none,&u.absorbs,&u.half,&u.weak,&u.trance,&u.stronger,&u.level,&u.tempo})*p=r.one();
                for(auto* p:{&u.never,&u.always,&u.now})*p=std::uint32_t(r.next());
                for(int* p:{&u.hp,&u.mp,&u.shown,&u.lostHp,&u.lostMp,&u.hpMost,&u.mpMost})*p=r.one();
                u.support[0]=std::uint32_t(r.next());u.support[1]=std::uint32_t(r.next());
                u.weapon.marks=r.one();u.weapon.statuses=r.one();r.one();u.weapon.rule=r.one();u.weapon.power=r.one();u.weapon.element=r.one();u.weapon.rate=r.one();r.one();r.one();
                u.row=r.one();u.turned=r.one();u.family=r.one();
                for(int& n:u.items)n=r.one();
                u.wand=r.one();u.person=r.one();u.firstRow=r.one();u.still=r.one()!=0;u.blue=r.one();
            }
            if(d.at>=8)d.at<<=1;
            b.does(rule,int(place(by)),int(place(on)),d);
            std::string say;
            const auto differs=[&](const std::string& what,long long a,long long c){if(a!=c)say+="  "+what+": the reference "+std::to_string(a)+", here "+std::to_string(c)+"\n";};
            differs("chance used",static_cast<long long>(b.chance.size()),static_cast<long long>(b.used));
            differs("gil",r.next(),b.gil);
            for(int i=0;i<fighters;++i){const auto v=all(b.f[place(i)]);for(std::size_t k=0;k<v.size();++k)differs(std::to_string(i)+" "+(k<names.size()?names[k]:"place "+std::to_string(k)),r.next(),v[k]);}
            if(!say.empty()){++bad;if(!wrong[rule]++)std::cout<<"line "<<many+1<<", rule "<<rule<<", "<<by<<" on "<<on<<":\n"<<say;}
        }
        std::cout<<many-bad<<" of "<<many<<" deeds come out as in the reference\n";
        return bad||!many;
    }catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
}
