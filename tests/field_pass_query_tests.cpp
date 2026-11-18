#include "field_event_reference.h"
#include <fstream>
#include <iostream>
using namespace seraph;
// GetReferenceEvent type 4 against FFOracle's ARM evref vectors: the GetPassFlags call it makes
// (layer, x, y; the vectors use synthetic s_MoveDirToMoves tables) and the value it returns.
int main(int argc,char** argv){try{
    if(argc!=2)throw std::runtime_error("Expected the pass-query fixture");
    std::ifstream in(argv[1]);std::string header;std::getline(in,header);
    if(header.rfind("SERAPH_PASS_QUERY_ARM_V1",0)!=0)throw std::runtime_error("Fixture header");
    int index,x,y,layer,n=0;
    while(in>>index>>x>>y>>layer){
        std::array<int,16> dirs{};for(auto& d:dirs)in>>d;std::int64_t raw;int el,ex,ey;std::uint32_t value;in>>raw>>el>>ex>>ey>>value;
        const auto q=fieldPassFlagsQuery(index,x,y,layer,dirs);
        if(q!=std::array<int,3>{el,ex,ey})throw std::runtime_error("GetPassFlags cell for index "+std::to_string(index));
        if(std::uint32_t(fieldPassFlagsValue(std::uint32_t(raw)))!=value)throw std::runtime_error("Pass-flag value for raw "+std::to_string(raw));
        ++n;
    }
    if(n!=27)throw std::runtime_error("Expected 27 ARM pass queries");
    const auto retail=fieldPassFlagsQuery(8,10,10,0);
    if(retail!=std::array<int,3>{1,10,11})throw std::runtime_error("Retail Down step on layer 1");
    std::cout<<n<<" ARM pass-flag references\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
