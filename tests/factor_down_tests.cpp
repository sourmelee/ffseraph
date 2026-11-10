#include "battle_magic_factors.h"
#include "battle_poison.h"
#include <fstream>
#include <iostream>
#include <sstream>

// Lowered factors (SetMagicStatus types 7, 9, 11) and whole interval passes with them active,
// against original ARM images (tools/export_factor_down_arm.py).
using namespace seraph;
namespace {
void check(bool ok,const std::string& why){if(!ok)throw std::runtime_error(why);}
std::uint64_t hash(const Bytes& bytes){std::uint64_t n=14695981039346656037ULL;for(auto c:bytes.data)n=(n^c)*1099511628211ULL;return n;}
void put(BattleImageView v,unsigned p,unsigned width,std::int64_t n){if(width==1)v.put8(p,n);else if(width==2)v.put16(p,n);else if(width==4)v.put32(p,n);else throw std::runtime_error("Fixture width");}
}
int main(int argc,char** argv){try{
    check(argc==2,"Expected original lowered-factor fixture");std::ifstream in(argv[1]);std::string line;std::getline(in,line);check(line=="SERAPH_FACTOR_DOWN_ARM_V1","Lowered-factor fixture format");
    BattleState b;BattlePersistentState g;char kind=0;unsigned slot=0,type=0,cases=0,calls=0;int duration=0;std::array<unsigned,256> counts{};
    while(std::getline(in,line)){std::istringstream row(line);std::string tag;row>>tag;
        if(tag=="C"){row>>kind>>slot>>type>>duration;b={};g={};++cases;++counts[unsigned(kind)];}
        else if(tag=="B"){unsigned p,width;std::int64_t n;row>>p>>width>>n;put(b.view(),p,width,n);}
        else if(tag=="R"){std::vector<std::uint32_t> raw;std::uint32_t n;while(row>>n)raw.push_back(n);row.clear();g.random.inject(raw);}
        else if(tag=="E"){int expected;unsigned draws,n;std::uint64_t image;row>>expected>>draws>>image>>n;std::vector<unsigned> events(n);for(auto& e:events)row>>e;std::vector<unsigned> actual;int result=0;++calls;
            if(kind=='S')result=setBattleFactorMagicStatus(b,slot,type,duration);
            else{BattleControlServices control;control.attackFactor=true;result=advanceBattlePoisonInterval(b,[&](unsigned a){actual.push_back(a);},control,&g.random);}
            if(result!=expected||g.random.used()!=draws||hash(b.view().bytes())!=image||events!=actual){std::cerr<<"CASE "<<cases<<" "<<kind<<" call="<<calls<<" result="<<result<<'/'<<expected<<" RNG="<<g.random.used()<<'/'<<draws<<'\n';throw std::runtime_error("Original whole-image/result/RNG/service comparison");}
        }else throw std::runtime_error("Unknown lowered-factor fixture row");
        check(bool(row),"Truncated lowered-factor row");
    }
    check(counts['S']==288&&counts['N']==192&&calls==1056,"Complete original lowered-factor matrix");
    // Without the factor owner the interval keeps its archived preflight stop and changes nothing.
    {BattleState state;auto a=state.actor(0);a.put8(0,1);a.put32(0x138,16);a.put32(0x140,32);a.put32(0x144,40);a.put32(0x14c,32);const auto before=state.words;bool rejected=false;
        try{advanceBattlePoisonInterval(state,[](unsigned){});}catch(const Unsupported&){rejected=true;}
        check(rejected&&state.words==before,"Archived factor preflight boundary");}
    std::cout<<"1056 original ARM lowered-factor calls: 288 setters and 768 whole interval passes matched\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
