#include "battle_incapacitation.h"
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
    check(argc==2,"Expected original incapacitation fixture");std::ifstream in(argv[1]);std::string line;std::getline(in,line);check(line=="SERAPH_INCAPACITATION_ARM_V1","Incapacitation fixture format");
    BattleState b;BattleRandom random;char kind=0;unsigned slot=0,type=0,cases=0;int duration=0;std::array<unsigned,256> counts{};
    while(std::getline(in,line)){std::istringstream row(line);std::string tag;row>>tag;
        if(tag=="C"){row>>kind>>slot>>type>>duration;b={};++cases;++counts[unsigned(kind)];}
        else if(tag=="B"){unsigned p,width;std::int64_t n;row>>p>>width>>n;put(b.view(),p,width,n);}
        else if(tag=="P"){unsigned p,k;row>>p>>k;b.view().put64(p,battleActorHandle(int(k)));}
        else if(tag=="R"){std::vector<std::uint32_t> raw;std::uint32_t n;while(row>>n)raw.push_back(n);random.inject(raw);row.clear();}
        else if(tag=="E"){unsigned expected,n,draws;std::uint64_t image;row>>expected>>draws>>image>>n;std::vector<unsigned> calls(n);for(auto& k:calls)row>>k;std::vector<unsigned> actual;
            const auto clear=[&](unsigned k){actual.push_back(k*4+3);};
            const int result=kind=='A'?addBattleIncapacitation(b,slot,clear):kind=='C'?(clearBattleIncapacitation(b,slot),0):int(advanceBattlePoisonInterval(b,[&](unsigned k){actual.push_back(k*4+1);},{},&random));
            if(result!=int(expected)||random.used()!=draws||hash(b.view().bytes())!=image||actual!=calls){std::cerr<<"CASE "<<cases<<" "<<kind<<" result="<<result<<" expected="<<expected<<" hash="<<hash(b.view().bytes())<<" expectedhash="<<image<<'\n';throw std::runtime_error("Native incapacitation full-image/result/service comparison");}
        }else throw std::runtime_error("Unknown incapacitation fixture row");
        check(bool(row),"Truncated incapacitation row");std::string extra;check(!(row>>extra),"Unexpected incapacitation fixture columns");
    }
    check(counts['A']==384&&counts['C']==384&&counts['I']==256,"Complete native incapacitation status matrix");
    for(unsigned kind=0;kind<3;++kind){BattleState s;auto a=s.actor(0);if(kind==0)a.put32(0xe4,0x200);else if(kind==1){a.put32(0xdc,0x40);a.put32(0xb4,0x40);}else{a.put32(0xe4,0x800);a.put32(0xb8,0x200000);}
        const auto before=s.words;bool failed=false;try{if(kind==1)clearBattleIncapacitation(s,0);else addBattleIncapacitation(s,0);}catch(const Unsupported&){failed=true;}check(failed&&s.words==before,"Unowned branch/missing release owner rejects before mutation");}
    {BattleState s;for(unsigned k:{0U,1U}){s.actor(k).put8(0,1);s.actor(k).put32(0xbc,0x400);}s.actor(0).put32(0xe4,0x400);s.actor(1).put32(0xe4,0x800);
        check(!incapacitationLegacyStepOwned(s,false),"Earlier unowned actor retains old partial stop");s.actor(0).put32(0xe4,0x1808);check(incapacitationLegacyStepOwned(s,false),"Owned mixed first request may migrate after full old verification");
        s.actor(0).put32(0xb4,0x900);check(!incapacitationLegacyIntervalOwned(s),"Stone plus Sleep remains an interval boundary");s.actor(0).put32(0xb4,0x800);check(incapacitationLegacyIntervalOwned(s),"Owned first interval may migrate after verification");}
    std::cout<<"2816 original incapacitation full images; exact RNG/service/queue order; retained ownership guards passed\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
