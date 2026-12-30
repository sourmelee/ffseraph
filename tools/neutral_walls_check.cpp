// For a module whose maps are Final Fantasy Dimensions' own (FFOracle
// tools/ffd_module.py): the walls of a packed map of the module against the
// game's map it was made from. A private run on the owner's files; nothing of
// the game is in this repository.
//
//   seraph_neutral_walls ANDROID GROUP MAP MODULE_MAP [GROUP MAP MODULE_MAP ...]
//
// ANDROID is the folder of the game's files, MODULE_MAP a maps/NAME.map of the
// module; for a map with levels NAME.map@0,1 names the layers of the game they
// are, and each is asked by itself. Every step of the map is asked twice of the field's own rule of
// passing (fieldMapPass, the original's CheckMovePass): once with the game's
// map and chips as the game shell loads them, once with the module's map as
// the neutral core lays it out (src/neutral/field_map.cpp). A step is a
// square of the game's map that is not blocked, and one of the four
// directions; a blocked square must be blocked in the module too. Prints the
// counts and the first that differ; ends with 1 when one does.
#include "field_walk.h"
#include "neutral/field_map.h"
#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
#include <string>
using namespace seraph;
int main(int argc,char** argv){
    if(argc<5||(argc-2)%3!=0){std::cerr<<"usage: seraph_neutral_walls ANDROID GROUP MAP MODULE_MAP [GROUP MAP MODULE_MAP ...]\n";return 2;}
    const std::filesystem::path root=argv[1];
    long maps=0,steps=0,pass=0,walls=0,differ=0,unasked=0,lifts=0;
    try{
        const auto capk=Bytes::load(root/"capk.dat");
        for(int at=2;at+2<argc;at+=3){
            const std::string group=argv[at];const int number=std::atoi(argv[at+1]);std::string file=argv[at+2];
            std::vector<unsigned> layers;
            if(const auto sign=file.rfind('@');sign!=std::string::npos){
                std::istringstream list(file.substr(sign+1));file.resize(sign);
                for(std::string one;std::getline(list,one,',');)layers.push_back(unsigned(std::stoul(one)));
            }
            const auto entries=mapPackIndex(Bytes::load(root/("mpkh"+group+".dat")));
            const auto found=std::find_if(entries.begin(),entries.end(),[&](const MapPackEntry& e){return e.mapId==number;});
            if(found==entries.end())throw std::runtime_error("The game has no map "+std::to_string(number)+" in group "+group+".");
            const auto game=fieldTileMap(mapPackChunk(Bytes::load(root/("mpk"+group+"_"+std::to_string(found->pack)+".dat")),*found));
            std::array<std::vector<FieldChip>,2> chips;
            for(unsigned i=0;i<2;++i)if(game.images.ids[i]>=0)chips[i]=fieldChipAttributes(capk,unsigned(game.images.ids[i]));
            // The field reads chip 0 of the first list for a square without a tile, also where a map has no first sheet.
            for(auto& list:chips)if(list.size()<256)list.resize(256,FieldChip{});
            std::ifstream in(file,std::ios::binary);
            const std::vector<std::uint8_t> packed((std::istreambuf_iterator<char>(in)),std::istreambuf_iterator<char>());
            const auto module=neutral::ModuleMap::read(packed);
            const auto laid=neutral::fieldMap(module);
            if(module.width!=game.start.width||module.height!=game.start.height)
                throw std::runtime_error(file+" is not the size of map "+std::to_string(number)+".");
            ++maps;
            if(layers.empty())layers.push_back(game.start.layer);
            if(layers.size()!=module.levels.size())throw std::runtime_error(file+" has "+std::to_string(module.levels.size())+" levels.");
            for(int level=0;level<int(layers.size());++level){const auto layer=layers[std::size_t(level)];
            for(int y=0;y<module.height;++y)for(int x=0;x<module.width;++x)for(unsigned d=0;d<4;++d){
                bool original=false;
                try{
                    // Nobody stands on a blocked square; it only has to be a wall here as well.
                    const auto on=fieldCellCollision(game,chips,layer,x,y);
                    if((on.effects&1)&&!(on.effects&2)){
                        if(d==0){++walls;if(!module.blocked(x,y,level)&&++differ<=12)std::cout<<file<<": "<<x<<","<<y<<" is a wall in the game and not in the module\n";}
                        continue;
                    }
                    if(d==0&&module.blocked(x,y,level)&&++differ<=12)std::cout<<file<<": "<<x<<","<<y<<" is a wall in the module and not in the game\n";
                    original=fieldMapPass(game,chips,layer,x,y,d);
                }
                catch(const Unsupported&){++unasked;continue;}
                const bool here=neutral::mayStep(laid,x,y,d,level);
                ++steps;pass+=original;
                if(original!=here&&++differ<=12)
                    std::cout<<file<<": from "<<x<<","<<y<<" direction "<<d<<": the game "<<(original?"passes":"stops")
                             <<", the module "<<(here?"passes":"stops")<<"\n";
            }
            // Where one comes to stand on another layer (the flags 4, 8 and 0x800 of a square, in this order).
            for(int y=0;y<module.height;++y)for(int x=0;x<module.width;++x){
                const auto on=fieldCellCollision(game,chips,layer,x,y);
                if(module.blocked(x,y,level))continue;
                const auto to=on.effects&4?0u:on.effects&8?1u:on.effects&0x800?2u:layer;
                const auto here=layers[std::size_t(module.lifted(x,y,level))];
                lifts+=here!=layer;
                if(to!=here&&to<game.layers.size()&&game.layers[to].enabled&&++differ<=12)
                    std::cout<<file<<": "<<x<<","<<y<<" on layer "<<layer<<" leads to layer "<<to<<" in the game and to "<<here<<" in the module\n";
            }}
        }
    }catch(const std::exception& error){std::cerr<<"refused: "<<error.what()<<"\n";return 2;}
    std::cout<<maps<<" maps, "<<walls<<" walls, "<<steps<<" steps asked ("<<pass<<" pass), "<<lifts<<" squares that lead to another layer, "<<differ<<" answered differently, "<<unasked
             <<" the field does not answer for the game's map\n";
    return differ?1:0;
}
