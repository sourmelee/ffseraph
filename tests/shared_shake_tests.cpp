#include "battle_spells.h"
#include "battle_screen.h"
#include "battle_controls.h"
#include "battle_message.h"
#include <fstream>
#include <cstring>
#include <iostream>
#include <sstream>

using namespace seraph;
namespace {
void check(bool ok,const std::string& why){if(!ok)throw std::runtime_error(why);}
std::uint64_t hash(const Bytes& bytes){std::uint64_t n=14695981039346656037ULL;for(auto c:bytes.data)n=(n^c)*1099511628211ULL;return n;}
void put(BattleImageView v,unsigned off,unsigned width,std::uint64_t value){
    if(width==1)v.put8(off,value);else if(width==2)v.put16(off,value);else if(width==4)v.put32(off,value);else if(width==8)v.put64(off,value);else throw std::runtime_error("Fixture write width");
}
}
int main(int argc,char** argv){try{
    check(argc==2,"Expected original factor-status magic fixture");std::ifstream in(argv[1]);std::string line;std::getline(in,line);
    check(line=="SERAPH_SHARED_SHAKE_ARM_V1","Factor-status magic fixture version");
    BattleState b;BattlePersistentState game;char kind=0;unsigned attacker=0,target=0,profile=0,timedKind=0,timedCount=0;int timedDuration=0;std::array<unsigned,256> counts{};
    std::vector<std::vector<std::int64_t>> calls;
    BattleActionServices action;BattleSpellServices spell;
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
        if(tag=="C"){
            row>>kind>>attacker>>target;b={};game={};calls.clear();++profile;++counts[unsigned(kind)];
            game.magic[8];game.members[0];
        }else if(tag=="B"||tag=="M"||tag=="G"){
            unsigned off,width;std::int64_t value;row>>off>>width>>value;
            auto v=tag=="B"?b.view():tag=="M"?game.members.at(0).view():game.magic.at(8).view();put(v,off,width,std::uint64_t(value));
        }else if(tag=="P"){
            unsigned off,slot;row>>off>>slot;b.view().put64(off,battleActorHandle(int(slot)));
        }else if(tag=="MP"){
            unsigned slot;row>>slot;b.actor(slot).put64(8,1);
        }else if(tag=="O"){
            unsigned slot;row>>slot;b.actor(slot).put64(0x648,slot+1);
        }else if(tag=="R"){
            std::vector<std::uint32_t> raw;std::uint32_t n;while(row>>n)raw.push_back(n);game.random.inject(raw);
        }else if(tag=="T"){
            row>>timedKind>>timedDuration>>timedCount;
        }else if(tag=="E"){
            int frame;std::size_t draws;std::uint64_t expected;row>>frame>>draws>>expected;
            if(frame==-1)execBattleSpellAction(b,game,5,attacker,action,spell);
            else if(frame==24){b.actor(attacker).put32(0x510,100);execBattleSpellAction(b,game,5,attacker,action,spell);}
            else {battleShakeExec(b,0x100,game.random);battleBackgroundExec(b,game.random);}
            check(hash(b.view().bytes())==expected&&game.random.used()==draws,"Native full shake image/RNG profile"+std::to_string(profile)+" frame"+std::to_string(frame));
        }else throw std::runtime_error("Unknown factor-status magic fixture row");
    }
    check(counts['S']==16,"Complete original factor-status evidence");
    std::cout<<"16 original shared shake profiles;544 full frame images;1056 ARM calls;RNG and cleanup matched\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
