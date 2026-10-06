#pragma once
#include "battle_state.h"

namespace seraph {
// Numeric actor services. Animation and object ownership are separate services;
// these functions cannot acknowledge an unfinished battle lifecycle phase.
void initBattleActor(BattleImageView);
void setBattleMemberStatus(BattleImageView,const MemberStatusImage&,int memberId);
void setBattleEquipmentParam(BattleImageView,const MemberStatusImage*,
    const BattlePersistentState&,const std::array<int,2>& handItems);
void setBattleEnemyNumbers(BattleImageView,const BattleMonsterImage&,int monsterId,BattleRandom&);
void setBattlePlayerNumbers(BattleImageView,const MemberStatusImage&,int memberId);
void finishBattlePlayerNumbers(BattleImageView,const MemberStatusImage&,const BattleState&,
    const BattlePersistentState&);
std::int32_t battleCharacterParam(const BattleState&,ConstBattleImageView,int modifier,int parameter);
std::int32_t battleMyTimer(const BattleState&,ConstBattleImageView);
void setBattleUseWeaponParam(BattleImageView,const MemberStatusImage*,const BattlePersistentState&,int hand);
// BattleSceneInit's ordered prefix, ending BEFORE InitEffectWork(0x23).
// A completed prefix is retained; the host must stop at its next missing service.
void initBattleSceneActorPrefix(BattleState&,int returnMode,unsigned partySlots);
}
