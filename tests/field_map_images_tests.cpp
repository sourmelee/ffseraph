#include "field_actors.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <sstream>
using namespace seraph;
namespace {
using A=FieldActor;
void require(bool ok,const char* text) {if(!ok) throw std::runtime_error(text);}
FieldImage image(const std::string&,int,int) {return {{1,1,{13,27,39,255}},{},{},{}};}
std::uint32_t next(std::uint32_t& seed) {seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;}
std::int32_t signedWord(std::uint32_t n) {return n<=INT32_MAX ? std::int32_t(n) : std::int32_t(std::int64_t(n)-0x100000000LL);}
bool empty(const FieldResources& r) {
    for(const auto& info:r.characters()) if(info.image!=-1 || info.owners!=0 || info.asset) return false;
    for(const auto& target:r.palette.targets.actors) if(target.imageInfo!=-1) return false;
    for(int i=44;i<108;++i) if(r.palette.controllers.texture(i).valid || r.palette.controllers.controller(i).flags) return false;
    return true;
}
void replay(const std::string& line) {
    std::istringstream in(line);std::uint32_t seed;in>>seed;
    for(int i=44;i<108;++i) {int id;in>>id;require(id==i,"original palette disposal order");}
    Bytes constants;constants.data.resize(256);FieldResources resources(image);FieldActors actors(constants,resources,{});
    for(int i=0;i<64;++i) {
        resources.setCharacterImage(i,i%4,0);
        for(auto& value:actors.at(i).words) value=signedWord(next(seed));
        resources.palette.targets.actors[i].eventId=actors.at(i)[A::id];
        resources.palette.targets.actors[i].active=(actors.at(i)[A::flags]&0x400)!=0;
    }
    auto targets=resources.palette.targets.actors;
    // Stale, unowned texture slots must also be invalidated by the bulk phase.
    for(int i=44;i<108;++i) {
        resources.palette.controllers.loadImage(i,true,7);
        resources.palette.controllers.setChange(i,2,{12,34,56,255},9,1,true);
    }
    actors.disposeImagesForMapInit();
    for(int i=0;i<64;++i) {
        for(auto value:actors.at(i).words) {std::uint32_t expected;in>>expected;require(std::uint32_t(value)==expected,"original actor image/flag invalidation");}
        require(resources.palette.targets.actors[i].eventId==targets[i].eventId
            && resources.palette.targets.actors[i].active==targets[i].active,"image phase reset actor identity/visibility");
    }
    require(bool(in),"truncated image fixture");std::string extra;require(!(in>>extra),"trailing image fixture values");
    require(empty(resources),"image phase retained owned or stale character texture");
}
void boundary(int n) {
    int decodes=0;FieldResources r([&](const std::string& prefix,int id,int palette){++decodes;return image(prefix,id,palette);});
    if(n==0) {
        r.setCharacterImage(0,19,0);r.setCharacterImage(63,19,0);
        require(decodes==1 && r.characters()[0].owners==2,"shared image setup");
        r.disposeCharacterImages();r.releaseCharacterImage(0);r.releaseCharacterImage(63);r.disposeCharacterImages();
        require(empty(r) && decodes==1,"repeated image disposal underflow/reload");
        r.setCharacterImage(1,19,0);r.setCharacterImage(2,19,0);
        require(decodes==2 && r.characters()[0].owners==2 && r.palette.targets.actors[1].imageInfo==0,"disposed image reused without fresh ownership");
    } else if(n==1) {
        for(int i=0;i<64;++i) r.setCharacterImage(i,i,0);
        r.disposeCharacterImages();require(empty(r),"full registry survived invalidation");
        for(int i=0;i<64;++i) r.setCharacterImage(i,100+i,1);
        require(decodes==128 && r.characters()[63].owners==1 && r.characters()[63].image==163,"registry unavailable after map image reset");
    } else {
        r.setCharacterImage(0,13,0);r.palette.targets.actors[0].eventId=125;r.palette.targets.actors[0].active=true;
        r.setChipImage(0,7,2);r.setChipImage(1,8,1);
        for(int id:{43,108,109,110,111,126,127}) {
            if(id!=108 && id!=109) r.palette.controllers.loadImage(id,true,4);
            r.palette.controllers.setChange(id,2,{7,8,9,255},12,1,true);
        }
        r.palette.controllers.sync();r.disposeCharacterImages();
        require(empty(r) && r.chips()[0]->pixels.rgba==std::vector<std::uint8_t>{13,27,39,255}
            && r.chips()[1].has_value() && r.palette.targets.mapChips==std::array<int,2>{7,8},"image reset disposed map chips");
        for(int id:{43,108,109,110,111,126,127})
            require(r.palette.controllers.texture(id).valid && r.palette.controllers.controller(id).elapsed==1
                && r.palette.controllers.controller(id).duration==12,"image reset changed another palette owner");
        r.setChipImage(0,7,2);require(decodes==3,"unchanged chip unnecessarily redecoded");
    }
}
}
int main(int argc,char** argv) {
    int pass=0,fail=0;
    try {
        require(argc==2,"Expected image teardown fixture");std::ifstream file(argv[1]);std::string line;
        std::getline(file,line);require(line=="SERAPH_MAP_IMAGES_ARM_V1","image fixture version");int records=0;
        while(std::getline(file,line)) if(!line.empty()) {
            try{replay(line);++pass;}catch(const std::exception& e){++fail;std::cout<<"FAIL ARM["<<records<<"] "<<e.what()<<'\n';}++records;
        }
        require(records==16,"image fixture inventory");
        for(int i=0;i<3;++i) {try{boundary(i);++pass;}catch(const std::exception& e){++fail;std::cout<<"FAIL boundary["<<i<<"] "<<e.what()<<'\n';}}
    }catch(const std::exception& e){++fail;std::cout<<"ERROR "<<e.what()<<'\n';}
    std::cout<<pass<<" map-image checks, "<<fail<<" failures\n";return fail?1:0;
}
