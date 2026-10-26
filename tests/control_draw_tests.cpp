#include "battle_control_draw.h"
#include <cstring>
#include <fstream>
#include <iostream>
#include <sstream>
using namespace seraph;
namespace {
void check(bool ok,const std::string& why){if(!ok)throw std::runtime_error(why);}
float number(std::uint32_t bits){float f;std::memcpy(&f,&bits,4);return f;}
std::uint32_t bits(float f){std::uint32_t n;std::memcpy(&n,&f,4);return n;}
}
int main(int argc,char** argv){try{
    check(argc==2,"Expected native Doom draw fixture");std::ifstream in(argv[1]);std::string line;std::getline(in,line);check(line=="SERAPH_CONTROL_DRAW_ARM_V1","Native draw header");unsigned profiles=0,draws=0;std::vector<BattleDrawCommand> actual;unsigned next=0;
    while(std::getline(in,line)){std::istringstream row(line);char tag;row>>tag;
        if(tag=='C'){check(next==actual.size(),"All previous draw requests compared");unsigned i,slot,side,flags,state,present,status,visible,busy,available,count,n;std::array<std::uint32_t,5> p;
            row>>i>>slot>>side>>flags>>state>>present>>status>>visible>>busy>>available>>count;for(auto& x:p)row>>x;row>>n;
            BattleState b;auto a=b.actor(slot);a.put8(0,present);a.put32(4,slot);a.put32(0x14,side);a.put32(0xb4,status);a.put32(0xb8,state);a.put32(0x1f0,count);a.put8(0x504,busy);const auto before=b.words;
            actual=available?battleDoomNumberDraw(a,flags,visible,{number(p[0]),number(p[1])},{number(p[2]),number(p[3])},number(p[4])):std::vector<BattleDrawCommand>{};next=0;
            check(b.words==before&&actual.size()==n,"Read-only native Doom draw cardinality profile"+std::to_string(i));++profiles;
        }else if(tag=='D'){std::array<std::uint32_t,11> expected;for(auto& x:expected)row>>x;const auto& d=actual.at(next++);std::array<std::uint32_t,11> result;
            for(unsigned i=0;i<4;++i){result[i]=bits(d.destination[i]);result[i+4]=bits(float(d.source[i]));}result[8]=d.flip;result[9]=d.color;result[10]=d.priority;
            check(d.texture==2&&result==expected,"Complete native Doom digit draw arguments");++draws;
        }else throw std::runtime_error("Unknown Doom draw row");check(bool(row),"Truncated Doom draw row");
    }
    check(profiles==192&&next==actual.size(),"Complete native draw matrix");std::cout<<profiles<<" original Doom draw profiles; "<<draws<<" complete draw requests; read-only projection verified\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
