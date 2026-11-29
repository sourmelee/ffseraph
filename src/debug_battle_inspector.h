#pragma once
#include <array>
#include <deque>
#include <string>
#include <vector>
#include <cstdint>

namespace seraph {
class FieldStoryRuntime;
struct DebugBattleActorSample {
    bool visible=false,party=false,acting=false;
    int hp=0,mp=0,action=0,step=0;
    std::uint32_t result=0;
};
using DebugBattleSample=std::array<DebugBattleActorSample,13>;
DebugBattleSample debugBattleSample(const FieldStoryRuntime&);
void observeDebugBattle(const FieldStoryRuntime&,const DebugBattleSample& before,std::deque<std::string>& recent);
struct DebugBattleInspection {
    std::string location,wait,queue,diagnostic;
    std::vector<std::string> roster;
};
DebugBattleInspection inspectDebugBattle(const FieldStoryRuntime&,bool revealEnemies,const std::string& stop);
}
