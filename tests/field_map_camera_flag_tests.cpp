#include "field_runtime.h"
#include "field_walk.h"
#include <fstream>
#include <iostream>
#include <sstream>
using namespace seraph;
int main(int argc,char** argv) {
    int pass=0,fail=0;
    try {
        if(argc!=2) throw std::runtime_error("Expected map-camera flag fixture");
        std::ifstream file(argv[1]);std::string line;std::getline(file,line);
        if(line!="SERAPH_MAP_CAMERA_FLAG_ARM_V1") throw std::runtime_error("Map-camera fixture version");
        int count=0;
        while(std::getline(file,line)) if(!line.empty()) {
            try {
                std::istringstream in(line);unsigned selector,value,flags,outFlags;int d33,d34,out33,out34;
                in>>selector>>value>>flags>>d33>>d34>>outFlags>>out33>>out34;
                if(!in) throw std::runtime_error("Truncated map-camera fixture");
                Bytes c;c.data.resize(256);FieldSceneServices scene(c);FieldTileMap map;map.scriptFlags=flags;map.optionDc33=d33!=0;map.optionDc34=d34!=0;
                map.clampCamera=true;map.overhead=19;map.layers.resize(2);map.layers[0].scrollX=8;map.layers[1].scrollY=16;
                scene.view.map=&map;
                if(!scene.apply({{0,0,0},0x64,{int(selector),int(value)}})) throw std::runtime_error("Missing map flag owner");
                if(map.scriptFlags!=outFlags || map.optionDc33!=(out33!=0) || map.optionDc34!=(out34!=0)) throw std::runtime_error("Native map flags differ from original ARM");
                if(!map.clampCamera || map.overhead!=19 || map.layers.size()!=2 || map.layers[0].scrollX!=8 || map.layers[1].scrollY!=16 || !scene.nextFrameTriggers.empty()) throw std::runtime_error("Map flags changed unrelated owners");
                ++pass;
            } catch(const std::exception& e) {++fail;std::cout<<"FAIL map-camera "<<count<<": "<<e.what()<<'\n';}
            ++count;
        }
        if(count!=128) throw std::runtime_error("Map-camera fixture inventory");
        // Mixed unsupported owners refuse atomically, before either supported bit.
        Bytes c;c.data.resize(256);FieldSceneServices scene(c);FieldTileMap map;map.scriptFlags=0x1200;map.optionDc33=map.optionDc34=true;scene.view.map=&map;
        bool stopped=false;try {scene.apply({{0,0,0},0x64,{0x141,0}});} catch(const Unsupported&) {stopped=true;}
        if(!stopped || map.scriptFlags!=0x1200 || !map.optionDc33 || !map.optionDc34) throw std::runtime_error("Mixed unsupported flags mutated state");
        ++pass;
    } catch(const std::exception& e) {++fail;std::cout<<"FAIL "<<e.what()<<'\n';}
    std::cout<<pass<<" map-camera flag cases, "<<fail<<" failures\n";return fail?1:0;
}
