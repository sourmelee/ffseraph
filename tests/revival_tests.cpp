#include "battle_revival.h"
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
    check(argc==2,"Expected original incapacitation fixture");std::ifstream in(argv[1]);std::string line;std::getline(in,line);check(line=="SERAPH_REVIVAL_ARM_V1","Incapacitation fixture format");
    BattleState b;BattleRandom random;char kind=0;unsigned slot=0,type=0,cases=0;int duration=0;std::array<unsigned,256> counts{};
    while(std::getline(in,line)){std::istringstream row(line);std::string tag;row>>tag;
        if(tag=="C"){row>>kind>>slot>>type>>duration;b={};++cases;++counts[unsigned(kind)];}
        else if(tag=="B"){unsigned p,width;std::int64_t n;row>>p>>width>>n;put(b.view(),p,width,n);}
        else if(tag=="P"){unsigned p,k;row>>p>>k;b.view().put64(p,battleActorHandle(int(k)));}
        else if(tag=="R"){std::vector<std::uint32_t> raw;std::uint32_t n;while(row>>n)raw.push_back(n);random.inject(raw);row.clear();}
        else if(tag=="E"){unsigned expected,n,draws;std::uint64_t image;row>>expected>>draws>>image>>n;std::vector<unsigned> calls(n);for(auto& k:calls)row>>k;std::vector<unsigned> actual;
            BattleDeathServices services;
            services.startAction=[&](unsigned k,int action,bool keep){actual.insert(actual.end(),{1,k,unsigned(action),unsigned(keep)});};
            services.clearWaitEffect=[&](unsigned k){actual.insert(actual.end(),{2,k});};
            services.setPlayerModel=[&](unsigned k){actual.insert(actual.end(),{3,k});};
            services.initATBWait=[&](unsigned k){actual.insert(actual.end(),{4,k});};
            services.setMagicStatus=[&](unsigned k,unsigned t,int time){actual.insert(actual.end(),{5,k,t,unsigned(time)});};
            services.clearGuard=[&](unsigned k){clearBattleGuard(b,k,services);};
            if(kind=='C')clearBattleKOStatus(b,random,slot);else returnBattleCharacter(b,slot,services);const int result=0;
            if(result!=int(expected)||random.used()!=draws||hash(b.view().bytes())!=image||actual!=calls){std::cerr<<"CASE "<<cases<<" "<<kind<<" result="<<result<<" expected="<<expected<<" hash="<<hash(b.view().bytes())<<" expectedhash="<<image<<'\n';throw std::runtime_error("Native incapacitation full-image/result/service comparison");}
        }else throw std::runtime_error("Unknown incapacitation fixture row");
        check(bool(row),"Truncated incapacitation row");std::string extra;check(!(row>>extra),"Unexpected incapacitation fixture columns");
    }
    check(counts['C']==512&&counts['V']==512,"Complete native KO restoration matrix");
    {BattleState state;const auto before=state.words;BattleRandom rng;rng.inject({1});bool rejected=false;try{clearBattleKOStatus(state,rng,0);}catch(const Unsupported&){rejected=true;}check(rejected&&state.words==before&&!rng.used(),"Non-KO clear rejects before mutation/RNG");
     rejected=false;try{returnBattleCharacter(state,0,{});}catch(const Unsupported&){rejected=true;}check(rejected&&state.words==before,"Missing revival adapters reject before mutation");}
    std::cout<<"1024 original KO restoration full images and original RNG/callback/queue order matched\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
