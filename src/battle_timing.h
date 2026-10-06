#pragma once
#include "battle_actors.h"

namespace seraph {
using BattleRowBox=std::function<std::array<float,2>(unsigned)>;
void checkBattleEnemyPosition(BattleState&,const BattleRowBox&);
void initBattleBaseTimer(BattleState&,unsigned partySlots);
// Original callee boundaries. Gameplay must supply real ownership services;
// isolated ARM fixtures record the same two hooks stubbed by FFOracle.
struct BattleATBServices {
    std::function<void(unsigned)> clearWaitEffect;
    std::function<void(unsigned,int,bool)> startAction;
};
struct BattleATBWaitWork {
    enum Phase { start,clearWait,threshold,confuse,startWaitAction,berserk,done } phase=start;
    bool clearEffect=false,waitAction=false;
};
void initBattleATBWait(BattleATBWaitWork&,BattleState&,unsigned slot,const BattleATBServices&);
struct BattleStartATBWork {
    bool baseInitialized=false,completed=false;
    unsigned nextActor=0;
    BattleATBWaitWork wait;
};
void setBattleStartATB(BattleStartATBWork&,BattleState&,unsigned partySlots,BattleRandom&,
    const BattleATBServices&);
}
