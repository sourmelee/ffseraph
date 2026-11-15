#pragma once
#include "battle_action_exec.h"
namespace seraph {
struct BattleEnemyTransformServices {
    std::function<void(unsigned,int,int)> model;
    std::function<void(unsigned,unsigned)> copyController;
    std::function<void(int)> disposeTexture;
};
void setBattleEnemyTransformStatus(BattleState&,const BattlePersistentState&,unsigned,bool,const BattleActionServices&,const BattleEnemyTransformServices&);
bool setBattleScriptEnemyModel(BattleState&,const BattlePersistentState&,int selected,int image,int variant,bool animate,
    const BattleActionServices&,const BattleEnemyTransformServices&);
void execBattleEnemyTransform(BattleState&,unsigned,const BattleActionServices&,const BattleEnemyTransformServices&);
}
