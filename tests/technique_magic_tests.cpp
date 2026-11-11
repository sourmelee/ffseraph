#include "battle_spells.h"
#include "battle_controls.h"
#include "battle_message.h"
#include <cstring>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>

// Cast (action 2), use (11) and effect (12) steps of the technique-category spell records
// against original ARM ChrActionMagic / ChrActionMagicUse / ChrActionPlayMagicEffect runs
// (tools/export_technique_magic_arm.py). A second argument prints a per-spell survey.
using namespace seraph;
namespace {
void check(bool ok,const std::string& why){if(!ok)throw std::runtime_error(why);}
std::uint64_t hash(const Bytes& bytes){std::uint64_t n=14695981039346656037ULL;for(auto c:bytes.data)n=(n^c)*1099511628211ULL;return n;}
void put(BattleImageView v,unsigned off,unsigned width,std::uint64_t value){
    if(width==1)v.put8(off,value);else if(width==2)v.put16(off,value);else if(width==4)v.put32(off,value);else if(width==8)v.put64(off,value);else throw std::runtime_error("Fixture write width");
}
}
int main(int argc,char** argv){try{
    check(argc==2||argc==3,"Expected original technique magic fixture");const bool survey=argc==3;
    std::ifstream in(argv[1]);std::string line;std::getline(in,line);
    check(line=="SERAPH_TECHNIQUE_MAGIC_ARM_V1","Technique magic fixture version");
    BattleState b;BattlePersistentState game;char kind=0;unsigned attacker=0,target=0,profiles=0,matched=0;int spellId=0,step=0,variant=0;
    std::vector<std::vector<std::int64_t>> calls;std::map<int,std::map<std::string,unsigned>> results;
    BattleActionServices action;BattleSpellServices spell;
    action.enemyFallback=[](unsigned){return std::optional<unsigned>{};};
    action.flashPalette=[&](unsigned slot){calls.push_back({1,slot});};
    action.restoreStatusPalette=[&](unsigned slot){calls.push_back({2,slot});};
    action.waitAnimation=[&](unsigned slot){calls.push_back({3,slot});};
    action.setAnimation=[&](unsigned slot,int sequence){calls.push_back({4,slot,sequence});};
    spell.message=[&](const std::string&,int id,int duration){if(id==0x10d)startBattleTopMessage(b,"",duration);}; // Null spell names; empty synthetic MP system message.
    spell.effect=[&](int bank,int entry,int base,int destination,int variant,int priority,int weapon,bool flip){calls.push_back({5,bank,entry,base,destination,variant,priority,weapon,flip,0});};
    std::array<BattlePlayerModel,13> models;for(auto& model:models)model.box={0,0};
    spell.targetList=[&](unsigned count,int mode,unsigned flags){return battleTargetIDs(b,count,mode,flags,models);};
    spell.effectDelay=[&](int delay){float elapsed=float(-delay);std::uint32_t bits;std::memcpy(&bits,&elapsed,4);calls.back().back()=bits;};
    spell.targetPalette=[](unsigned,unsigned,int){}; // Original objects have zero textures.
    while(std::getline(in,line)){
        std::istringstream row(line);std::string tag;row>>tag;
        if(tag=="C"){row>>kind>>attacker>>target>>spellId>>step>>variant;b={};game={};calls.clear();++profiles;game.magic[8];game.magic[21];game.members[0];}
        else if(tag=="B"||tag=="M"||tag=="G"){unsigned off,width;std::int64_t value;row>>off>>width>>value;
            put(tag=="B"?b.view():tag=="M"?game.members.at(0).view():game.magic.at(8).view(),off,width,std::uint64_t(value));}
        else if(tag=="P"){unsigned off,slot;row>>off>>slot;b.view().put64(off,battleActorHandle(int(slot)));}
        else if(tag=="MP"){unsigned slot;row>>slot;b.actor(slot).put64(8,1);}
        else if(tag=="O"){unsigned slot;row>>slot;b.actor(slot).put64(0x648,slot+1);}
        else if(tag=="R"){std::vector<std::uint32_t> raw;std::uint32_t n;while(row>>n)raw.push_back(n);game.random.inject(raw);}
        else if(tag=="E"){
            std::size_t draws,n;std::uint64_t image;row>>draws>>image>>n;
            std::vector<std::vector<std::int64_t>> expected(n);
            for(auto& call:expected){unsigned count;row>>count;call.resize(count);for(auto& value:call)row>>value;}
            check(bool(row),"Truncated original expectation");
            const auto where=std::string(" spell ")+std::to_string(spellId)+" "+kind+" step "+std::to_string(step)+" variant "+std::to_string(variant)+" "+std::to_string(attacker)+">"+std::to_string(target);
            std::string outcome="match";
            try{execBattleSpellAction(b,game,5,attacker,action,spell);
                if(game.random.used()!=draws)outcome="rng";else if(hash(b.view().bytes())!=image)outcome="image";else if(calls!=expected)outcome="calls";
            }catch(const Unsupported& e){outcome=std::string("stop: ")+e.what();}
            if(survey){++results[spellId][std::string(1,kind)+" "+outcome];if(outcome!="match"&&outcome.rfind("stop",0)!=0)std::cout<<"DIFF"<<where<<" "<<outcome<<'\n';continue;}
            check(outcome=="match","Original technique magic "+outcome+where);++matched;
        }else throw std::runtime_error("Unknown technique magic fixture row");
    }
    if(survey){for(const auto& [id,counts]:results){std::cout<<"SPELL "<<id;for(const auto& [name,n]:counts)std::cout<<" | "<<n<<" "<<name;std::cout<<'\n';}return 0;}
    check(profiles==2304&&matched==profiles,"Complete original technique magic matrix");
    std::cout<<matched<<" original technique spell actions: complete images, RNG counts and ordered services matched\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
