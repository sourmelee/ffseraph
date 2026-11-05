#include "field_config.h"

namespace seraph {
void fieldConfigVolumes(BattlePersistentState& game,int bgm,int se) {
    // ConfigFunc copies slider words. Range enforcement belongs to the widget.
    game.configBgmVolume=bgm;game.configSeVolume=se;
}
bool fieldConfigChoice(BattlePersistentState& game,int id) {
    if(id>=0x1b4&&id<=0x1b6)game.configMovement=id-0x1b4;
    else if(id>=0x1b7&&id<=0x1b8)game.configCursor=id==0x1b8;
    else if(id>=0x1b9&&id<=0x1ba)game.configActive=id-0x1b9;
    else if(id>=0x1bb&&id<=0x1bc)game.configCommandMemory=id-0x1bb;
    else if(id>=0x1bd&&id<=0x1c2)game.configBattleSpeed=id-0x1bd;
    else if(id>=0x1c3&&id<=0x1c8)game.configMessageSpeed=id-0x1c3;
    else if(id>=0x1cd&&id<=0x1ce)game.configFixScreen=id-0x1cd;
    else if(id>=0x1cf&&id<=0x1d0)game.configSoundtrack=id-0x1cf;
    else return false;
    return true;
}
}
