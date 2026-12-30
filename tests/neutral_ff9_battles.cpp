// The battles FFSentinel's bench let the original program of Final Fantasy IX
// fight (tools/ff9_battle_bench.py), fought again by FFSeraph's rules.
//
//   seraph_neutral_ff9_battles MODULE_FOLDER FILE [MOST]
//
// Step by step, with the same bytes of chance, the state must be the same: who
// stands there and how, what they have, their statuses and how long those
// last, the orders that wait. A battle is left at its first difference; MOST
// differences are told. The lines of the file are explained there.
#include "neutral/module.h"
#include "neutral/providers/ff9-battle/fight.h"
#include "neutral/rules.h"
#include <algorithm>
#include <deque>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>

using namespace seraph::neutral;
namespace {
const std::vector<std::string> ofState{"state","step","gil","experience won","gil won","busy"};
const std::vector<std::string> ofUnit{"here","aimable","goes","waiting","hp","mp","hp most","mp most","gauge","now","always","never","trance","strength","magic","guard","evade","magic guard","magic evade","none","absorbs","half","weak","row","turned","tempo","venom","poison","regen"};
constexpr int fields=45,ofWorth=16;

std::vector<long long> stateOf(const ff9::Fight& f){
    std::vector<long long> v{f.state(),f.step(),f.gil,f.won()[0],f.won()[1],f.busy()};
    for(const auto& u:f.f){
        if(!u.here){v.push_back(0);continue;}
        const auto has=[&](int n){return ((u.now|u.always)>>n&1)!=0;};
        for(const long long n:{1LL,(long long)u.aimable,(long long)u.goes,(long long)u.waiting,(long long)(u.hp&0xFFFF),(long long)(u.mp&0xFFFF),(long long)u.hpMost,(long long)u.mpMost,(long long)(u.gauge&0xFFFF),(long long)u.now,(long long)u.always,(long long)u.never})v.push_back(n);
        for(const int n:{u.trance,u.strength,u.magic,u.guard,u.evade,u.magicGuard,u.magicEvade,u.none,u.absorbs,u.half,u.weak})v.push_back(n&0xFF);
        v.push_back(u.row);v.push_back(u.turned);v.push_back(u.tempo&0xFF);
        v.push_back(has(1)?u.ticks[0]:0);v.push_back(has(16)?u.ticks[1]:0);v.push_back(has(18)?u.ticks[2]:0);
        for(int i=0;i<16;++i)v.push_back(u.now>>(16+i)&1&&i!=13?u.last[std::size_t(i)]:0);
    }
    for(const auto& q:f.queue())for(const auto n:q)v.push_back(n);
    return v;
}
// A party made up by chance: what each is worth comes from the game.
void take(ff9::Fight& f,const std::vector<long long>& worth,const std::vector<long long>& state){
    std::size_t at=ofState.size();
    bool alert=false,first=false;
    for(int i=0;i<4;++i){
        if(at>=state.size()||!state[at++])continue;
        const auto* s=&state[at];at+=std::size_t(fields-1);
        const auto* w=&worth[std::size_t(i*ofWorth)];
        auto& u=f.f[std::size_t(i)];
        u.level=int(w[1]);u.speed=int(w[2]);u.spirit=int(w[3]);u.stronger=int(w[4]);u.support={std::uint32_t(w[5]),std::uint32_t(w[6])};
        u.weapon={int(w[7]),int(w[8]),int(w[9]),int(w[10]),int(w[11]),int(w[12])};u.wand=int(w[13]);u.person=int(w[14]);u.firstRow=int(w[15]);
        u.goes=s[1]!=0;u.waiting=s[2]!=0;u.hp=int(s[3]);u.mp=int(s[4]);u.hpMost=int(s[5]);u.mpMost=int(s[6]);u.gauge=int(s[7]);
        u.now=std::uint32_t(s[8]);u.always=std::uint32_t(s[9]);u.never=std::uint32_t(s[10]);u.trance=int(s[11]);u.strength=int(s[12]);u.magic=int(s[13]);u.guard=int(s[14]);u.evade=int(s[15]);u.magicGuard=int(s[16]);u.magicEvade=int(s[17]);
        u.none=int(s[18]);u.absorbs=int(s[19]);u.half=int(s[20]);u.weak=int(s[21]);u.row=int(s[22]);u.turned=int(s[23]);u.tempo=int(s[24]);
        for(std::size_t k=0;k<3;++k)u.ticks[k]=int(s[25+k]);
        for(std::size_t k=0;k<16;++k)u.last[k]=int(s[28+k]);
        alert|=u.can(ff9::ability::alert);first|=u.can(ff9::ability::initiative);
    }
    f.knows(alert,first);
}
std::string compare(const std::vector<long long>& game,const std::vector<long long>& ours){
    std::string out;
    const auto differs=[&](const std::string& what,long long a,long long b){if(a!=b)out+="    "+what+": the game "+std::to_string(a)+", here "+std::to_string(b)+"\n";};
    std::size_t a=0,b=0;
    const auto next=[](const std::vector<long long>& v,std::size_t& i){return i<v.size()?v[i++]:-1;};
    for(const auto& name:ofState)differs(name,next(game,a),next(ours,b));
    for(int place=0;place<8;++place){
        const auto x=next(game,a),y=next(ours,b);
        differs(std::to_string(place)+" here",x,y);
        for(int i=1;i<fields;++i){
            const auto p=x?next(game,a):0,q=y?next(ours,b):0;
            if(x&&y)differs(std::to_string(place)+" "+(std::size_t(i)<ofUnit.size()?ofUnit[std::size_t(i)]:"last "+std::to_string(i-int(ofUnit.size()))),p,q);
        }
    }
    std::string left,right;
    for(;a<game.size();++a)left+=" "+std::to_string(game[a]);
    for(;b<ours.size();++b)right+=" "+std::to_string(ours[b]);
    if(left!=right)out+="    orders: the game"+left+", here"+right+"\n";
    return out;
}
}

