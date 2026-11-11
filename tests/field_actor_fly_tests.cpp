// Queue commands 0x0c / 0x0d (rise / descend, actions 7 / 8) against 256 original SetCharaCommand +
// MoveCharaAction runs (tools/export_actor_fly_arm.py).
#include "field_actor_commands.h"
#include <fstream>
#include <iostream>
#include <sstream>
using namespace seraph;
int main(int argc,char** argv) {
    int pass=0,fail=0;try {
        if(argc!=2) throw std::runtime_error("Expected fly actor fixture");std::ifstream file(argv[1]);std::string line;std::getline(file,line);
        if(line!="SERAPH_ACTOR_FLY_ARM_V1") throw std::runtime_error("Fly fixture version");
        auto bytes=[&]{std::getline(file,line);Bytes b;std::istringstream in(line);int n;while(in>>n) b.data.push_back(std::uint8_t(n));return b;};const auto constants=bytes(),types=bytes();
        FieldTileMap map;map.start.width=map.start.height=8;map.layers.resize(3);for(auto& l:map.layers) {l.enabled=true;l.tiles.assign(64,0);}
        std::array<std::vector<FieldChip>,2> chips;chips[0]={{15,0}};int count=0;
        while(std::getline(file,line)) if(!line.empty()) {
            try {
                std::istringstream in(line);int command,ticks,lo,hi;in>>command>>ticks>>lo>>hi;FieldActor a,expected;
                for(auto& w:a.words) in>>w;for(auto& w:expected.words) in>>w;int seq;float phase,rate;in>>seq>>phase>>rate;if(!in) throw std::runtime_error("Truncated fly fixture");
                auto c=constants;c.data[0x3f]=std::uint8_t(lo);c.data[0x40]=std::uint8_t(hi);FieldActorAnimationState clock{2,7.25f,1.5f,true};
                fieldActorFlyCommand(a,clock,command,c,types);
                for(int i=0;i<ticks;++i) fieldActorMotor(a,clock,map,chips,types);
                if(a.words!=expected.words) {for(unsigned i=0;i<50;++i) if(a.words[i]!=expected.words[i]) std::cout<<" word"<<i<<" got="<<a.words[i]<<" expected="<<expected.words[i]<<'\n';throw std::runtime_error("Actor differs from ARM");}
                if(clock.sequence!=seq || clock.phase!=phase || clock.rate!=rate) throw std::runtime_error("Fly controller differs from ARM");++pass;
            } catch(const std::exception& e) {++fail;std::cout<<"FAIL fly "<<count<<": "<<e.what()<<'\n';}++count;
        }
        if(count!=256) throw std::runtime_error("Fly fixture inventory");
    } catch(const std::exception& e) {++fail;std::cout<<"FAIL "<<e.what()<<'\n';}
    std::cout<<pass<<" original rise / descend actor cases, "<<fail<<" failures\n";return fail?1:0;
}
