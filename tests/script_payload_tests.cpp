#include "battle_spells.h"
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <sstream>

// BSC ATK_CAST: applyBattleScriptMagicAttack against original ARM SetActionMagicAttack on the
// retail record of every payload a player action script casts (tools/export_script_payload_arm.py).
using namespace seraph;
namespace {
void check(bool ok,const std::string& why){if(!ok)throw std::runtime_error(why);}
std::uint64_t hash(const Bytes& bytes){std::uint64_t n=14695981039346656037ULL;for(auto c:bytes.data)n=(n^c)*1099511628211ULL;return n;}
void put(BattleImageView v,unsigned off,unsigned width,std::uint64_t value){
    if(width==1)v.put8(off,value);else if(width==2)v.put16(off,value);else if(width==4)v.put32(off,value);else if(width==8)v.put64(off,value);else throw std::runtime_error("Fixture write width");
}
}
int main(int argc,char** argv){try{
    check(argc>=2&&argc<=4,"Expected original script payload fixture");
    // Optional arguments: "survey", or the profile count and minimum matched count.
    const bool survey=argc==3&&std::string(argv[2])=="survey";
    const unsigned required=argc>=3&&!survey?unsigned(std::stoul(argv[2])):2184U;
    const unsigned requiredMatched=argc==4?unsigned(std::stoul(argv[3])):0U;
    std::ifstream in(argv[1]);std::string line;std::getline(in,line);
    check(line=="SERAPH_SCRIPT_PAYLOAD_ARM_V1","script payload fixture version");
    BattleState b;BattlePersistentState game;int payload=0,variant=0;unsigned attacker=0,target=0,profiles=0,matched=0;
    std::map<int,std::map<std::string,unsigned>> results;std::set<int> guarded;
    while(std::getline(in,line)){
        std::istringstream row(line);std::string tag;row>>tag;
        if(tag=="C"){row>>payload>>variant>>attacker>>target;b={};game={};game.magic[8];game.members[0];++profiles;}
        else if(tag=="B"||tag=="M"||tag=="G"){
            unsigned off,width;std::int64_t value;row>>off>>width>>value;
            put(tag=="B"?b.view():tag=="M"?game.members.at(0).view():game.magic.at(8).view(),off,width,std::uint64_t(value));
        }else if(tag=="P"){unsigned off,slot;row>>off>>slot;b.view().put64(off,battleActorHandle(int(slot)));}
        else if(tag=="MP"){unsigned slot;row>>slot;b.actor(slot).put64(8,1);}
        else if(tag=="O"){unsigned slot;row>>slot;b.actor(slot).put64(0x648,slot+1);}
        else if(tag=="R"){std::vector<std::uint32_t> raw;std::uint32_t n;while(row>>n)raw.push_back(n);game.random.inject(raw);}
        else if(tag=="E"){
            std::size_t draws,events;std::uint64_t image;row>>draws>>image>>events;check(bool(row)&&events==0,"Original payload cast requests no external service");
            const auto where=" payload "+std::to_string(payload)+" variant "+std::to_string(variant)+" "+std::to_string(attacker)+">"+std::to_string(target);
            std::string outcome="match";
            try{applyBattleScriptMagicAttack(b,game,attacker,8,100,true);
                if(game.random.used()!=draws)outcome="rng";else if(hash(b.view().bytes())!=image)outcome="image";
            }catch(const Unsupported& e){outcome=std::string("stop: ")+e.what();}
            if(survey){++results[payload][outcome];if(outcome!="match"&&outcome.rfind("stop",0)!=0)std::cout<<"DIFF"<<where<<" "<<outcome<<'\n';continue;}
            if(outcome=="stop: Script ATTACK magic requires its native damage payload owner"){guarded.insert(payload);continue;}
            check(outcome=="match","Original ATK_CAST "+outcome+where);check(!guarded.count(payload),"A payload is either owned or guarded"+where);++matched;
        }else throw std::runtime_error("Unknown script payload fixture row");
    }
    if(survey){for(const auto& [id,counts]:results){std::cout<<"PAYLOAD "<<id;for(const auto& [name,n]:counts)std::cout<<" | "<<n<<" "<<name;std::cout<<'\n';}return 0;}
    check(profiles==required,"Complete original script payload matrix");
    check(matched>=requiredMatched,"Required original payload profiles must be owned and match");
    std::cout<<matched<<" original ATK_CAST payload images and RNG counts matched; "<<guarded.size()<<" payload records stay guarded\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
