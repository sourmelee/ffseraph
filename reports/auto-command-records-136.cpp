#include "battle_tables.h"
#include "battle_controls.h"
#include <iostream>
using namespace seraph;
int main(int argc,char** argv){try{if(argc!=2)return 2;const std::filesystem::path root=argv[1];BattlePersistentState g;loadBattleTables(g,Bytes::load(root/"boot_data.dat"));BattleControls labels;loadBattleControlMessages(labels,Bytes::load(root/"system_message.msd"),1);
 const auto dump=[](const char* kind,int id,ConstBattleImageView m,const std::string& name){std::cout<<kind<<' '<<id<<" name="<<name<<" bytes=";for(auto b:m.bytes().data)std::cout<<std::hex<<unsigned(b)<<',';std::cout<<std::dec<<'\n';};
 for(const auto& [id,img]:g.magic){const auto m=img.view();if(!m.u16(0x22)&&!m.u16(0x24)&&m.u8(0x3e)==1&&(m.u16(0x40)&0x600)&&!(m.u16(0x40)&~0x600U))dump("MAGIC",id,m,labels.spells.at(id)[0]);}
 for(const auto& [id,img]:g.items){const auto m=img.view();if(!m.u8(0x10)&&(m.u16(0x20)&4)&&g.magic.count(m.u16(0x1c))){const auto effect=g.magic.at(m.u16(0x1c)).view();if(effect.u8(0x3e)==1&&(effect.u16(0x40)&0x600)&&!(effect.u16(0x40)&~0x600U))dump("ITEM",id,m,labels.items.at(id)[0]);}}
 return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
