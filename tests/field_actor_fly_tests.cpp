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
    // 0.1.219: random turns 0x1a / 0x1b, original ARM CommandToMoveDir (look, Rand value -> direction).
    {   const int side[8][2]{{2,3},{3,2},{1,0},{0,1},{2,3},{3,2},{2,3},{3,2}};
        const int three[8][3]{{0,2,0},{0,1,0},{0,1,2},{0,1,2},{0,2,0},{0,1,0},{0,2,0},{0,1,0}};
        for(int look=0;look<8;++look){
            for(int r=0;r<2;++r){int bound=-1;const int d=fieldRandomTurnDirection(look,0x1a,[&](int n){bound=n;return r;});if(d==side[look][r]&&bound==2)++pass;else{++fail;std::cout<<"FAIL turn 0x1a look "<<look<<" r "<<r<<'\n';}}
            for(int r=0;r<3;++r){int bound=-1;const int d=fieldRandomTurnDirection(look,0x1b,[&](int n){bound=n;return r;});if(d==three[look][r]&&bound==3)++pass;else{++fail;std::cout<<"FAIL turn 0x1b look "<<look<<" r "<<r<<'\n';}}
        }
        if(fieldActorRandomTurnLegacyBoundary("Actor queue command 27 is not implemented for actor 4 slot 3 owner 1 index 3")&&!fieldActorFlyLegacyBoundary("Actor queue command 27 is not implemented for actor 4 slot 3 owner 1 index 3"))++pass;else{++fail;std::cout<<"FAIL random turn legacy boundary\n";}
    }
    // 0.1.248: side turns 0x14..0x19 (table words 0x081 / 0x091) use the same DAT_001798c0 row as
    // the ARM-checked 0x1a draws, with the side fixed by the command's low bit.
    {   for(int look=0;look<8;++look)for(int cmd=0x14;cmd<=0x19;++cmd){
            const int d=fieldSideTurnDirection(look,cmd);
            const int arm=fieldRandomTurnDirection(look,0x1a,[&](int){return cmd&1;});
            if(d==arm)++pass;else{++fail;std::cout<<"FAIL side turn "<<cmd<<" look "<<look<<'\n';}
        }
        const std::string stop="Actor queue command 25 is not implemented for actor 10 slot 9 owner 20 index 0";
        if(fieldActorSideTurnLegacyBoundary(stop)&&!fieldActorRandomTurnLegacyBoundary(stop)&&
           !fieldActorSideTurnLegacyBoundary("Actor queue command 26 is not implemented for actor 10 slot 9 owner 20 index 0"))++pass;
        else{++fail;std::cout<<"FAIL side turn legacy boundary\n";}
    }
    std::cout<<pass<<" original rise / descend and random turn actor cases, "<<fail<<" failures\n";return fail?1:0;
}
