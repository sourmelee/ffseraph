#include "seraph.h"
#include <algorithm>
#include <iostream>
using namespace seraph;
int main(int argc,char** argv){try{
 if(argc!=2)throw std::runtime_error("Expected original assets");const std::filesystem::path root=argv[1];const auto index=mapPackIndex(Bytes::load(root/"mpkh0.dat"));const auto row=std::find_if(index.begin(),index.end(),[](const auto& e){return e.mapId==400;});if(row==index.end())throw std::runtime_error("Map400 missing");
 const auto events=fieldEvents(mapPackChunk(Bytes::load(root/("mpk0_"+std::to_string(row->pack)+".dat")),*row));
 for(const auto& e:events)if(e.id()==8)for(unsigned i=0;i<e.commands.size();i++){const auto& c=e.commands[i];std::cout<<"EVENT8 block="<<i<<" payload="<<c.sourceOffset<<" bytes=";for(auto b:c.bytes)std::cout<<std::hex<<unsigned(b)<<' ';std::cout<<std::dec<<'\n';}
 return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
