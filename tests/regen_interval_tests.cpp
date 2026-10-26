#include "battle_regen.h"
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
    check(argc==2,"Expected original factor fixture");std::ifstream in(argv[1]);std::string line;std::getline(in,line);check(line=="SERAPH_REGEN_INTERVAL_ARM_V1","Factor fixture format");
    BattleState b;char kind=0;unsigned slot=0,type=0,cases=0;int duration=0;std::array<unsigned,256> counts{};
    while(std::getline(in,line)){std::istringstream row(line);std::string tag;row>>tag;
        if(tag=="C"){row>>kind>>slot>>type>>duration;b={};++cases;++counts[unsigned(kind)];}
        else if(tag=="B"){unsigned p,width;std::int64_t n;row>>p>>width>>n;put(b.view(),p,width,n);}
        else if(tag=="P"){unsigned p,k;row>>p>>k;b.view().put64(p,battleActorHandle(int(k)));}
        else if(tag=="E"){unsigned expected,n;std::uint64_t image;row>>expected>>image>>n;std::vector<unsigned> calls(n);for(auto& k:calls)row>>k;std::vector<unsigned> actual;
            const int result=kind=='S'?setBattleRegenStatus(b,slot,duration):kind=='T'?checkBattleRegenInterval(b,slot):advanceBattlePoisonInterval(b,[&](unsigned k){actual.push_back(k);});
            if(result!=int(expected)||hash(b.view().bytes())!=image||actual!=calls){std::cerr<<"CASE "<<cases<<" "<<kind<<" result="<<result<<" expected="<<expected<<" hash="<<hash(b.view().bytes())<<" expectedhash="<<image<<'\n';throw std::runtime_error("Native factor full-image/result/service comparison");}
        }else throw std::runtime_error("Unknown factor fixture row");
        check(bool(row),"Truncated factor row");std::string extra;check(!(row>>extra),"Unexpected factor fixture columns");
    }
    check(counts['S']==96&&counts['T']==144&&counts['I']==256,"Complete original Regen/periodic matrix");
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
    std::cout<<"496 original ARM Regen/periodic profiles matched full images and service order; ownership guards passed\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
