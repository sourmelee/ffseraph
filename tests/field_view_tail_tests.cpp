#include "field_story.h"
#include "oracle_data.h"
#include <fstream>
#include <iostream>
#include <sstream>
using namespace seraph;
namespace {
void require(bool ok,const char* why) {if(!ok) throw std::runtime_error(why);}
std::vector<std::uint8_t> hex(const std::string& text) {
    std::vector<std::uint8_t> bytes;require(text.size()%2==0,"odd hex");
    for(std::size_t i=0;i<text.size();i+=2) bytes.push_back(std::uint8_t(std::stoul(text.substr(i,2),nullptr,16)));return bytes;
}
int word(std::int64_t n) {const auto bits=std::uint32_t(n);return bits<=0x7fffffffU?int(bits):int(std::int64_t(bits)-0x100000000LL);}
int stored(const oracle::Node& node,const char* key) {const auto i=node.object.find(key);return i==node.object.end()?0:word(i->second.integer);}
void arm(const std::string& line) {
    std::istringstream row(line);char kind;row>>kind;
    if(kind=='F') {
        int n;unsigned factor;std::array<int,2> cells,base,previous;std::array<int,12> work,expected;
        row>>n>>factor;for(auto& v:cells) row>>v;for(auto& v:base) row>>v;for(auto& v:previous) row>>v;
        for(auto& v:work) row>>v;for(auto& v:expected) row>>v;require(bool(row),"truncated far vector");
        fieldFarScroll(work,n,factor,cells,base,previous);require(work==expected,"far accumulator ARM mismatch");
    } else if(kind=='V') {
        int current,next,expectedCurrent,expectedNext;row>>current>>next>>expectedCurrent>>expectedNext;
        FieldViewServices view;view.currentMode=&current;view.nextMode=&next;
        require(view.apply({{10,0,0},0x42,{}}) && current==expectedCurrent && next==expectedNext,"view request ARM mismatch");
    } else if(kind=='M') {
        int seed,width,height,enabled,wrapX,wrapY;std::string pixels;row>>seed>>width>>height>>enabled>>wrapX>>wrapY>>pixels;
        Bytes c{std::vector<std::uint8_t>(512)};c.data[0xab]=4;
        for(int i=0;i<12;++i) c.data[0xac+i]=std::uint8_t((i*19+11)%256);
        for(int i=0;i<16;++i) c.data[0xb8+i]=std::uint8_t(i%4);
        FieldTileMap map;map.start.width=width;map.start.height=height;map.layers.resize(1);
        auto& l=map.layers[0];l.enabled=enabled!=0;l.wrapX=wrapX!=0;l.wrapY=wrapY!=0;
        for(int i=0;i<width*height;++i) l.tiles.push_back(std::uint16_t(((i+seed)%2)*256+(i*7+seed)%256));
        std::array<std::vector<FieldChip>,2> chips;
        for(int group=0;group<2;++group) for(int i=0;i<256;++i) chips[group].push_back({std::uint32_t((i+group*3)%16)<<28,0});
        FieldResources resources([](const auto&,int,int)->FieldImage {throw std::runtime_error("unexpected external image load");});
        resources.palette.controllers.setChange(110,2,{1,2,3,255},9,1,true);
        const auto controller=resources.palette.controllers.controller(110);
        resources.loadMiniMap(map,chips,c);const auto& image=*resources.miniMap();
        require(image.pixels.rgba==hex(pixels) && image.width==width && image.height==height && image.wrapX==bool(wrapX) && image.wrapY==bool(wrapY),"minimap native pixel/wrap mismatch");
        require(resources.palette.controllers.texture(110).valid && resources.palette.controllers.controller(110).duration==controller.duration,"minimap texture/controller ownership");
        resources.disposeResourceImages();resources.disposeCharacterImages();require(resources.miniMap() && resources.palette.controllers.texture(110).valid,"minimap lost to unrelated image disposal");
    } else throw std::runtime_error("unknown ARM fixture kind");
}
int dungeon(const std::filesystem::path& path) {
    const auto package=oracle::load(path);int count=0;
    for(const auto& v:package.at("document").at("vectors").array) {
        const auto& state=v.at("state");const auto packet=hex(state.at("op").string());if(packet[0]!=0x5e) continue;
        const auto& expected=v.at("expect");FieldBanks banks(0);
        for(const auto& [key,value]:state.at("fc").object) {
            const auto at=std::stoul(key,nullptr,16);
            if(at>=0xe9ac && at<0xf1ac && (at-0xe9ac)%4==0) banks.setVariable(2,int((at-0xe9ac)/4),word(value.integer));
        }
        FieldEvent e{};e.header[1]=10;e.header[7]=1;e.commands={{0,packet},{10,{0x57}}};FieldMachine vm({e},10);
        const auto before=banks;std::optional<std::array<std::int32_t,4>> game=std::array<std::int32_t,4>{};
        const char* keys[]{"0x25348","0x2534c","0x25350","0x25354"};
        for(int i=0;i<4;++i) (*game)[i]=stored(state.at("gcx"),keys[i]);
        require(vm.step(banks)==FieldOutcome::service,"DungeonReset request missing");bool refused=false;
        try {vm.completeService();} catch(const Unsupported&) {refused=true;}
        require(refused && vm.location().block==0,"DungeonReset acknowledged without game owner");
        vm.applyDungeonService(game);for(int i=0;i<4;++i) require((*game)[i]==stored(expected.at("ret").at("gcx"),keys[i]),"DungeonReset original output mismatch");
        for(unsigned i=0;i<10;++i) {
            std::ostringstream key;key<<"0x"<<std::hex<<(0xf46c+i*4);
            require(vm.scriptWork()[i]==stored(expected.at("fc"),key.str().c_str()),"DungeonReset parameter scratch mismatch");
        }
        for(int i=0;i<512;++i) require(banks.variable(2,i)==before.variable(2,i),"DungeonReset changed operand banks");
        require(vm.location().block==1 && !vm.waiting(),"DungeonReset script continuation");++count;
    }
    require(count==12,"DungeonReset subset inventory");return count;
}
}
int main(int argc,char** argv) {
    int pass=0,fail=0;
    try {
        require(argc==3,"Expected view fixture and frozen vmop transport");std::ifstream file(argv[1]);std::string line;
        std::getline(file,line);require(line=="SERAPH_VIEW_TAIL_ARM_V1","view-tail fixture version");int rows=0;
        while(std::getline(file,line)) if(!line.empty()) {try {arm(line);++pass;} catch(const std::exception& e) {++fail;std::cout<<"FAIL ARM "<<rows<<": "<<e.what()<<'\n';}++rows;}
        require(rows==184,"view-tail fixture inventory");pass+=dungeon(argv[2]);
    } catch(const std::exception& e) {++fail;std::cout<<"FAIL "<<e.what()<<'\n';}
    std::cout<<pass<<" view-tail/dungeon checks, "<<fail<<" failures (12 isolated VM-op projections; full family pending)\n";return fail?1:0;
}
