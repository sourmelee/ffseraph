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
    check(argc==2,"Expected original basic ailment magic fixture");std::ifstream in(argv[1]);std::string line;std::getline(in,line);
    check(line=="SERAPH_AILMENT_MAGIC_ARM_V1","Basic ailment magic fixture version");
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
            std::int32_t result;std::size_t draws,n;std::uint64_t image;row>>result>>draws>>image>>n;
            std::vector<std::vector<std::int64_t>> expected(n);
            for(auto& call:expected){unsigned count;row>>count;call.resize(count);for(auto& value:call)row>>value;}
            check(bool(row),"Truncated native expectation");
            std::int32_t actual=0;
            if(kind=='Q')actual=calcBattleControlMagicStatus(b,target,timedKind,timedDuration,timedCount);
            else try{execBattleSpellAction(b,game,5,attacker,action,spell);}catch(const std::exception& e){throw std::runtime_error(std::string(e.what())+" profile "+std::to_string(profile)+" "+kind);}
            const auto where=" profile "+std::to_string(profile)+" "+kind;
            check(actual==result,"Original basic ailment magic numeric result"+where);
            check(game.random.used()==draws,"Original basic ailment magic RNG count"+where);
            if(hash(b.view().bytes())!=image){std::cerr<<"IMAGE actual="<<hash(b.view().bytes())<<" expected="<<image<<where<<'\n';throw std::runtime_error("Whole original basic ailment magic battle image"+where);}
            check(calls==expected,"Original basic ailment magic service order/arguments"+where);
        }else throw std::runtime_error("Unknown basic ailment magic fixture row");
    }
    check(counts['Q']==0&&counts['A']==384&&counts['U']==384&&counts['E']==256,"Complete original basic ailment evidence");
    BattleMagicImage base;auto m=base.view();m.put8(0x10,1);m.put16(0x28,2);m.put8(0x3e,2);m.put16(0x40,0x5f7f);
    check(battleAilmentMagicFamily(m),"Esuna includes owned basic cure bits");m.put16(0x40,0x5e00);check(!battleAilmentMagicFamily(m),"Basuna remains a separate unowned cure family");
    m.put16(0x40,0x80);check(!battleAilmentMagicFamily(m),"Revival remains guarded");m.put8(0x3e,1);m.put16(0x40,0x200);check(!battleAilmentMagicFamily(m),"Sleep remains guarded");
    m.put16(0x40,8);check(battleAilmentMagicFamily(m),"Pure basic status family");m.put16(0x48,1);check(!battleAilmentMagicFamily(m),"Shared status effects remain guarded");
    m.put16(0x48,0);m.put8(0x10,7);m.put16(0x40,0x4000);check(battleAilmentMagicFamily(m),"Learned Curse uses the shared ailment owner");
    m.put32(0x38,0x20);check(battleAilmentMagicFamily(m),"Learned Curse also queues its native timed status");
    m.put32(0x38,0x40);check(!battleAilmentMagicFamily(m),"Unreviewed Curse and timed-factor combinations remain guarded");
    m.put32(0x38,0);
    m.put16(0x40,8);check(!battleAilmentMagicFamily(m),"Unreviewed category 7 ailments remain guarded");
    std::cout<<"1024 original ailment/cure spell actions; complete images, RNG and services matched; family guards passed\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
