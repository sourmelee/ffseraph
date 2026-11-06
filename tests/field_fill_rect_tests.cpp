#include "field_runtime.h"
#include "field_walk.h"
#include <fstream>
#include <iostream>
#include <sstream>

using namespace seraph;
namespace {
constexpr int width=6,height=4,count=width*height;

void check(bool condition,const char* reason) {
    if(!condition) throw std::runtime_error(reason);
}

FieldTileMap makeMap(unsigned enabled,unsigned effects) {
    FieldTileMap map;
    map.start.width=width;
    map.start.height=height;
    map.layers.resize(3);
    for(unsigned i=0;i<map.layers.size();++i) {
        auto& layer=map.layers[i];
        layer.enabled=(enabled&(1U<<i))!=0;
        for(int j=0;j<count;++j) layer.tiles.push_back(std::uint16_t(1+64*i+j));
        layer.attributes.assign(count,std::uint8_t(128+i));
        if(effects&(1U<<i)) layer.effects.assign(count,std::uint8_t(7+i));
    }
    return map;
}

void project(std::istringstream& row) {
    unsigned enabled,effects;
    row>>enabled>>effects;
    FieldCommand packet{0,std::vector<std::uint8_t>(13)};
    for(auto& byte:packet.bytes) {
        unsigned value=0;
        row>>value;
        byte=std::uint8_t(value);
    }
    FieldBanks banks(0);
    for(int i=0;i<4;++i) {
        int value=0;
        row>>value;
        banks.setVariable(2,i,value);
    }
    std::array<std::int32_t,10> scratch;
    for(auto& value:scratch) row>>value;
    check(bool(row),"truncated FillMapRect operands");

    FieldEvent event{};
    event.commands={packet};
    FieldMachine vm({event},event.id());
    auto map=makeMap(enabled,effects);
    const auto before=map.layers;
    Bytes constants{std::vector<std::uint8_t>(256)};
    FieldSceneServices scene(constants);
    scene.view.map=&map;
    check(vm.step(banks)==FieldOutcome::service&&vm.location().block==0,"FillMapRect must wait for its owner before advancing");
    check(vm.scriptWork()==scratch,"decoded parameters differ from original ARM");
    check(scene.apply(*vm.service()),"map write service missing");
    vm.completeService();
    check(vm.location().block==1&&!vm.waiting()&&scene.nextFrameTriggers.empty(),"FillMapRect must advance without a wait or trigger");

    bool changed=false;
    for(unsigned i=0;i<map.layers.size();++i) {
        const auto& layer=map.layers[i];
        for(auto tile:layer.tiles) {
            unsigned expected=0;
            row>>expected;
            check(tile==expected,"tile plane differs from original ARM");
        }
        for(int cell=0;cell<count;++cell) {
            unsigned expected=0;
            row>>expected;
            if(!layer.effects.empty()) check(layer.effects.at(cell)==expected,"effect plane differs from original ARM");
        }
        check(layer.attributes==before[i].attributes,"FillMapRect modified the secondary plane");
        changed|=layer.tiles!=before[i].tiles||layer.effects!=before[i].effects;
    }
    check(bool(row)&&map.scriptRectChanged==changed,"FillMapRect fingerprint marker differs from actual writes");
}

void verifyLiveReaders() {
    auto map=makeMap(7,0);
    auto& layer=map.layers.front();
    layer.tiles.assign(count,0);
    layer.attributes.clear();
    layer.effects.assign(count,0);
    std::array<std::vector<FieldChip>,2> chips;
    chips[0]={{15,0},{0,1}};
    const auto packed=std::uint32_t(1|(1<<8));
    fieldFillMapRect(map,1,1,0,1,1,1);
    check(fieldMapPositionReference(map,chips,0,packed)==1,"tile query did not see the live write");
    check(!fieldMapPass(map,chips,0,0,1,3),"collision did not see the tile write");
    fieldFillMapRect(map,1,1,3,1,1,2);
    check(fieldMapPass(map,chips,0,0,1,3),"collision did not see the attribute override");

    const auto before=layer.tiles;
    bool rejected=false;
    try {fieldFillMapRect(map,2,2,0,4,3,0);} catch(const Unsupported&) {rejected=true;}
    check(rejected&&layer.tiles==before,"unsafe rectangle wrote a partial row");
}
}

int main(int argc,char** argv) {
    unsigned cases=0;
    try {
        check(argc==2,"expected ARM FillMapRect fixture");
        std::ifstream fixture(argv[1]);
        std::string line;
        std::getline(fixture,line);
        check(line=="SERAPH_FIELD_FILL_RECT_ARM_V1","FillMapRect fixture version");
        while(std::getline(fixture,line)) {
            std::istringstream row(line);
            project(row);
            ++cases;
        }
        check(cases==72,"FillMapRect fixture inventory");
        verifyLiveReaders();
        std::cout<<cases<<" original FillMapRect cases, live readers and bounds guard passed\n";
        return 0;
    } catch(const std::exception& e) {
        std::cerr<<"FillMapRect case "<<cases<<": "<<e.what()<<'\n';
        return 1;
    }
}
