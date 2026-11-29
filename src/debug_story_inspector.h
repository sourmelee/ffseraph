#pragma once
#include "field_collision.h"

namespace seraph {
class FieldStoryRuntime;
struct DebugStoryTrigger {
    enum class State {ready,running,undetermined};
    int event=0,dx=0,dy=0;
    bool exit=false;
    const char* input=nullptr;
    State state=State::undetermined;
};
std::vector<DebugStoryTrigger> nearbyStoryTriggers(const std::vector<FieldEvent>&,const FieldBanks&,
    const FieldTileMap&,const std::vector<FieldCollisionActor>&,FieldCell,const FieldEventLoop*,int controlId);
struct DebugStoryInspection {
    std::string location,wait,recent,diagnostic;
    std::vector<DebugStoryTrigger> nearby;
};
DebugStoryInspection inspectDebugStory(const FieldStoryRuntime&,const std::string& stop);
std::string debugStoryTriggerLabel(const DebugStoryTrigger&);
}
