#include "battle_spells.h"
#include <fstream>
#include <iostream>
#include <sstream>

// BSC ATTACK sub-operations 1 (INT) / 2 (MND): the operand decode, and
// applyBattleTargetNormalMagicAttack against original ARM SetTargetNormalMagicAttack images
// (tools/export_script_magic_arm.py).
using namespace seraph;
namespace {
void check(bool ok,const std::string& why){if(!ok)throw std::runtime_error(why);}
std::uint64_t hash(const Bytes& bytes){std::uint64_t n=14695981039346656037ULL;for(auto c:bytes.data)n=(n^c)*1099511628211ULL;return n;}
void put(BattleImageView v,unsigned off,unsigned width,std::uint64_t value){
    if(width==1)v.put8(off,value);else if(width==2)v.put16(off,value);else if(width==4)v.put32(off,value);else throw std::runtime_error("Fixture write width");
}
}
int main(int argc,char** argv){try{
    check(argc==2,"Expected original script magic fixture");std::ifstream in(argv[1]);std::string line;std::getline(in,line);
    check(line=="SERAPH_SCRIPT_MAGIC_ARM_V1","script magic fixture version");
    BattleState b;BattlePersistentState game;int variant=0,base=0;unsigned attacker=0,target=0,useInt=0,heal=0,profiles=0;
    while(std::getline(in,line)){
        std::istringstream row(line);std::string tag;row>>tag;
        if(tag=="C"){row>>variant>>attacker>>target>>useInt>>heal>>base;b={};game={};game.members[0];++profiles;}
        else if(tag=="B"||tag=="M"){unsigned off,width;std::int64_t value;row>>off>>width>>value;put(tag=="B"?b.view():game.members.at(0).view(),off,width,std::uint64_t(value));}
        else if(tag=="P"){unsigned off,slot;row>>off>>slot;b.view().put64(off,battleActorHandle(int(slot)));}
        else if(tag=="MP"){unsigned slot;row>>slot;b.actor(slot).put64(8,1);}
        else if(tag=="O"){unsigned slot;row>>slot;b.actor(slot).put64(0x648,slot+1);}
        else if(tag=="R"){std::vector<std::uint32_t> raw;std::uint32_t n;while(row>>n)raw.push_back(n);game.random.inject(raw);}
        else if(tag=="E"){
            std::size_t draws;std::uint64_t image;row>>draws>>image;check(bool(row),"Truncated original expectation");
            const auto where=" variant "+std::to_string(variant)+" "+std::to_string(attacker)+">"+std::to_string(target)+" int="+std::to_string(useInt)+" heal="+std::to_string(heal)+" base="+std::to_string(base);
            applyBattleTargetNormalMagicAttack(b,game,attacker,useInt!=0,heal!=0,base);
            check(game.random.used()==draws,"Original normal magic attack RNG count"+where);
            check(hash(b.view().bytes())==image,"Whole original normal magic attack image"+where);
        }else throw std::runtime_error("Unknown script magic fixture row");
    }
    check(profiles==312,"Complete original script magic matrix");
    {   // Retail operand layout: sub, heal flag, p3, power indirection, s16 power, base indirection, s16 base, element, race, s16 status.
        const Bytes direct{{0x6e,2,1,0,0,0x00,0x50,0,0xff,0x9c,0x40,0x80,0x00,0x01,0xff}};State s;s.selectedSlot=3;std::vector<int> got;
        s.scriptNormalMagicAttack=[&](int k,bool intelligence,bool heals,int power,int amount,unsigned element,unsigned race,int status){got={k,intelligence,heals,power,amount,int(element),int(race),status};};
        ScriptMachine vm(direct,0,0,direct.data.size());check(vm.step(s).next==14,"ATK_MAGIC is fourteen bytes");
        check(got==std::vector<int>{3,0,1,80,-100,0x40,0x80,1},"ATK_MAGIC operands");
        const Bytes indirect{{0x6e,1,0,0,1,0x00,0x02,1,0x00,0x05,0,0,0x00,0x00,0xff}};State t;t.selectedSlot=0;t.variables[2]=77;t.variables[5]=-9;got.clear();
        t.scriptNormalMagicAttack=s.scriptNormalMagicAttack;ScriptMachine vm2(indirect,0,0,indirect.data.size());vm2.step(t);
        check(got==std::vector<int>{0,1,0,77,-9,0,0,0},"ATK_MAGIC reads power and base from script variables");
        State u;u.selectedSlot=0;u.scriptMagicAttack=[](int,int,int){};ScriptMachine vm3(direct,0,0,direct.data.size());bool stopped=false;
        try{vm3.step(u);}catch(const Unsupported&){stopped=true;}check(stopped,"ATK_MAGIC keeps its archived stop without a service");
    }
    {   // Value bank 1: the selected actor's script words (FFOracle battle_scripts.md, value banks).
        const Bytes write{{8,1,0,0,0,2,0,0,0,0,0,41,0xff}},add{{8,3,0,0,0,7,1,1,0,0,0,2,0xff}};
        State s;s.selectedSlot=4;std::array<std::int32_t,16> words{};
        s.actorVariableRead=[&](int k,std::uint32_t key){check(k==4,"Actor variable owner");return words.at(key);};
        s.actorVariableWrite=[&](int k,std::uint32_t key,std::int32_t value){check(k==4,"Actor variable owner");words.at(key)=value;};
        ScriptMachine vm(write,0,0,write.data.size());check(vm.step(s).next==12&&words[2]==41,"actor_var[2] = 41");
        s.variables[7]=1;ScriptMachine vm2(add,0,0,add.data.size());vm2.step(s);check(s.variables[7]==42,"var[7] += actor_var[2]");
        State none;none.selectedSlot=4;ScriptMachine vm3(write,0,0,write.data.size());bool stopped=false;
        try{vm3.step(none);}catch(const Unsupported& e){stopped=std::string(e.what())=="BSC_SetValue type 1";}check(stopped,"Value bank 1 keeps its archived stop without a service");
        const Bytes outside{{8,1,0,0,0,16,0,0,0,0,0,1,0xff}};ScriptMachine vm4(outside,0,0,outside.data.size());stopped=false;
        try{vm4.step(s);}catch(const Unsupported&){stopped=true;}check(stopped,"Only the sixteen script words are writable");
    }
    std::cout<<profiles<<" original normal magic attack images and RNG counts matched; ATK_MAGIC and actor-variable decode checked\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
