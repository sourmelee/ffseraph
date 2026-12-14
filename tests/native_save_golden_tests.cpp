// Byte-level golden check of the .ffsave encoding (no game data needed).
// The fixture was written by an x86-64 build; every architecture and compiler
// must produce the same bytes and read the fixture back unchanged. Ordinary
// saves are interchangeable between platforms only while this holds.
//
// To refresh after an intentional format change:
//   seraph_native_save_golden_tests <fixture> --write
#include "native_save.h"
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>

using namespace seraph;
namespace {
void check(bool condition,const std::string& reason){if(!condition)throw std::runtime_error(reason);}
// Exercises the flag banks, UTF-8 text, party groups with negative entries
// and a suspend payload with embedded NUL and 0xff bytes.
NativeSaveState golden(){
    NativeSaveState s;
    s.engine="golden";s.gameData=0x6dc8a8b544445e17ULL;s.artwork=0xfedcba9876543210ULL;s.savedAt=1797206400ULL;
    s.frames=123456;s.map=805;s.x=3;s.y=17;
    s.leader="Sol \xCE\xA9";s.story=7;
    for(auto& g:s.groups){g.fill(-1);g[0]=0;g[1]=1;}
    for(auto& a:s.flags1)for(unsigned i=0;i<16;++i)a[i]=0x01020304U*(i+1);
    s.suspend=std::string("\x00\x01\x02\xff payload",12);
    return s;
}
std::vector<std::uint8_t> load(const std::string& path){
    std::ifstream in(path,std::ios::binary);check(bool(in),"golden fixture is missing: "+path);
    return {std::istreambuf_iterator<char>(in),{}};
}
}

int main(int argc,char** argv){
    try{
        check(argc==2||argc==3,"usage: seraph_native_save_golden_tests <fixture.ffsave> [--write]");
        const auto encoded=encodeNativeSave(golden());
        if(argc==3&&std::string(argv[2])=="--write"){
            std::ofstream(argv[1],std::ios::binary).write(reinterpret_cast<const char*>(encoded.data()),std::streamsize(encoded.size()));
            std::cout<<"wrote "<<encoded.size()<<" bytes\n";return 0;
        }
        const auto fixture=load(argv[1]);
        check(encoded==fixture,"this build encodes the golden save differently from the fixture");
        const auto decoded=decodeNativeSave(fixture);
        check(encodeNativeSave(decoded)==fixture,"decoding and re-encoding the fixture changed its bytes");
        check(decoded.frames==123456&&decoded.x==3&&decoded.leader=="Sol \xCE\xA9"&&decoded.suspend&&decoded.suspend->size()==12,
            "decoded golden fields differ");
        std::cout<<"golden .ffsave matches ("<<fixture.size()<<" bytes, "<<sizeof(void*)*8<<"-bit build)\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
