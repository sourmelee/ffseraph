#include "field_runtime.h"
#include "field_walk.h"
#include <fstream>
#include <iostream>
#include <sstream>
using namespace seraph;
namespace {
void clampProfiles(std::istream& file){
    unsigned selectors,values,flags,mirrors,expectedFlags,expectedOverhead,teleport,terrain,minimap,camera,count=0;
    while(file>>selectors>>values>>flags>>mirrors>>expectedFlags>>expectedOverhead>>teleport>>terrain>>minimap>>camera){
        Bytes constants;constants.data.resize(256);FieldSceneServices scene(constants);FieldTileMap map;
        const bool initialClamp=bool(flags&0x80U); // dc32 is independent of the four fixture mirrors.
        map.scriptFlags=flags;map.overhead=mirrors?2:0;map.clampCamera=initialClamp;map.optionDc30=mirrors&1;
        map.optionDc31=mirrors&2;map.optionDc33=mirrors&4;map.optionDc34=mirrors&8;
        map.layers.resize(2);map.layers[0].scrollX=8;map.layers[1].scrollY=16;scene.view.map=&map;
        FieldBanks banks(0);banks.map=FieldMapReferences{};banks.map->flags={map.optionDc31,map.optionDc30};
        scene.view.mapReferences=&banks.map;
        if(!scene.apply({{0,0,0},0x64,{int(selectors),int(values)}})||map.scriptFlags!=expectedFlags||map.overhead!=expectedOverhead||
            map.clampCamera!=initialClamp||map.optionDc30!=bool(teleport)||map.optionDc31!=bool(terrain)||
            map.optionDc33!=bool(minimap)||map.optionDc34!=bool(camera))
            throw std::runtime_error("Map camera owner differs from original ARM profile "+std::to_string(count));
        if(fieldReference(banks,17,0,1,0)!=int(terrain)||fieldReference(banks,17,0,1,1)!=int(teleport))
            throw std::runtime_error("Map reference queries picked the wrong native mirrors");
        if(map.scriptReferenceFlagsChanged!=bool(selectors&0x30U)||map.scriptCameraClampChanged||map.scriptOverheadChanged!=bool(selectors&1U)||
            map.layers[0].scrollX!=8||map.layers[1].scrollY!=16||!scene.nextFrameTriggers.empty())
            throw std::runtime_error("Map camera changed unrelated owners");
        ++count;
    }
    if(!file.eof()||count!=256)throw std::runtime_error("Truncated map camera ARM matrix");
    Bytes constants;constants.data.resize(256);FieldSceneServices scene(constants);FieldTileMap map;
    FieldBanks banks(0);map.clampCamera=true;map.optionDc30=true;map.scriptFlags=0x100;scene.view.map=&map;
    scene.view.mapReferences=&banks.map;
    bool missing=false;try{scene.apply({{0,0,0},0x64,{0x31,0}});}catch(const Unsupported&){missing=true;}
    if(!missing||map.scriptFlags!=0x100||!map.clampCamera||map.overhead||map.scriptReferenceFlagsChanged)
        throw std::runtime_error("Missing live query owner was not rejected before map writes");
    banks.map=FieldMapReferences{};banks.map->flags={false,true};
    for(bool legacy:{false,true}){
        scene.view.retainLegacyOverheadBoundary=legacy;bool stopped=false;
        try{scene.apply({{0,0,0},0x64,{legacy?0x20:0x163,0}});}catch(const Unsupported&){stopped=true;}
        if(!stopped||!map.clampCamera||map.scriptFlags!=0x100||map.scriptReferenceFlagsChanged)
            throw std::runtime_error("Unsupported/archived camera flags mutated the map");
    }
    scene.view.retainLegacyOverheadBoundary=false;
    scene.view.useLegacyMapFlags(true);
    if(!scene.apply({{0,0,0},0x64,{0x30,0x800}})||map.clampCamera||!map.scriptCameraClampChanged||
       !scene.view.legacyMapFlagsEncountered||banks.map->flags!=std::array<bool,2>{false,true})
        throw std::runtime_error("Archived source did not retain the old reference and viewport behavior");
    scene.view.useLegacyMapFlags(false);
    if(!map.clampCamera||map.scriptCameraClampChanged||banks.map->flags!=std::array<bool,2>{true,false})
        throw std::runtime_error("Restored session did not adopt the current flag owners");
    std::cout<<count<<" original ARM map option profiles and atomic/archived boundaries passed\n";
}
}
int main(int argc,char** argv) {
    int pass=0,fail=0;
    try {
        if(argc!=2) throw std::runtime_error("Expected map-camera flag fixture");
        std::ifstream file(argv[1]);std::string line;std::getline(file,line);
        if(line=="SERAPH_MAP_CAMERA_ARM_V1"){clampProfiles(file);return 0;}
        const bool overhead=line=="SERAPH_MAP_OVERHEAD_ARM_V1";
        if(!overhead&&line!="SERAPH_MAP_CAMERA_FLAG_ARM_V1") throw std::runtime_error("Map-camera fixture version");
        int count=0;
        while(std::getline(file,line)) if(!line.empty()) {
            try {
                std::istringstream in(line);unsigned selector,value,flags,outFlags;int d33,d34,out33,out34;
                in>>selector>>value>>flags>>d33>>d34>>outFlags>>out33>>out34;
                unsigned initialOverhead=19,expectedOverhead=19;
                if(overhead)in>>initialOverhead>>expectedOverhead;
                if(!in) throw std::runtime_error("Truncated map-camera fixture");
                Bytes c;c.data.resize(256);FieldSceneServices scene(c);FieldTileMap map;map.scriptFlags=flags;map.optionDc33=d33!=0;map.optionDc34=d34!=0;
                map.clampCamera=true;map.overhead=initialOverhead;map.layers.resize(2);map.layers[0].scrollX=8;map.layers[1].scrollY=16;
                scene.view.map=&map;
                if(!scene.apply({{0,0,0},0x64,{int(selector),int(value)}})) throw std::runtime_error("Missing map flag owner");
                if(map.scriptFlags!=outFlags || map.optionDc33!=(out33!=0) || map.optionDc34!=(out34!=0)) throw std::runtime_error("Native map flags differ from original ARM");
                if(map.overhead!=expectedOverhead || map.scriptOverheadChanged!=bool(selector&1U)) throw std::runtime_error("Live overhead threshold differs from original ARM");
                if(!map.clampCamera || map.layers.size()!=2 || map.layers[0].scrollX!=8 || map.layers[1].scrollY!=16 || !scene.nextFrameTriggers.empty()) throw std::runtime_error("Map flags changed unrelated owners");
                ++pass;
            } catch(const std::exception& e) {++fail;std::cout<<"FAIL map-camera "<<count<<": "<<e.what()<<'\n';}
            ++count;
        }
        if(count!=(overhead?96:128)) throw std::runtime_error("Map-camera fixture inventory");
        // Mixed unsupported owners refuse atomically, before either supported bit.
        Bytes c;c.data.resize(256);FieldSceneServices scene(c);FieldTileMap map;map.scriptFlags=0x1200;map.optionDc33=map.optionDc34=true;scene.view.map=&map;
        bool stopped=false;try {scene.apply({{0,0,0},0x64,{0x143,4}});} catch(const Unsupported&) {stopped=true;}
        if(!stopped || map.scriptFlags!=0x1200 || !map.optionDc33 || !map.optionDc34 || map.overhead || map.scriptOverheadChanged) throw std::runtime_error("Mixed unsupported flags mutated state");
        ++pass;
    } catch(const std::exception& e) {++fail;std::cout<<"FAIL "<<e.what()<<'\n';}
    std::cout<<pass<<" map-camera flag cases, "<<fail<<" failures\n";return fail?1:0;
}
