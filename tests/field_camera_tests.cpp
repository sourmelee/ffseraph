#include "field_camera.h"
#include <fstream>
#include <iostream>
#include <limits>
#include <sstream>
using namespace seraph;
namespace {
int checks=0,failures=0;
void check(bool ok,const std::string& name,bool quiet=false) {
    ++checks;if(!ok) ++failures;if(!quiet || !ok) std::cout<<(ok?"PASS ":"FAIL ")<<name<<'\n';
}
template<class F> void rejects(F fn,const char* name) {bool ok=false;try {fn();} catch(const std::runtime_error&) {ok=true;}check(ok,name);}
void synthetic() {
    check(fieldCameraPosition(21,640,208,0,16,false,false)==-112,"unclamped map keeps look actor centered left of map bounds");
    check(fieldCameraPosition(14,384,336,0,16,false,false)==144,"unclamped map may look beyond bottom edge");
    check(fieldCameraPosition(21,640,208,0,16,true,false)==0 && fieldCameraPosition(14,384,336,0,16,true,false)==64,"map clamp flag bounds both axes");
    check(fieldCameraPosition(3,640,208,0,16,true,false)==-272,"small clamped maps are centered with negative camera position");
    check(fieldCameraPosition(21,641,1000,0,16,true,false)==32,"original camera range rounds viewport down to whole tiles");
    check(fieldCameraPosition(21,640,1234,99,0,false,true)==16,"zero scroll factor freezes at center regardless of look offset");
    check(fieldCameraPosition(21,640,207,0,8,false,false)==-56,"negative half-rate scroll truncates toward zero");
    check(fieldCameraPosition(21,640,208,7,16,false,false)==-112 && fieldCameraPosition(21,640,208,7,16,false,true)==-105,"look offsets require map flag0x1000");
    FieldScrollLayer s;s.base={3,4};s.presented={5,6};s.speed4096={4096,0};s.phase4096={0,0};
    fieldScrollStep(s,{-112,144},{21,14},true,{2,-3});
    check(s.previousBase==std::array<int,2>{3,4} && s.previousPresented==std::array<int,2>{5,6},"scroll stores both prior base and prior presented positions");
    check(s.base==std::array<int,2>{-112,144} && s.presented==std::array<int,2>{-113,147},"auto-scroll and shake affect presentation after target tracking");
    check(s.phase4096==std::array<int,2>{4096,0},"original auto-scroll uses4096 units per pixel");
    s.speed4096={0,0};s.phase4096={100000,200000};
    fieldScrollStep(s,{9,8},{21,14},false,{44,55});
    check(s.presented==std::array<int,2>{9,8} && s.phase4096==std::array<int,2>{100000,200000},"disabled auto-scroll preserves phase without applying it; shake requires flag");
    s.speed4096={1,0};s.phase4096={-1000000,0};
    fieldScrollStep(s,{-100,0},{3,14},false,{});
    check(s.phase4096[0]<0 && s.presented[0]<0,"negative original remainder stays negative rather than wrapping positive");
    rejects([&]{fieldCameraPosition(0,640,0,0,16,false,false);},"zero map dimensions rejected");
    rejects([&]{fieldCameraPosition(21,0,0,0,16,false,false);},"zero viewport rejected");
    rejects([&]{fieldCameraPosition(21,640,0,0,256,false,false);},"non-byte scroll factor rejected");
    rejects([&]{fieldCameraPosition(21,640,std::numeric_limits<int>::max(),1,16,false,true);},"out-of-contract signed target overflow stops");
    s.speed4096={1,0};auto prior=s;
    rejects([&]{fieldScrollStep(s,{0,0},{21,32767},false,{});},"unrepresentable fixed-point map period stops");
    check(s.phase4096==prior.phase4096 && s.base==prior.base && s.presented==prior.presented,"failed scroll step cannot leave partially updated layer");
}
std::array<int,2> pair(std::istringstream& in) {std::array<int,2> a{};in>>a[0]>>a[1];return a;}
FieldScrollLayer state(std::istringstream& in) {
    FieldScrollLayer s;s.base=pair(in);s.previousBase=pair(in);s.speed4096=pair(in);s.phase4096=pair(in);
    s.previousPresented=pair(in);s.presented=pair(in);return s;
}
void vectors(const char* path) {
    std::ifstream in(path);std::string line;
    if(!std::getline(in,line) || line!="SERAPH_CAMERA_ARM_V1") throw std::runtime_error("Invalid/missing ARM camera fixture");
    int count=0,axes=0,scrolls=0;
    while(std::getline(in,line)) {
        if(line.empty()) continue;
        std::istringstream row(line);char kind=0;row>>kind;bool ok=false;
        if(kind=='A') {
            int cells=0,viewport=0,look=0,offset=0,clamp=0,follow=0,expected=0;unsigned factor=0;
            row>>cells>>viewport>>look>>offset>>factor>>clamp>>follow>>expected;
            ok=fieldCameraPosition(cells,viewport,look,offset,factor,clamp!=0,follow!=0)==expected;++axes;
        } else if(kind=='S') {
            auto cells=pair(row),viewport=pair(row),look=pair(row),offset=pair(row),factors=pair(row);
            int clamp=0,follow=0,shake=0;row>>clamp>>follow>>shake;auto shakeXY=pair(row);
            auto actual=state(row),expected=state(row);
            std::array<int,2> base{};
            for(unsigned i=0;i<2;++i) base[i]=fieldCameraPosition(cells[i],viewport[i],look[i],offset[i],unsigned(factors[i]),clamp!=0,follow!=0);
            fieldScrollStep(actual,base,cells,shake!=0,shakeXY);
            ok=actual.base==expected.base && actual.previousBase==expected.previousBase && actual.speed4096==expected.speed4096 &&
                actual.phase4096==expected.phase4096 && actual.previousPresented==expected.previousPresented && actual.presented==expected.presented;++scrolls;
        } else throw std::runtime_error("Unknown ARM camera case kind");
        if(!row) throw std::runtime_error("Truncated ARM camera case");
        std::string extra;if(row>>extra) throw std::runtime_error("Unexpected ARM camera case suffix");
        check(ok,"original ARM camera vector "+std::to_string(++count),true);
    }
    check(axes==512 && scrolls==256,"all768 original ARM camera cases replayed natively");
}
}
int main(int argc,char** argv) {
    try {synthetic();if(argc!=2) throw std::runtime_error("Expected camera fixture path");vectors(argv[1]);}
    catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
    std::cout<<checks<<" camera checks, "<<failures<<" failures\n";return failures?1:0;
}
