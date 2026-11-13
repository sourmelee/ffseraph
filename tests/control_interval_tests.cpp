#include "battle_control.h"
#include "battle_poison.h"
#include <fstream>
#include <iostream>
#include <sstream>
using namespace seraph;
namespace {
void check(bool ok,const std::string& why){if(!ok)throw std::runtime_error(why);}
std::uint64_t hash(const Bytes& bytes){std::uint64_t n=14695981039346656037ULL;for(auto c:bytes.data)n=(n^c)*1099511628211ULL;return n;}
void put(BattleImageView v,unsigned p,unsigned width,std::int64_t n){if(width==1)v.put8(p,n);else if(width==2)v.put16(p,n);else if(width==4)v.put32(p,n);else if(width==8)v.put64(p,n);else throw std::runtime_error("Fixture width");}
}
int main(int argc,char** argv){try{
    check(argc==2,"Expected original factor fixture");std::ifstream in(argv[1]);std::string line;std::getline(in,line);check(line=="SERAPH_CONTROL_INTERVAL_ARM_V1","Factor fixture format");
    BattleState b;char kind=0;unsigned slot=0,type=0,cases=0;int duration=0;std::array<unsigned,256> counts{};
    while(std::getline(in,line)){std::istringstream row(line);std::string tag;row>>tag;
        if(tag=="C"){row>>kind>>slot>>type>>duration;b={};++cases;++counts[unsigned(kind)];}
        else if(tag=="B"){unsigned p,width;std::int64_t n;row>>p>>width>>n;put(b.view(),p,width,n);}
        else if(tag=="P"){unsigned p,k;row>>p>>k;b.view().put64(p,battleActorHandle(int(k)));}
        else if(tag=="E"){unsigned expected,n;std::uint64_t image;row>>expected>>image>>n;std::vector<unsigned> calls(n);for(auto& k:calls)row>>k;std::vector<unsigned> actual;
            BattleControlServices service;service.waitAnimation=[&](unsigned k){actual.push_back(k*4+1);};service.deadCharacter=[&](unsigned k,bool hook){check(hook,"Native death script check flag");actual.push_back(k*4+2);};service.clearWaitEffect=[&](unsigned k){actual.push_back(k*4+3);};
            const int result=kind=='S'?setBattleControlStatus(b,slot,type,duration,service):kind=='T'?checkBattleControlInterval(b,slot,type,service):advanceBattlePoisonInterval(b,service.waitAnimation,service);
            if(result!=int(expected)||hash(b.view().bytes())!=image||actual!=calls){std::cerr<<"CASE "<<cases<<" "<<kind<<" result="<<result<<" expected="<<expected<<" hash="<<hash(b.view().bytes())<<" expectedhash="<<image<<'\n';throw std::runtime_error("Native factor full-image/result/service comparison");}
        }else throw std::runtime_error("Unknown factor fixture row");
        check(bool(row),"Truncated factor row");std::string extra;check(!(row>>extra),"Unexpected factor fixture columns");
    }
    check(counts['S']==288&&counts['T']==576&&counts['I']==256,"Complete original Regen/periodic matrix");
    const auto neutral=[](){BattleState s;auto a=s.actor(0);a.put8(0,1);a.put32(0x2c,1010);a.put32(0x30,500);a.put32(0x138,16);a.put32(0x140,32);a.put32(0x144,32);a.put32(0x14c,32);s.view().put32(0x7de0,90);return s;};
    for(unsigned kind=0;kind<5;++kind){auto s=neutral();auto a=s.actor(0);
        if(kind==0){s.view().put32(0x14c,1);s.view().put32(0x120,-255);}
        if(kind==1){s.view().put32(0x14c,1);a.put32(0x14,2);}
        if(kind==2){a.put32(0xb8,0x20);a.put32(0x1e0,1);}
        if(kind==3)a.put32(0x9c,1U<<13);
        if(kind==4)a.put32(0x140,40);
        const auto before=s.words;bool rejected=false;try{advanceBattlePoisonInterval(s,[](unsigned){});}catch(const Unsupported&){rejected=true;}
        check(rejected&&s.words==before,"Unowned periodic death/side or status owner rejects before mutation");
    }
    auto critical=neutral();critical.actor(0).put32(0x30,1);critical.view().put32(0x14c,1);const auto before=critical.words;bool rejected=false;
    try{advanceBattlePoisonInterval(critical);}catch(const Unsupported&){rejected=true;}
    check(rejected&&critical.words==before,"Missing periodic critical-display callback rejects before mutation");
    for(unsigned kind=0;kind<4;++kind){auto s=neutral();auto a=s.actor(0);
        if(kind==0){a.put32(0xb8,0x200000);}
        if(kind==1){a.put32(0xb8,1);a.put32(0x1ec,1);a.put32(0x1f0,0);}
        if(kind==2){a.put32(0xb8,0x40);a.put32(0x1d0,1);a.put32(0x30,1);}
        if(kind==3){a.put32(0xb8,2);a.put32(0x1b0,1);}
        const auto image=s.words;bool failed=false;try{if(kind==0)setBattleControlStatus(s,0,3,5);else advanceBattlePoisonInterval(s);}catch(const Unsupported&){failed=true;}
        check(failed&&s.words==image,"Missing control dependency rejects before any mutation");
    }
    auto reset=neutral();
    auto actor=reset.actor(0);
    actor.put32(0x98,1U<<16);
    const auto immune=reset.words;
    check(!setBattleControlStatus(reset,0,16,100)&&reset.words==immune,"ATB reset respects timed immunity");
    actor.put32(0x98,0);
    actor.put32(0xc0,0x1c);
    actor.put32(0x418,5);
    actor.put32(0x408,500);
    for(unsigned offset:{0x204U,0x20cU,0x214U})actor.put64(offset,0x1234);
    std::vector<int> order;
    BattleControlServices resetServices;
    resetServices.clearWaitEffect=[&](unsigned slot){
        check(slot==0&&!actor.i32(0x418)&&!(actor.u32(0xc0)&4U),"Command and first boost clear before releasing its effect");
        order.push_back(1);
    };
    resetServices.initATBWait=[&](unsigned slot){
        check(slot==0&&!(actor.u32(0xc0)&0x1cU)&&!actor.u64(0x204)&&!actor.u64(0x20c)&&!actor.u64(0x214),
            "ATB wait starts after all active boosts clear");
        actor.put32(0x408,0);
        order.push_back(2);
    };
    check(setBattleControlStatus(reset,0,16,100,resetServices)&&order==std::vector<int>{1,2}&&
        !actor.u32(0x408)&&actor.i32(0x30)==500,"ATB reset clears command and restarts the timer");
    std::cout<<"1120 original ARM control/interval profiles matched full images and service order; ownership guards passed\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
