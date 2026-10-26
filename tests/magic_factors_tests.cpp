#include "battle_magic_factors.h"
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
    check(argc==2,"Expected original factor fixture");std::ifstream in(argv[1]);std::string line;std::getline(in,line);check(line=="SERAPH_MAGIC_FACTORS_ARM_V1","Factor fixture format");
    BattleState b;char kind=0;unsigned slot=0,type=0,cases=0;int duration=0;std::array<unsigned,256> counts{};
    while(std::getline(in,line)){std::istringstream row(line);std::string tag;row>>tag;
        if(tag=="C"){row>>kind>>slot>>type>>duration;b={};++cases;++counts[unsigned(kind)];}
        else if(tag=="B"){unsigned p,width;std::int64_t n;row>>p>>width>>n;put(b.view(),p,width,n);}
        else if(tag=="P"){unsigned p,k;row>>p>>k;b.view().put64(p,battleActorHandle(int(k)));}
        else if(tag=="E"){unsigned expected,n;std::uint64_t image;row>>expected>>image>>n;std::vector<unsigned> calls(n);for(auto& k:calls)row>>k;std::vector<unsigned> actual;
            const bool result=kind=='S'?setBattleFactorMagicStatus(b,slot,type,duration):kind=='T'?checkBattleFactorMagicStatusInterval(b,slot,type):advanceBattlePoisonInterval(b,[&](unsigned k){actual.push_back(k);});
            if(result!=bool(expected)||hash(b.view().bytes())!=image||actual!=calls){std::cerr<<"CASE "<<cases<<" "<<kind<<" result="<<result<<" expected="<<expected<<" hash="<<hash(b.view().bytes())<<" expectedhash="<<image<<'\n';throw std::runtime_error("Native factor full-image/result/service comparison");}
        }else throw std::runtime_error("Unknown factor fixture row");
        check(bool(row),"Truncated factor row");std::string extra;check(!(row>>extra),"Unexpected factor fixture columns");
    }
    check(counts['S']==192&&counts['T']==192&&counts['I']==128,"Complete original factor matrix");
    for(unsigned type:{0U,3U,4U,5U,6U,7U,9U,11U,12U,13U,14U,15U,16U,17U,31U}){
        BattleState state;state.actor(0).put32(0x138,16);state.view().put32(0x7de0,100);const auto before=state.words;bool rejected=false;
        try{setBattleFactorMagicStatus(state,0,type,15);}catch(const Unsupported&){rejected=true;}
        check(rejected&&state.words==before,"Unowned timed setter rejects without mutation");
    }
    const auto neutral=[](){BattleState state;auto a=state.actor(0);a.put8(0,1);a.put32(4,0);a.put32(0x138,16);a.put32(0x140,32);a.put32(0x144,32);a.put32(0x14c,32);return state;};
    {
        auto state=neutral();state.view().put32(0x14c,100);state.actor(0).put32(0x138,24);state.actor(0).put32(0x1b4,1);const auto before=state.words;bool rejected=false;
        try{advanceBattlePoisonInterval(state);}catch(const Unsupported&){rejected=true;}
        check(rejected&&state.words==before,"Missing expiry display owner rejects before global or actor mutation");
        unsigned calls=0;check(!advanceBattlePoisonInterval(state,[&](unsigned k){check(k==0,"Expiry actor owner");++calls;}),"Factor expiry does not queue HP damage");
        check(calls==1&&state.actor(0).i32(0x138)==16&&state.actor(0).i32(0x1b4)==0&&state.view().i32(0x14c)==84,"Native factor expiry and callback");
    }
    for(unsigned kind=0;kind<7;++kind){auto state=neutral();auto a=state.actor(0);
        if(kind==0)a.put32(0x140,40);else if(kind==1)a.put32(0x1b8,1);else if(kind==2)a.put32(0x138,40);
        else if(kind==3)a.put32(0x144,40);else if(kind==4)a.put32(0x9c,1U<<13);else if(kind==5){a.put32(0xb8,0x20);a.put32(0x1e0,1);}else a.put32(0x1e0,1);
        const auto before=state.words;bool rejected=false;try{advanceBattlePoisonInterval(state,[](unsigned){});}catch(const Unsupported&){rejected=true;}
        check(rejected&&state.words==before,"Other status, timer and factor owners retain preflight boundaries");
    }
    std::cout<<"512 original ARM factor profiles:192 setters,192 shared timer checks,128 whole interval images and ordered animation requests matched\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
