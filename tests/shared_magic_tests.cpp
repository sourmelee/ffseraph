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
    check(argc==2,"Expected original factor-status magic fixture");std::ifstream in(argv[1]);std::string line;std::getline(in,line);
    check(line=="SERAPH_SHARED_MAGIC_ARM_V1","Factor-status magic fixture version");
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
            check(actual==result,"Original factor-status magic numeric result"+where);
            check(game.random.used()==draws,"Original factor-status magic RNG count"+where);
            if(hash(b.view().bytes())!=image){std::cerr<<"IMAGE actual="<<hash(b.view().bytes())<<" expected="<<image<<where<<'\n';throw std::runtime_error("Whole original factor-status magic battle image"+where);}
            check(calls==expected,"Original factor-status magic service order/arguments"+where);
        }else throw std::runtime_error("Unknown factor-status magic fixture row");
    }
    check(counts['Q']==0&&counts['A']==384&&counts['U']==384&&counts['E']==512,"Complete original factor-status evidence");
    for(unsigned mode=0;mode<3;++mode){BattleState state;BattlePersistentState data;auto m=data.magic[8].view();m.put8(0x10,2);m.put16(0x22,1);m.put16(0x24,1);m.put16(0x28,1);m.put16(0x48,1);m.put16(0x4a,1);auto a=state.actor(0);a.put32(0x46c,8);a.put32(0x508,12);a.put32(0x510,1);state.view().put32(0x7e9c,1);state.view().put64(0x7ea0,battleActorHandle(5));
        if(mode==0)m.put16(0x34,97);if(mode==1)state.actor(5).put32(0xbc,4);if(mode==2)m.put8(0x10,12); // 0.1.209: category 8 with this shape is a technique record
        const auto before=state.words;bool rejected=false;unsigned effects=0;BattleSpellServices callbacks;callbacks.retainReflectionBoundary=true;callbacks.effect=[&](int,int,int,int,int,int,int,bool){++effects;};
        try{execBattleSpellAction(state,data,5,0,{},callbacks);}catch(const Unsupported&){rejected=true;}
        check(rejected&&state.words==before&&!effects&&data.random.used()==0,"Script/Reflect/unowned category guard before mutation or allocation");
    }
    for(bool shared:{false,true}){BattleState state;BattlePersistentState data;auto m=data.magic[25].view();m.put8(0x10,2);m.put16(0x22,1);m.put16(0x24,1);m.put16(0x28,1);m.put16(0x46,1);if(shared)m.put16(0x4a,1);
        auto a=state.actor(0);a.put32(0x46c,25);a.put32(0x508,12);a.put32(0x510,1);state.view().put32(0x7e9c,2);state.view().put64(0x7ea0,battleActorHandle(5));state.view().put64(0x7ea8,battleActorHandle(6));state.actor(5).put32(0xbc,0x101);state.actor(6).put32(0xbc,4);
        const auto before=state.words;unsigned calls=0;bool rejected=false;BattleSpellServices callbacks;callbacks.retainReflectionBoundary=true;callbacks.effect=[&](int,int,int,int,int,int,int,bool){++calls;};
        try{execBattleSpellAction(state,data,5,0,{},callbacks);}catch(const Unsupported&){rejected=true;}
        check(rejected&&state.words==before&&calls==(shared?0U:1U),"Old per-target partial Reflect boundary preserved; new shared preflight rejects before allocation");
    }
    std::cout<<"1280 original ARM shared spell action profiles, whole images, RNG and effect timing matched; legacy/shared Reflect ordering and retained dependency guards passed\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
