#include "battle_spells.h"
#include "battle_controls.h"
#include "battle_message.h"
#include <fstream>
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
    check(argc==2,"Expected original plain HP magic fixture");std::ifstream in(argv[1]);std::string line;std::getline(in,line);
    check(line=="SERAPH_HP_MAGIC_ARM_V1","Plain HP magic fixture version");
    BattleState b;BattlePersistentState game;char kind=0;unsigned attacker=0,target=0,profile=0;std::array<unsigned,256> counts{};
    std::vector<std::vector<std::int64_t>> calls;
    BattleActionServices action;BattleSpellServices spell;
    action.flashPalette=[&](unsigned slot){calls.push_back({1,slot});};
    action.restoreStatusPalette=[&](unsigned slot){calls.push_back({2,slot});};
    action.waitAnimation=[&](unsigned slot){calls.push_back({3,slot});};
    action.setAnimation=[&](unsigned slot,int sequence){calls.push_back({4,slot,sequence});};
    spell.message=[&](const std::string&,int id,int duration){if(id==0x10d)startBattleTopMessage(b,"",duration);}; // Null spell names; empty synthetic MP system message.
    spell.effect=[&](int bank,int entry,int base,int destination,int variant,int priority,int weapon,bool flip){calls.push_back({5,bank,entry,base,destination,variant,priority,weapon,flip});};
    std::array<BattlePlayerModel,13> models;for(auto& model:models)model.box={0,0};
    spell.targetList=[&](unsigned count,int mode,unsigned flags){return battleTargetIDs(b,count,mode,flags,models);};
    spell.targetPalette=[](unsigned,unsigned,int){}; // Original objects have zero textures.
    while(std::getline(in,line)){
        std::istringstream row(line);std::string tag;row>>tag;
        if(tag=="C"){
            row>>kind>>attacker>>target;b={};game={};calls.clear();++profile;++counts[unsigned(kind)];
            game.magic[25];game.members[0];
        }else if(tag=="B"||tag=="M"||tag=="G"){
            unsigned off,width;std::int64_t value;row>>off>>width>>value;
            auto v=tag=="B"?b.view():tag=="M"?game.members.at(0).view():game.magic.at(25).view();put(v,off,width,std::uint64_t(value));
        }else if(tag=="P"){
            unsigned off,slot;row>>off>>slot;b.view().put64(off,battleActorHandle(int(slot)));
        }else if(tag=="MP"){
            unsigned slot;row>>slot;b.actor(slot).put64(8,1);
        }else if(tag=="O"){
            unsigned slot;row>>slot;b.actor(slot).put64(0x648,slot+1);
        }else if(tag=="R"){
            std::vector<std::uint32_t> raw;std::uint32_t n;while(row>>n)raw.push_back(n);game.random.inject(raw);
        }else if(tag=="E"){
            std::int32_t result;std::size_t draws,n;std::uint64_t image;row>>result>>draws>>image>>n;
            std::vector<std::vector<std::int64_t>> expected(n);
            for(auto& call:expected){unsigned count;row>>count;call.resize(count);for(auto& value:call)row>>value;}
            check(bool(row),"Truncated native expectation");
            std::int32_t actual=0;
            if(kind=='D')actual=calcBattleMagicDamage(b,game,attacker,target);
            else if(kind=='H')calcBattlePlainMagicHPDamage(b,game,attacker,target);
            else try{execBattleSpellAction(b,game,5,attacker,action,spell);}catch(const std::exception& e){throw std::runtime_error(std::string(e.what())+" profile "+std::to_string(profile)+" "+kind);}
            const auto where=" profile "+std::to_string(profile)+" "+kind;
            check(actual==result,"Original plain HP magic numeric result"+where);
            check(game.random.used()==draws,"Original plain HP magic RNG count"+where);
            if(hash(b.view().bytes())!=image){std::cerr<<"IMAGE actual="<<hash(b.view().bytes())<<" expected="<<image<<where<<'\n';throw std::runtime_error("Whole original plain HP magic battle image"+where);}
            check(calls==expected,"Original plain HP magic service order/arguments"+where);
        }else throw std::runtime_error("Unknown plain HP magic fixture row");
    }
    check(counts['D']==128&&counts['H']==128&&counts['A']==96&&counts['U']==96&&counts['E']==64,"Complete original plain HP magic evidence");
    // Reject each unowned dependency before MP, RNG or action state changes.
    for(unsigned field:{0x10U,0x22U,0x24U,0x28U,0x34U,0x36U,0x38U,0x3eU,0x42U,0x48U,0x4aU,0x4cU,0x52U,0x53U,0x54U,0x56U}){
        BattleState state;BattlePersistentState persistent;auto a=state.actor(0),m=persistent.magic[25].view();
        a.put32(0x46c,25);a.put32(0x508,2);a.put32(0x38,999);m.put8(0x10,2);m.put16(0x22,1);m.put16(0x24,1);m.put16(0x28,1);
        if(field==0x10)m.put8(field,16);else if(field==0x22)m.put16(field,2);else if(field==0x24||field==0x28)m.put16(field,3);
        else if(field==0x42)m.put16(field,2);else if(field==0x52||field==0x53)m.put8(field,28);else if(field==0x54)m.put8(field,3);
        else if(field==0x56)m.put8(field,2); // Bit0 black prelude is owned; bit1 priority/shared effect is not.
        else if(field==0x48||field==0x4a)m.put16(field,0x8000);else m.put8(field,1);
        const auto before=hash(state.view().bytes());bool stopped=false;
        BattleSpellServices compatibility;compatibility.retainHPFamilyBoundary=field==0x42||field==0x28||field==0x10;
        try{execBattleSpellAction(state,persistent,5,0,{},compatibility);}catch(const Unsupported&){stopped=true;}
        check(stopped&&hash(state.view().bytes())==before&&persistent.random.used()==0,"Unowned HP spell dependency preflight");
    }
    // A newly enabled record retains the exact old family gate on the final
    // legacy failure tick, before any callee, cost, target or action mutation.
    BattleState legacy;BattlePersistentState persistent;auto a=legacy.actor(0),m=persistent.magic[25].view();
    a.put32(0x46c,25);a.put32(0x508,2);a.put32(0x38,100);m.put8(0x10,2);m.put16(0x22,1);m.put16(0x24,1);m.put16(0x28,1);
    const auto before=hash(legacy.view().bytes());BattleSpellServices compatibility;compatibility.retainHPFamilyBoundary=true;std::string reason;
    try{execBattleSpellAction(legacy,persistent,5,0,{},compatibility);}catch(const Unsupported& e){reason=e.what();}
    check(reason=="Spell 25 execution requires its native family owner"&&hash(legacy.view().bytes())==before&&persistent.random.used()==0,"Exact old family gate ordering/message");
    for(unsigned flags:{0x40U,0x800U,0x8000U}){
        auto copy=legacy;auto data=persistent;data.magic.at(25).view().put16(0x42,flags);const auto image=hash(copy.view().bytes());bool stopped=false;
        try{execBattleSpellAction(copy,data,5,0,{},{});}catch(const Unsupported&){stopped=true;}
        check(stopped&&hash(copy.view().bytes())==image&&data.random.used()==0,"Unowned high-cap/special flag retains preflight boundary");
    }
    for(unsigned kind=0;kind<3;++kind){
        BattleState state;BattlePersistentState data;auto a=state.actor(0),t=state.actor(5),m=data.magic[25].view();
        a.put8(0,1);a.put32(4,0);a.put32(0x14,0);a.put32(0x46c,25);a.put32(0x468,1);a.put32(0x508,11);a.put32(0x434,4);a.put64(0x448,6);a.put32(0x38,100);
        t.put8(0,1);t.put32(4,5);t.put32(0x14,1);t.put32(0x30,700);t.put64(0x648,6);
        m.put8(0x10,2);m.put16(0x22,1);m.put16(0x24,1);m.put16(0x28,1);m.put16(0x42,0x205);
        if(kind==0)t.put32(0xb8,0x20);else if(kind==1)t.put32(0xb8,0x10000000);else t.put32(0xc0,0x100000);
        BattleSpellServices compatibility;compatibility.retainReflectionBoundary=true;
        std::string reason;try{execBattleSpellAction(state,data,5,0,{},compatibility);}catch(const Unsupported& e){reason=e.what();}
        const std::string expected=kind==0?"Spell Reflect requires its native bounce owner":kind==1?"Spell Runic interception requires its native effect/refund owner":"Spell Runic chant interruption requires its native refund owner";
        check(reason==expected&&a.i32(0x38)==100&&t.i32(0x30)==700&&!t.i32(0xc8)&&!t.i32(0x1a4)&&data.random.used()==0,"Active Reflect/Runic/refund dependencies retain their explicit boundary");
    }
    std::cout<<"512 original ARM plain HP magic profiles: full battle images, numeric/healing/absorption, RNG, attribution, targets, costs/seals and action/tint phases matched\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
