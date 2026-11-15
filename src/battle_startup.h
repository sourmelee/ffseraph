#pragma once
#include "battle_enemy.h"
#include "field_runtime.h"

namespace seraph {
// Original allocation-category stack, separate from the desktop allocator.
// Native owners remain real C++ owners; this records set/resetMemoryListType.
struct BattleAllocationTags {
    int current=1;
    std::array<int,16> previous{};
    unsigned count=0;
    void set(int);
    void restore();
};
struct BattleInitTailWork {
    unsigned stage=0;
    bool completed=false;
    int result=0;
    std::vector<int> objectOrder;
};
// Shared original ObjManager traversal. The reached stationary objects cache
// placement/color before advancing their embedded clocks, in used-list order.
void execBattleObjects(BattleState&,FieldEffects&,std::array<BattlePlayerModel,13>&,
    BattleInitWork&,BattleEnemyWork&,std::vector<int>& order);
// FFOracle presentation contract: original MovePos and one MtxObjCtrl::Exec.
// Home/reference coordinates belong to the caller, not MovePos itself.
bool moveBattleActorTo(BattlePlayerModel&,ConstBattleImageView,int x,int y,int frames,int endAnimation);
void moveBattleActorForEscape(BattlePlayerModel&,ConstBattleImageView,EffectObjectView&);
void execBattleModel(BattlePlayerModel&,bool enabled,std::uint32_t& executions);
bool moveBattleActorHome(BattleState&,unsigned,BattlePlayerModel&,FieldEffects&,bool restoreFacing,int frames=-1);
void setBattlePlayerBasePosition(BattleImageView,int edition);
void moveBattleActorForward(BattleState&,unsigned,BattlePlayerModel&,FieldEffects&,int frames=-1);
// BattleScriptExec opcode 0x50: mode 0 relative / 3 absolute move of the reference point, 1 MoveBasePos, 2 MoveActionPos.
void moveBattleActorScript(BattleState&,unsigned slot,BattlePlayerModel&,FieldEffects&,unsigned mode,int x,int y,int frames);
// BattleScriptExec opcode 0x53 sets the base and reference point without changing movement.
void setBattleScriptActorPosition(BattleImageView,BattlePlayerModel&,const FieldEffects&,unsigned mode,int x,int y,int edition);
// Exact InitBtl tail, using the real shared sound/pools and embedded owners.
// A retained callee resumes after completed preceding stages without replay.
void finishBattleInitTail(BattleInitTailWork&,BattleState&,FieldSceneServices&,
    BattleAllocationTags&,FieldEffects&,std::array<BattlePlayerModel,13>&,
    BattleInitWork&,BattleEnemyWork&,const std::function<void(const char*)>& record={});
}
