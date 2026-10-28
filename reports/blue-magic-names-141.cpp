#include "battle_controls.h"
#include <iostream>
using namespace seraph;
int main(int argc,char** argv){if(argc!=2)return 2;BattleControls c;loadBattleControlMessages(c,Bytes::load(std::filesystem::path(argv[1])/"system_message.msd"),1);for(int id:{5,6,7})std::cout<<id<<' '<<c.commands.at(id)[0]<<'\n';}
