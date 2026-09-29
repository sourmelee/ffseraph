#include "field_runtime.h"
#include <fstream>
#include <iostream>
#include <sstream>

using namespace seraph;
namespace {
constexpr int first=0xe464,last=0xf2cc,count=(last-first)/4;
using Words=std::array<std::uint32_t,count>;
std::uint32_t& word(Words& data,int offset) {return data.at((offset-first)/4);}
std::int32_t signedWord(std::uint32_t x) {return x<=INT32_MAX ? std::int32_t(x) : std::int32_t(std::int64_t(x)-0x100000000LL);}
void require(bool ok,const char* message) {if(!ok) throw std::runtime_error(message);}
Words initial(std::uint32_t seed,int pattern) {
    Words result{};
    for(auto& value:result) {seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;value=pattern==0 ? 0 : pattern==1 ? UINT32_MAX : seed;}
    return result;
}
// Translate the complete original bank layout through the public native API.
// Page-selected banks must all survive, including their work-index aliases.
void transfer(FieldBanks& banks,Words& data,std::uint32_t& globalFlags,bool store) {
    auto flags=[&](int bank,int offset,int n) {
        for(int i=0;i<n;++i) {
            auto& value=word(data,offset+4*i);
            if(store) {value=0;for(int b=0;b<32;++b) if(banks.flag(bank,i*32+b)) value|=1U<<b;}
            else for(int b=0;b<32;++b) banks.setFlag(bank,i*32+b,(value&(1U<<b))!=0);
        }
    };
    auto variables=[&](int bank,int offset,int n) {
        for(int i=0;i<n;++i) {auto& value=word(data,offset+4*i);if(store) value=std::uint32_t(banks.variable(bank,i));else banks.setVariable(bank,i,signedWord(value));}
    };
    flags(0,0xe478,4);flags(2,0xe488,3);
    variables(0,0xe7ac,128);variables(2,0xe9ac,512);variables(3,0xf1ac,24);
    if(store) {globalFlags=0;for(int b=0;b<32;++b) if(banks.flag(5,b)) globalFlags|=1U<<b;}
    else for(int b=0;b<32;++b) banks.setFlag(5,b,(globalFlags&(1U<<b))!=0);
    for(int page=0;page<6;++page) {
        banks.setVariable(5,2,page);
        flags(1,0xe494+64*page,16);flags(3,0xe614+64*page,16);flags(4,0xe794+4*page,1);
        variables(1,0xea2c+320*page,80);variables(4,0xf20c+32*page,8);
    }
    for(const auto& entry:std::array<std::array<int,2>,3>{{{3,0xe464},{5,0xe468},{7,0xe46c}}}) {
        auto& value=word(data,entry[1]);if(store) value=std::uint32_t(banks.variable(5,entry[0]));else banks.setVariable(5,entry[0],signedWord(value));
    }
}
void replay(const std::string& line) {
    std::istringstream in(line);int base,request,pattern;std::uint32_t seed;
    in>>base>>request>>seed>>pattern;Words expected{};for(auto& w:expected) in>>w;
    std::uint32_t expectedGlobal;in>>expectedGlobal;require(bool(in),"truncated map-select record");
    std::string extra;require(!(in>>extra),"trailing map-select values");
    auto data=initial(seed,pattern);auto global=seed^0xfedcba98U;FieldBanks banks(base);
    transfer(banks,data,global,false);banks.setVariable(5,2,request);
    banks.resetForMapSelect();word(data,0xe474)=std::uint32_t(banks.page());
    // Check the untouched page before transfer selects each valid page to read it.
    require(word(data,0xe474)==word(expected,0xe474),"map select changed current page");
    banks.setVariable(5,2,255);word(data,0xe470)=std::uint32_t(banks.page());
    transfer(banks,data,global,true);
    require(data==expected && global==expectedGlobal,"original map-select bank snapshot mismatch");
}
void metadata() {
    FieldBanks banks(3);banks.setVariable(5,2,-1);
    banks.messageBank=7;banks.language=5;banks.system6=1;
    banks.map=FieldMapReferences{};banks.map->values.fill(91);
    banks.controlMotion=FieldControlMotion{125,9,12,true};
    banks.resetForMapSelect();banks.resetForMapSelect();
    require(banks.page()==-1 && banks.messageBank==7 && banks.language==5 && banks.system6==1
        && banks.map->values.front()==91 && banks.map->values.back()==91
        && banks.controlMotion->elapsed==9 && banks.controlMotion->duration==12 && banks.controlMotion->endedThisPass,
        "map select replaced unrelated scene metadata");
    FieldBanks unknown(0);unknown.resetForMapSelect();
    require(!unknown.messageBank && !unknown.language && !unknown.story && !unknown.system5
        && !unknown.system6 && !unknown.system7 && !unknown.map && !unknown.controlMotion,
        "map select invented unknown metadata");
}
}
int main(int argc,char** argv) {
    int pass=0,fail=0;
    try {
        require(argc==2,"Expected map-select fixture");std::ifstream file(argv[1]);std::string line;
        std::getline(file,line);require(line=="SERAPH_MAP_SELECT_ARM_V1","map-select fixture version");
        int records=0;
        while(std::getline(file,line)) if(!line.empty()) {
            try {replay(line);++pass;}catch(const std::exception& e) {++fail;std::cout<<"FAIL ARM["<<records<<"] "<<e.what()<<'\n';}++records;
        }
        require(records==72,"map-select fixture inventory");metadata();++pass;
    }catch(const std::exception& e) {++fail;std::cout<<"ERROR "<<e.what()<<'\n';}
    std::cout<<pass<<" map-select checks, "<<fail<<" failures\n";return fail ? 1 : 0;
}
