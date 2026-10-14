#pragma once
#include "field_runtime.h"
namespace seraph {
// SceneMain's scalar owners, separate from game-level menu frames.
struct FieldModeWork {
    int previous=0,modeFrames=0,fieldFrames=0,mainFrames=0;
    int pauseState=0,pauseFrames=0,holdCount=0,holdDelay=0,menuWait=0;
    int connectResult=0,textboxFrames=0,battleA=0,battleB=0;
    bool hold=false;
};
struct FieldModeServices {
    std::array<int,5> menuTable{};
    int controlPosition=0;
    // Return values: MenuFunc, MoveConnect (busy), IsMessageActive, IsPlayBGM.
    std::function<int(const std::string&,const std::vector<int>&)> call;
    std::function<void()> main,init,battle,end,updateInit;
};
void fieldUpdateMode(FieldEventMode&,FieldModeWork&,FieldBanks&,const Bytes&);
void fieldModeFrame(FieldEventMode&,FieldModeWork&,FieldBanks&,const Bytes&,
    int& miniMap,const int& nextMiniMap,std::vector<FieldTrigger>&,const FieldModeServices&,unsigned* prints=nullptr);
}
