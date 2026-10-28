#include "battle_spells.h"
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
    check(argc==2,"Expected original offensive Blue magic fixture");std::ifstream in(argv[1]);std::string line;std::getline(in,line);
    check(line=="SERAPH_BLUE_ARM_V1","offensive Blue magic fixture version");
    BattleState b;BattlePersistentState game;char kind=0;unsigned attacker=0,target=0,profile=0,timedKind=0,timedCount=0;int timedDuration=0;std::array<unsigned,256> counts{};
    std::vector<std::vector<std::int64_t>> calls;
    int stock=0;BattleActionServices action;BattleSpellServices spell;
    spell.itemCount=[&](int){return stock;};spell.consumeItem=[&](int id){calls.push_back({6,id,-1});};
    action.enemyFallback=[](unsigned){return std::optional<unsigned>{};}; // Original synthetic scene has no eligible fallback.
    action.flashPalette=[&](unsigned slot){calls.push_back({1,slot});};
    action.restoreStatusPalette=[&](unsigned slot){calls.push_back({2,slot});};
    action.waitAnimation=[&](unsigned slot){calls.push_back({3,slot});};
    action.setAnimation=[&](unsigned slot,int sequence){calls.push_back({4,slot,sequence});};
    spell.message=[&](const std::string&,int id,int duration){if(id==0x10d)startBattleTopMessage(b,"",duration);else if(id==-3){startBattleTopMessage(b,"",duration);b.view().put32(0x7d74,0x3a);}}; // Null spell names; empty synthetic MP system message.
    spell.effect=[&](int bank,int entry,int base,int destination,int variant,int priority,int weapon,bool flip){calls.push_back({5,bank,entry,base,destination,variant,priority,weapon,flip,0});};
    std::array<BattlePlayerModel,13> models;for(auto& model:models)model.box={0,0};
    spell.targetList=[&](unsigned count,int mode,unsigned flags){return battleTargetIDs(b,count,mode,flags,models);};
    spell.effectDelay=[&](int delay){float elapsed=float(-delay);std::uint32_t bits;std::memcpy(&bits,&elapsed,4);calls.back().back()=bits;};
    spell.activateParameters=[&](bool wait){calls.push_back({7,wait});};
    spell.targetPalette=[](unsigned,unsigned,int){}; // Original objects have zero textures.
    while(std::getline(in,line)){
        std::istringstream row(line);std::string tag;row>>tag;
        if(tag=="C"){
            row>>kind>>attacker>>target;b={};game={};calls.clear();++profile;++counts[unsigned(kind)];
            game.magic[8];game.magic[21];game.members[0];game.items[420];game.commands[2];
        }else if(tag=="B"||tag=="M"||tag=="G"||tag=="J"||tag=="D"||tag=="L"){
            unsigned off,width;std::int64_t value;row>>off>>width>>value;
            auto v=tag=="B"?b.view():tag=="M"?game.members.at(0).view():tag=="J"?game.items.at(420).view():tag=="D"?game.commands.at(2).view():tag=="L"?game.magic.at(21).view():game.magic.at(8).view();put(v,off,width,std::uint64_t(value));
        }else if(tag=="N"){row>>stock;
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
            std::int32_t result;std::size_t draws,n;std::uint64_t image;row>>result>>draws>>image>>n;
            std::vector<std::vector<std::int64_t>> expected(n);
            for(auto& call:expected){unsigned count;row>>count;call.resize(count);for(auto& value:call)row>>value;}
            check(bool(row),"Truncated native expectation");
            std::int32_t actual=0;
            if(kind=='D')actual=calcBattleMagicDamage(b,game,attacker,target);
            else if(kind=='H')calcBattlePlainMagicHPDamage(b,game,attacker,target);
            else if(kind=='T')applyBattleSpellTargetDamage(b,game,attacker,target);
            else try{execBattleSpellAction(b,game,5,attacker,action,spell);}catch(const std::exception& e){throw std::runtime_error(std::string(e.what())+" profile "+std::to_string(profile)+" "+kind);}
            const auto where=" profile "+std::to_string(profile)+" "+kind;
            check(actual==result,"Original offensive Blue magic numeric result"+where);
            check(game.random.used()==draws,"Original offensive Blue magic RNG count"+where);
            if(hash(b.view().bytes())!=image){std::cerr<<"IMAGE actual="<<hash(b.view().bytes())<<" expected="<<image<<where<<'\n';throw std::runtime_error("Whole original offensive Blue magic battle image"+where);}
            check(calls==expected,"Original offensive Blue magic service order/arguments"+where);
        }else throw std::runtime_error("Unknown offensive Blue magic fixture row");
    }
    check(counts['D']==576&&counts['H']==576&&counts['T']==576&&counts['A']==1008&&counts['U']==864&&counts['E']==576,"Complete native Blue evidence");
    BattleMagicImage image;auto m=image.view();m.put8(0x10,16);m.put16(0x22,1);m.put16(0x24,1);m.put16(0x28,1);check(battleBlueHPMagicFamily(m),"Pure offensive Blue HP");
    m.put32(0x38,8);check(battleBlueHPMagicFamily(m),"Owned HP plus Stop");m.put16(0x48,138);m.put16(0x56,0x200);check(battleBlueHPMagicFamily(m),"Owned shared Blue priority");
    for(unsigned off:{0x34U,0x36U,0x3eU,0x40U,0x4cU}){auto copy=image;copy.view().put8(off,1);check(!battleBlueHPMagicFamily(copy.view()),"Mixed dependency stays bounded");}
    m.put32(0x38,0x10);check(!battleBlueHPMagicFamily(m),"Other mixed timed statuses stay bounded");m.put32(0x38,0);m.put16(0x28,6);check(!battleBlueHPMagicFamily(m),"Fixed damage remains separately bounded");
    std::cout<<"4176 original offensive Blue math and spell action images, RNG and ordered services matched\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
