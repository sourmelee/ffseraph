#include "battle_utility.h"
#include "battle_attack_factor.h"
#include "battle_spells.h"
#include "battle_poison.h"
#include "battle_action_request.h"
#include <fstream>
#include <iostream>
#include <sstream>
using namespace seraph;
namespace {
void check(bool ok,const std::string& why){if(!ok)throw std::runtime_error(why);}
std::uint64_t hash(const Bytes& data){std::uint64_t n=14695981039346656037ULL;for(auto x:data.data)n=(n^x)*1099511628211ULL;return n;}
void put(BattleImageView v,unsigned p,unsigned w,std::int64_t n){if(w==1)v.put8(p,n);else if(w==2)v.put16(p,n);else if(w==4)v.put32(p,n);else if(w==8)v.put64(p,n);else throw std::runtime_error("Fixture width");}
}
int main(int argc,char** argv){try{
    check(argc==2,"Expected original utility fixture");std::ifstream in(argv[1]);std::string line;std::getline(in,line);check(line=="SERAPH_ATTACK_FACTOR_ARM_V1","Utility fixture version");
    BattleState b;BattlePersistentState g;char kind=0;unsigned k=0,type=0,count=0,party=0,cases=0,calls=0;int duration=0;std::array<unsigned,256> profiles{};
    while(std::getline(in,line)){std::istringstream row(line);std::string tag;row>>tag;
        if(tag=="C"){row>>kind>>k>>type>>duration>>count>>party;b={};g={};g.magic[8];++cases;++profiles[unsigned(kind)];}
        else if(tag=="B"||tag=="G"){unsigned p,w;std::int64_t n;row>>p>>w>>n;put(tag=="B"?b.view():g.magic.at(8).view(),p,w,n);}
        else if(tag=="P"){unsigned p,a;row>>p>>a;b.view().put64(p,battleActorHandle(int(a)));}
        else if(tag=="M"){unsigned a;bool equipped;row>>a>>equipped;b.actor(a).put64(8,a+1);auto m=g.members[int(a)].view();if(equipped){m.put16(0x4e,1);g.items[1].view().put16(0x26,0x4000);}}
        else if(tag=="X"){unsigned a;row>>a;b.actor(a).put32(0x46c,1);g.magic[1]=g.magic.at(8);}
        else if(tag=="R"){std::vector<std::uint32_t> raw;std::uint32_t n;while(row>>n)raw.push_back(n);row.clear();g.random.inject(raw);}
        else if(tag=="E"){int expected;unsigned draws,n;std::uint64_t image;row>>expected>>draws>>image>>n;std::vector<unsigned> events(n);for(auto& e:events)row>>e;std::vector<unsigned> actual;int result=0;++calls;
            if(kind=='Q')result=queueBattleAttackFactor(b,k,duration,count);
            else if(kind=='S')result=setBattleAttackFactor(b,k,duration);
            else if(kind=='I')result=checkBattleAttackFactorInterval(b,k);
            else if(kind=='N'){BattleControlServices control;control.attackFactor=true;result=advanceBattlePoisonInterval(b,[&](unsigned a){actual.push_back(a);},control,&g.random);}
            else if(kind=='R')result=setBattleRandomTarget(b,g,party,int(type),count);
            else if(kind=='F')result=checkBattleMagicReflect(b,g,party,k,type);
            else if(kind=='H')setBattleMagicHits(b,g,party,k);
            else if(kind=='B')selectBattleReflectedTargets(b);
            else if(kind=='D'||kind=='L')applyBattleSpellTargetDamage(b,g,k,type);
            else throw std::runtime_error("Unknown original utility phase");
            if(result!=expected||g.random.used()!=draws||hash(b.view().bytes())!=image||events!=actual){std::cerr<<"CASE "<<cases<<" "<<kind<<" call="<<calls<<" result="<<result<<'/'<<expected<<" RNG="<<g.random.used()<<'/'<<draws<<" image="<<hash(b.view().bytes())<<'/'<<image<<" waits=";for(auto a:actual)std::cerr<<a<<',';std::cerr<<" expected=";for(auto a:events)std::cerr<<a<<',';std::cerr<<'\n';throw std::runtime_error("Original whole-image/result/RNG/service comparison");}
        }else throw std::runtime_error("Unknown utility fixture row");
        check(bool(row),"Truncated utility fixture row");std::string extra;check(!(row>>extra),"Unexpected utility fixture columns");
    }
    check(profiles['Q']==256&&profiles['S']==256&&profiles['I']==256&&profiles['N']==128&&calls==2048,"Complete original attack-factor matrix");
    BattleState state;auto a=state.actor(0);a.put8(0,1);a.put32(0x138,16);a.put32(0x140,40);a.put32(0x144,32);a.put32(0x14c,32);a.put32(0x1b8,1);const auto before=state.words;BattleControlServices owner;owner.attackFactor=true;bool rejected=false;
    try{advanceBattlePoisonInterval(state,{},owner);}catch(const Unsupported&){rejected=true;}check(rejected&&state.words==before,"Missing attack-factor expiry animation preflights before mutation");
    std::cout<<calls<<" original attack-factor calls matched complete images and ordered expiry requests\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
