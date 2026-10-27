#include "battle_tables.h"
#include "battle_controls.h"
#include <iostream>
using namespace seraph;
int main(int argc,char** argv){if(argc!=2)return 2;BattlePersistentState g;const std::filesystem::path root=argv[1];loadBattleTables(g,Bytes::load(root/"boot_data.dat"));BattleControls labels;loadBattleControlMessages(labels,Bytes::load(root/"system_message.msd"),1);for(const auto& [id,img]:g.items){const auto m=img.view();if(m.u16(0x2e)&0x100U)std::cout<<id<<' '<<labels.items.at(id)[0]<<" type="<<unsigned(m.u8(0x10))<<" mask="<<m.u16(0x2e)<<" chance="<<unsigned(m.u8(0x30))<<'\n';}return 0;}