int main(int argc,char** argv){
    if(argc<3){std::cerr<<"seraph_neutral_ff9_battles MODULE_FOLDER FILE [MOST]\n";return 2;}
    try{
        const Module module=loadModule(argv[1]);
        const Rules rules(module.ruleset,module.tables);
        std::ifstream file(argv[2]);
        if(!file)throw std::runtime_error("no such file");
        const int most=argc>3?std::atoi(argv[3]):3;
        std::unique_ptr<Battle> battle;
        ff9::Fight* f=nullptr;
        Game game;
        std::vector<Worth> worths;
        int battles=0,same=0,told=0,number=0;
        long long line=0,steps=0,states=0;
        bool left=true,mixed=false;
        std::string head,step;
        bool taken=false;
        std::vector<long long> made;
        std::deque<std::string> before;
        std::map<std::string,int> kinds;
        const auto wrong=[&](const std::string& what){
            left=true;
            if(told++>=most)return;
            std::cout<<head<<"\n  line "<<line<<", behind \""<<step<<"\":\n"<<what;
            for(const auto& b:before)std::cout<<"      "<<b<<"\n";
        };
        const auto close=[&]{if(!head.empty()&&!left)++same;};
        std::vector<std::string> lines;
        for(std::string text;std::getline(file,text);)lines.push_back(std::move(text));
        for(const std::string& text:lines){
            ++line;
            std::istringstream in(text);
            std::string word;
            in>>word;
            if(word=="battle"){
                close();
                ++battles;head=text;left=false;before.clear();
                std::string key,party;int clock=0,isMixed=0,level=1;long long seed=0;
                in>>number>>key>>clock>>key>>party>>key>>level>>key>>isMixed>>key>>seed;
                mixed=isMixed!=0;
                game=rules.newGame();game.party.assign(game.party.size(),-1);
                std::replace(party.begin(),party.end(),',',' ');
                std::istringstream who(party);
                std::size_t at=0;
                for(int row;who>>row&&at<game.party.size();)game.party[at++]=row;
                worths.clear();
                for(const int row:game.party){
                    if(row>=0){auto& c=game.characters[std::size_t(row)];c.level=level;c.experience=rules.levels()->experience(row,level-1);const auto w=rules.worth(game,row);c.hp=w.values.at(std::size_t(rules.values().need("hp","the test")));c.mp=w.values.at(std::size_t(rules.values().need("mp","the test")));}
                    worths.push_back(row>=0?rules.worth(game,row):Worth{});
                }
                game.bag.assign(game.bag.size(),{});
                battle=nullptr;f=nullptr;
                key=std::to_string(clock);step=key;
                continue;
            }
            if(word=="bag"){
                for(int item,count;in>>item>>count;)rules.bag()->add(game,item,count);
                const int clock=std::atoi(step.c_str());
                const auto model=rules.fight(game,std::size_t(number));
                const auto* known=dynamic_cast<const ff9::Fight*>(model.get());
                if(!known)throw std::runtime_error("the module's battles are not Final Fantasy IX's");
                battle=known->bench(game,worths,clock==8?255:clock==10?128:0);
                f=static_cast<ff9::Fight*>(battle.get());
                continue;
            }
            if(left||!f)continue;
            if(word=="="&&f->end()!=Battle::End::no)continue;
            if(word=="="){
                std::vector<long long> v;for(long long n;in>>n;)v.push_back(n);
                ++states;
                if(taken){take(*f,made,v);taken=false;}
                if(const auto d=compare(v,stateOf(*f));!d.empty())wrong(d);
                continue;
            }
            if(word=="I"){ // what the party is worth, for a party made up by chance; for another it must be what the rules make of it
                std::vector<long long> v;for(long long n;in>>n;)v.push_back(n);
                std::string d;
                for(int i=0;i<4;++i){
                    auto& u=f->f[std::size_t(i)];
                    const auto* w=&v[std::size_t(i*ofWorth)];
                    if(w[0]<0)continue;
                    long long mine[]{u.who,u.level,u.speed,u.spirit,u.stronger,u.support[0],u.support[1],u.weapon.marks,u.weapon.statuses,u.weapon.rule,u.weapon.power,u.weapon.element,u.weapon.rate,u.wand,u.person,u.firstRow};
                    static const char* const names[]{"who","level","speed","spirit","stronger","support","support","weapon marks","weapon statuses","weapon rule","weapon power","weapon element","weapon rate","wand","person","first row"};
                    for(int k=0;k<ofWorth&&!mixed;++k)if(mine[k]!=w[k])d+="    "+std::to_string(i)+" "+names[k]+": the game "+std::to_string(w[k])+", here "+std::to_string(mine[k])+"\n";
                }
                if(!d.empty())wrong(d);
                taken=mixed;if(mixed)made=v;
                continue;
            }
            // A step, with the chance it uses.
            step=text;before.push_back(text.substr(0,160));if(before.size()>9)before.pop_front();
            ++steps;++kinds[word];
            std::vector<long long> a;std::vector<int> bytes;bool chance=false;
            for(std::string t;in>>t;){if(t=="|")chance=true;else if(chance)bytes.push_back(std::atoi(t.c_str()));else a.push_back(std::atoll(t.c_str()));}
            if(word=="end"){ // what it brings
                std::string d;
                const auto differs=[&](const std::string& what,long long x,long long y){if(x!=y)d+="    "+what+": the game "+std::to_string(x)+", here "+std::to_string(y)+"\n";};
                // 3 and 6: lost, 4: got away; every other number is the script's own word for the story, which goes on
                differs("how it ended",a[0]==3||a[0]==6?3:a[0]==4?4:1,f->end()==Battle::End::won?1:f->end()==Battle::End::lost?3:f->end()==Battle::End::escaped?4:0);
                differs("experience",a[1],f->won()[0]);differs("gil",a[2],f->won()[1]);
                if(bytes!=f->found()){d+="    things: the game";for(const int i:bytes)d+=" "+std::to_string(i);d+=", here";for(const int i:f->found())d+=" "+std::to_string(i);d+="\n";}
                if(!d.empty())wrong(d);
                continue;
            }
            if(f->end()!=Battle::End::no)continue; // the program still fades out
            f->feed(bytes);
            const int place=a.empty()?0:int(a[0]);
            if(word=="G")f->gathers(-1);
            else if(word=="M"){
                if(mixed)for(std::size_t i=std::size_t(line);i<lines.size()&&lines[i].compare(0,6,"battle")!=0;++i)if(lines[i].compare(0,2,"I ")==0){ // who is taken by surprise asks for abilities that are told later
                    std::istringstream later(lines[i].substr(2));
                    bool alert=false,first=false;
                    long long n=0;
                    for(int k=0;later>>n;++k)if(k%ofWorth==6){alert|=(n>>(ff9::ability::alert-32)&1)!=0;first|=(n>>(ff9::ability::initiative-32)&1)!=0;}
                    f->knows(alert,first);
                    break;
                }
                f->arrives();
            }
            else if(word=="U")f->stands(game,worths);
            else if(word=="S"){f->showing=a.size()>1&&a[1];if(a.size()>2)for(std::size_t i=4;i<8;++i)f->f[i].stance=(a[2]>>i&1)!=0;f->scripts(place);}
            else if(word=="V")f->arrived();
            else if(word=="N")f->opens();
            else if(word=="P")for(int i=0;i<place;++i)f->pictures(a[1]!=0);
            else if(word=="c")f->clamp(place);
            else if(word=="w")f->wear(place);
            else if(word=="e")f->ending(place);
            else if(word=="O")f->gives(place,a[1]!=0,int(a[2]),int(a[3]),std::uint32_t(a[4]),a[5]!=0);
            else if(word=="B"){
                f->begins();
                const auto who=f->begun();
                if(!who||who->first!=place||(place<8&&who->second!=int(a[1])))wrong("    another order begins: "+(who?std::to_string(who->first)+" "+std::to_string(who->second):std::string("none"))+"\n");
            }
            else if(word=="X")f->begins();
            else if(word=="C")f->covers();
            else if(word=="R")f->mirrors();
            else if(word=="H")f->strike(place);
            else if(word=="E")f->finishes();
            else if(word=="F")f->fallen(place);
            else if(word=="Z")f->concludes();
            else throw std::runtime_error("line "+std::to_string(line)+": "+word);
            if(!left&&(f->missed()||f->left()))wrong("    chance: the game used "+std::to_string(bytes.size())+", here "+(f->missed()?std::to_string(f->missed())+" more":std::to_string(f->left())+" fewer")+"\n");
        }
        close();
        std::cout<<same<<" of "<<battles<<" battles are fought alike: "<<steps<<" steps, "<<states<<" states";
        for(const auto& [k,n]:kinds)std::cout<<", "<<k<<" "<<n;
        std::cout<<"\n";
        return same!=battles||!battles;
    }catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
}
