#include "battle_spells.h"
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
    check(argc==2,"Expected original physical magic fixture");std::ifstream in(argv[1]);std::string line;std::getline(in,line);
    const bool weaponStatus=line=="SERAPH_WEAPON_STATUS_MAGIC_ARM_V1";
    const bool shared=line=="SERAPH_SHARED_PHYSICAL_MAGIC_ARM_V1";
    check(weaponStatus||shared||line=="SERAPH_PHYSICAL_MAGIC_ARM_V1","Physical magic fixture version");
    BattleState b;BattlePersistentState game;char kind=0;unsigned attacker=0,target=0,profile=0;std::array<unsigned,256> counts{};
    std::vector<std::vector<std::int64_t>> calls;
    BattleActionServices action;BattleSpellServices spell;
    action.flashPalette=[&](unsigned slot){calls.push_back({1,slot});};
    action.restoreStatusPalette=[&](unsigned slot){calls.push_back({2,slot});};
    action.waitAnimation=[&](unsigned slot){calls.push_back({3,slot});};
    action.setAnimation=[&](unsigned slot,int sequence){calls.push_back({4,slot,sequence});};
    spell.message=[](const std::string&,int,int){}; // Null native names in these profiles.
    spell.effect=[&](int bank,int entry,int base,int destination,int variant,int priority,int weapon,bool flip){calls.push_back({5,bank,entry,base,destination,variant,priority,weapon,flip});};
    while(std::getline(in,line)){
        std::istringstream row(line);std::string tag;row>>tag;
        if(tag=="C"){
            row>>kind>>attacker>>target;b={};game={};calls.clear();++profile;++counts[unsigned(kind)];
            game.magic[336];game.members[0];
        }else if(tag=="B"||tag=="M"||tag=="G"){
            unsigned off,width;std::int64_t value;row>>off>>width>>value;
            auto v=tag=="B"?b.view():tag=="M"?game.members.at(0).view():game.magic.at(336).view();put(v,off,width,std::uint64_t(value));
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
            else if(kind=='H')calcBattlePhysicalMagicHPDamage(b,game,attacker,target);
            else if(kind=='S'){
                check(battleWeaponStatusMagicFamily(game.magic.at(336).view()),"Owned weapon and status profile");
                applyBattleSpellTargetDamage(b,game,attacker,target);
            }else execBattleSpellAction(b,game,5,attacker,action,spell);
            const auto where=" profile "+std::to_string(profile)+" "+kind;
            check(actual==result,"Original physical magic numeric result"+where);
            check(game.random.used()==draws,"Original physical magic RNG count"+where);
            if(hash(b.view().bytes())!=image){std::cerr<<"IMAGE actual="<<hash(b.view().bytes())<<" expected="<<image<<where<<'\n';throw std::runtime_error("Whole original physical magic battle image"+where);}
            check(calls==expected,"Original physical magic service order/arguments"+where);
        }else throw std::runtime_error("Unknown physical magic fixture row");
    }
    if(weaponStatus){
        check(profile==84&&counts['S']==84,"Complete original weapon and status evidence");
        BattlePersistentState persistent;
        auto m=persistent.magic[336].view();
        m.put8(0x10,17);m.put16(0x22,1);m.put16(0x24,1);m.put16(0x28,8);m.put32(0x38,0x10000);
        BattleState state;state.actor(5).put32(0x46c,336);
        const auto before=hash(state.view().bytes());
        bool stopped=false;
        try{execBattleSpellAction(state,persistent,5,5,{},{});}catch(const Unsupported&){stopped=true;}
        check(stopped&&hash(state.view().bytes())==before&&persistent.random.used()==0,"ATB reset stays outside the weapon and status family");
        std::cout<<"84 original ARM weapon and status profiles matched full battle images and RNG counts\n";
        return 0;
    }
    if(shared){
        check(profile==8&&counts['U']==4&&counts['E']==4,"Complete shared physical magic evidence");
        std::cout<<"8 original ARM shared physical magic profiles matched battle images, RNG, targets and effect calls\n";
        return 0;
    }
    check(counts['D']==128&&counts['H']==64&&counts['A']==40&&counts['U']==48&&counts['E']==32,"Complete original physical magic evidence");
    // Predicate boundaries reject unsupported dependencies before payment, RNG,
    // stack writes, target changes or a presentation callback.
    for(unsigned field:{0x22U,0x24U,0x28U,0x34U,0x36U,0x38U,0x3eU,0x42U,0x48U,0x4aU,0x4cU,0x52U,0x53U,0x54U,0x55U,0x56U}){
        BattleState state;BattlePersistentState persistent;auto a=state.actor(5),m=persistent.magic[336].view();
        a.put32(0x46c,336);a.put32(0x508,2);a.put32(0x38,999);m.put16(0x22,1);m.put16(0x24,1);m.put16(0x28,8);
        if(field==0x22)m.put16(field,2);else if(field==0x24)m.put16(field,2);else if(field==0x28)m.put16(field,1);else m.put8(field,1);
        const auto before=hash(state.view().bytes());bool stopped=false;
        try{execBattleSpellAction(state,persistent,5,5,{},{});}catch(const Unsupported&){stopped=true;}
        check(stopped&&hash(state.view().bytes())==before&&persistent.random.used()==0,"Unowned spell dependency preflight");
    }
    std::cout<<"312 original ARM physical magic profiles: full battle images, damage, RNG, attribution, targets and action/service phases matched\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
