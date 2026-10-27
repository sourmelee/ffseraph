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
    check(argc==2,"Expected original consumable magic fixture");std::ifstream in(argv[1]);std::string line;std::getline(in,line);
    check(line=="SERAPH_CONSUMABLE_MAGIC_ARM_V1","consumable magic fixture version");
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
    spell.targetPalette=[](unsigned,unsigned,int){}; // Original objects have zero textures.
    while(std::getline(in,line)){
        std::istringstream row(line);std::string tag;row>>tag;
        if(tag=="C"){
            row>>kind>>attacker>>target;b={};game={};calls.clear();++profile;++counts[unsigned(kind)];
            game.magic[8];game.members[0];game.items[420];game.commands[2];
        }else if(tag=="B"||tag=="M"||tag=="G"||tag=="J"||tag=="D"){
            unsigned off,width;std::int64_t value;row>>off>>width>>value;
            auto v=tag=="B"?b.view():tag=="M"?game.members.at(0).view():tag=="J"?game.items.at(420).view():tag=="D"?game.commands.at(2).view():game.magic.at(8).view();put(v,off,width,std::uint64_t(value));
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
            if(kind=='Q')actual=calcBattleControlMagicStatus(b,target,timedKind,timedDuration,timedCount);
            else try{execBattleSpellAction(b,game,5,attacker,action,spell);}catch(const std::exception& e){throw std::runtime_error(std::string(e.what())+" profile "+std::to_string(profile)+" "+kind);}
            const auto where=" profile "+std::to_string(profile)+" "+kind;
            check(actual==result,"Original consumable magic numeric result"+where);
            check(game.random.used()==draws,"Original consumable magic RNG count"+where);
            if(hash(b.view().bytes())!=image){std::cerr<<"IMAGE actual="<<hash(b.view().bytes())<<" expected="<<image<<where<<'\n';throw std::runtime_error("Whole original consumable magic battle image"+where);}
            check(calls==expected,"Original consumable magic service order/arguments"+where);
        }else throw std::runtime_error("Unknown consumable magic fixture row");
    }
    check(counts['A']==448&&counts['U']==384&&counts['E']==256,"Complete original consumable phase matrix");
    BattleMagicImage image;auto m=image.view();m.put16(0x22,1);m.put16(0x24,2);m.put16(0x28,6);m.put16(0x42,0x134);check(battleConsumableMagicFamily(m),"Fixed HP item family");m.put16(0x22,2);check(battleConsumableMagicFamily(m),"Fixed MP item family");m.put16(0x36,1);check(!battleConsumableMagicFamily(m),"Scripted item remains guarded");
    {BattleState state;BattlePersistentState g;auto a=state.actor(0);a.put32(0x508,2);a.put32(0x46c,420);a.put32(0x468,2);g.magic[8]=image;g.magic[8].view().put16(0x36,0);auto item=g.items[420].view();item.put16(0x1c,8);item.put16(0x20,4);const auto before=state.words;g.random.inject({1});bool rejected=false;
     try{execBattleSpellAction(state,g,5,0,{},{});}catch(const Unsupported& e){rejected=std::string(e.what())=="Item-borne magic requires its original inventory owner";}check(rejected&&state.words==before&&!g.random.used(),"Missing inventory services reject before mutation or RNG");
     state.view().put64(0x6d70,battleActorHandle(0));check(battleConsumableLegacyOwned(state,g),"Only exact failing consumable request may migrate");item.put8(0x10,9);check(!battleConsumableLegacyOwned(state,g),"Unowned raw weapon retains its old partial state");
     a.put32(0x468,1);a.put32(0x46c,8);const auto spellBefore=state.words;rejected=false;try{execBattleSpellAction(state,g,5,0,{},{});}catch(const Unsupported& e){rejected=std::string(e.what())=="Spell 8 execution requires its native family owner";}check(rejected&&state.words==spellBefore&&!g.random.used(),"Item effect records do not unlock unrelated learned/enemy spell contexts");}
    std::cout<<"1088 original consumable phases; complete battle images, RNG, stock/consume order and boundaries matched\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
