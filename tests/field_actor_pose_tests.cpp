#include "field_actor_commands.h"
#include <fstream>
#include <iostream>
#include <sstream>
using namespace seraph;
namespace {
using A=FieldActor;
void require(bool ok,const char* why) {if(!ok) throw std::runtime_error(why);}
Bytes bytes(const std::string& line) {Bytes b;std::istringstream in(line);int v;while(in>>v) b.data.push_back(std::uint8_t(v));return b;}
void replay(const std::string& line,const Bytes& c,const Bytes& types) {
    std::istringstream in(line);int tick,count;in>>tick>>count;std::vector<int> queue(count);for(auto& v:queue) in>>v;
    A a,expected;for(auto& v:a.words) in>>v;for(auto& v:expected.words) in>>v;
    int sequence;float phase,rate;in>>sequence>>phase>>rate;require(bool(in),"truncated pose fixture");
    FieldResources resources([](const auto&,int,int)->FieldImage {throw std::runtime_error("pose loaded image");});
    FieldActors actors(c,resources,{});FieldTileMap map;map.start.width=map.start.height=8;map.layers.resize(3);
    for(auto& l:map.layers) {l.enabled=true;l.tiles.assign(64,0);}
    std::array<std::vector<FieldChip>,2> chips;chips[0]={{15,0}};
    const auto slot=std::size_t(a[A::slot]);actors.at(slot)=a;
    std::copy(queue.begin(),queue.end(),actors.commands(slot).begin());
    std::array<FieldActorAnimationState,64> clocks;clocks[slot]={2,7.25f,1.5f,true};const auto others=actors.slots();
    FieldActorCommands commands{actors,c,types,map,chips,[&](std::size_t i)->FieldActorAnimationState& {return clocks.at(i);},
        [](FieldCell)->std::optional<FieldContactEvent>{return {};},[](int)->int {throw std::runtime_error("unexpected queue completion RNG");}};
    if(tick) commands.tick(slot);else fieldActorStateCommand(actors.at(slot),clocks[slot],queue[0],c,types);
    if(actors.at(slot).words!=expected.words) {
        for(unsigned i=0;i<50;++i) if(actors.at(slot).words[i]!=expected.words[i]) std::cout<<" word"<<i<<" got="<<actors.at(slot).words[i]<<" expected="<<expected.words[i]<<'\n';
        throw std::runtime_error("pose/flag actor words differ from ARM");
    }
    require(clocks[slot].sequence==sequence && clocks[slot].phase==phase && clocks[slot].rate==rate,"pose controller differs from ARM");
    require(std::equal(queue.begin(),queue.end(),actors.commands(slot).begin()),"pose changed queue storage");
    for(unsigned i=0;i<64;++i) if(i!=slot) require(actors.at(i).words==others[i].words,"pose changed unrelated actor");
}
}
int main(int argc,char** argv) {
    int pass=0,fail=0;
    try {
        require(argc==2,"Expected pose fixture");std::ifstream file(argv[1]);std::string line;
        std::getline(file,line);require(line=="SERAPH_ACTOR_POSE_ARM_V1","pose fixture version");
        std::getline(file,line);const auto c=bytes(line);std::getline(file,line);const auto types=bytes(line);
        int rows=0;while(std::getline(file,line)) if(!line.empty()) {try {replay(line,c,types);++pass;} catch(const std::exception& e) {++fail;std::cout<<"FAIL pose "<<rows<<": "<<e.what()<<'\n';}++rows;}
        require(rows==320,"pose fixture inventory");
    } catch(const std::exception& e) {++fail;std::cout<<"FAIL "<<e.what()<<'\n';}
    std::cout<<pass<<" actor-pose cases, "<<fail<<" failures\n";return fail?1:0;
}
