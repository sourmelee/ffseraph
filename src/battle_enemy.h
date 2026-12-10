#pragma once
#include "battle_models.h"
#include <functional>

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
// SetMagicStatus(actor, k, 10) for each auto timed status bit (BTLACT +0x9c), in bit order
// (FFOracle battle_resolution.md §2.4 SetBtlEnemyParam, ARM). Float (bit 0) is applied here;
// other bits go to the caller's timed-status owner, which returns false when it has none.
// Without an owner the enemy setup stops at the named SetMagicStatus boundary.
inline constexpr char battleEnemyStatusLegacyPrefix[]="SetBtlEnemyParam requires SetMagicStatus(";
using BattleEnemyTimedStatus=std::function<bool(unsigned slot,unsigned type,int duration)>;
void setBattleEnemy(BattleEnemyObject&,BattleEnemyModelWork&,BattlePlayerModel& objectModel,
    BattleState&,unsigned actorSlot,int enemyId,int x,int y,int flags,
    BattlePersistentState&,FieldEffects&,FieldResources&,const BattleAnimationLoader&,
    const BattleEnemyTimedStatus& timedStatus={});
}
