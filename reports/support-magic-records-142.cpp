#include "battle_tables.h"
#include "battle_controls.h"
#include <iostream>
using namespace seraph;
int main(int argc,char** argv){try{if(argc!=2)return 2;const std::filesystem::path root=argv[1];BattlePersistentState g;loadBattleTables(g,Bytes::load(root/"boot_data.dat"));BattleControls labels;loadBattleControlMessages(labels,Bytes::load(root/"system_message.msd"),1);
 const auto dump=[](const char* kind,int id,ConstBattleImageView m,const std::string& name){std::cout<<kind<<' '<<id<<" name="<<name<<" bytes=";for(auto b:m.bytes().data)std::cout<<std::hex<<unsigned(b)<<',';std::cout<<std::dec<<'\n';};
 for(int id:{166,167,179,182,190,191,201,202})dump("MAGIC",id,g.magic.at(id).view(),labels.spells.at(id)[0]);
 return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
