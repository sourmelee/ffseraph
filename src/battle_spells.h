#pragma once
#include "battle_menu.h"
#include "battle_action_exec.h"
#include "battle_members.h"

namespace seraph {
// Category lists and resource rules are shared by all spell commands. Execution
// below retains explicit owners for spell families beyond early White Magic.
std::vector<int> battleSpellCommandList(const BattlePersistentState&,const BattleMemberTables&,int member,int command,
    const std::array<std::int32_t,640>&,const std::function<int(int)>&,bool memorandom=false);
int battleMagicCost(const BattlePersistentState&,ConstBattleImageView,ConstBattleImageView magic);
bool battleMagicSealedOK(ConstBattleImageView actor,ConstBattleImageView magic);
void checkBattleSpellMenu(BattleState&,const BattlePersistentState&,const std::function<void()>& update={});
void startBattleSpellMenu(BattleState&,const BattlePersistentState&,const BattleMenuServices&,bool build,bool keep);
void clearBattlePoisonStatus(BattleState&,unsigned);
bool battleMagicHit(BattleState&,BattlePersistentState&,unsigned attacker,unsigned target,bool reflected=false);
int calcBattleMagicDamage(BattleState&,BattlePersistentState&,unsigned attacker,unsigned target);
// The plain physical-backed HP family has no script, status, drain or grouped
// presentation owners. All other newly learned spells keep their family guard.
bool battlePhysicalMagicFamily(ConstBattleImageView magic);
void calcBattlePhysicalMagicHPDamage(BattleState&,BattlePersistentState&,unsigned attacker,unsigned target);
struct BattleSpellServices {
    std::function<void(const std::string&,int,int)> message;
    // bank, entry, base, target, variant, priority, weapon, flip
    std::function<void(int,int,int,int,int,int,int,bool)> effect;
};
void execBattleSpellAction(BattleState&,BattlePersistentState&,unsigned partySlots,unsigned slot,
    const BattleActionServices&,const BattleSpellServices&);
}
