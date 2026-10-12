#pragma once
#include "battle_state.h"

namespace seraph {
// MenuClass::IsBothHand remains a real external owner. It is queried only for
// a party critical roll with one equipped weapon, in original hand order.
struct BattlePhysicalServices {
    std::function<bool(unsigned hand,int partySlot)> isBothHand;
};
bool battleIsBothHand(const BattlePersistentState&,unsigned hand,int memberIndex);
std::int32_t calcBattleElementPoint(BattleState&,unsigned target,std::uint32_t element,bool physical);
std::int32_t calcBattleRacePoint(ConstBattleImageView,std::uint32_t mask);
std::int32_t calcBattleRevisionDamage(BattleState&,const BattlePersistentState&,unsigned attacker,std::int32_t damage,bool physical);
bool checkBattleEquipFlag(const BattlePersistentState&,ConstBattleImageView,std::uint32_t mask);
bool battleAttackRangeBack(const BattleState&,const BattlePersistentState&,unsigned attacker);
bool battlePhysicalAttackHit(BattleState&,BattlePersistentState&,unsigned attacker,unsigned target);
bool checkBattleCritical(BattleState&,BattlePersistentState&,unsigned attacker,const BattlePhysicalServices& = {});
std::int32_t calcBattlePhysicalAttackDamage(BattleState&,BattlePersistentState&,unsigned attacker,unsigned target,std::int32_t percent=100);
bool calcBattleAttackAddStatus(BattleState&,BattlePersistentState&,unsigned attacker,unsigned target);
std::int32_t clampBattleHPDelta(const BattleState&,std::int32_t);
void addBattleDamageHP(BattleState&,unsigned target,std::int32_t);
void addBattleDamageMP(BattleState&,unsigned target,std::int32_t);
std::int32_t calcBattleTargetDivDamage(std::int32_t side,std::int32_t damage,std::int32_t count);
// Pending damage only: DamageActionExec and ReflectionDamage own commit and HP
// mutation. The physical formula must never bypass those later lifecycle steps.
void setBattleNormalPhysicalAttack(BattleState&,BattlePersistentState&,unsigned attacker,unsigned target,bool heal=false);
}
