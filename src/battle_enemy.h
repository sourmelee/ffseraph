#pragma once
#include "battle_models.h"

namespace seraph {
// Reuse the native embedded-controller payload. Enemy templates live alongside
// the two original actor controllers; the scene object's binding list is copied.
struct BattleEnemyModelWork {std::array<BattlePlayerModel,2> controllers;};
struct BattleEnemyObject {
    int index=-1,actorSlot=-1,enemyId=-1;
    std::array<int,2> rawPosition{};
    int flags=0;
    bool present=false,active=false,autoRelease=false,complete=false;
    bool updateEnabled=true;
    std::uint32_t executions=0;
};
struct BattleEnemyWork {
    std::array<BattleEnemyModelWork,8> templates;
    std::array<std::optional<BattleEnemyObject>,8> objects;
    unsigned next=0;
    bool completed=false;
};
// SetMagicStatus(_,0,_): Float has no timer and respects both immunity owners.
bool setBattleMagicFloatStatus(BattleImageView);
void setBattleEnemyModel(BattleEnemyModelWork&,BattleImageView,int image,int palette,
    bool alternate,FieldEffects&,FieldResources&,const BattleAnimationLoader&,const BattlePlayerModel* currentObject=nullptr);
void copyBattleEnemyController(BattlePlayerModel&,const BattlePlayerModel&);
// Auto timed statuses are a later explicit callee boundary when any bit0..17
// is present. The actual opening enemy has none; no status call is skipped.
void setBattleEnemy(BattleEnemyObject&,BattleEnemyModelWork&,BattlePlayerModel& objectModel,
    BattleState&,unsigned actorSlot,int enemyId,int x,int y,int flags,
    BattlePersistentState&,FieldEffects&,FieldResources&,const BattleAnimationLoader&);
}
