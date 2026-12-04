#pragma once
#include "battle_menu.h"
#include "battle_action_exec.h"
#include "battle_members.h"

namespace seraph {
bool battleBoostJumpMagicFamily(ConstBattleImageView);
bool battleScriptedStrikeFamily(ConstBattleImageView);
bool battlePiercingBlastFamily(ConstBattleImageView);
void applyBattleScriptPiercingAttack(BattleState&,BattlePersistentState&,unsigned caster,int magic,int power);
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
bool battleWeaponStatusMagicFamily(ConstBattleImageView magic);
void calcBattlePhysicalMagicHPDamage(BattleState&,BattlePersistentState&,unsigned attacker,unsigned target);
// Plain White/Black healing and damage. Reflect/Runic interception, drain,
// statuses, scripts, grouped effects and special formulas retain their owners.
bool battlePlainHPMagicFamily(ConstBattleImageView magic);
// White/Black HP records with the original bit0 black-screen prelude. Actual
// shared/extra effect IDs, shake and other dependencies retain their owners.
bool battleGroupHPMagicFamily(ConstBattleImageView magic);
// Plain HP spells with side-specific shared effects and original target/background shake.
bool battleSharedHPMagicFamily(ConstBattleImageView magic);
// Factor-only timed White/Black records: Haste/Slow and Protect/Shell. Other
// timed kinds, permanent statuses and special effects keep their owners.
bool battleStatusMagicFamily(ConstBattleImageView magic);
bool battleRegenMagicFamily(ConstBattleImageView magic);
bool battleControlMagicFamily(ConstBattleImageView magic);
bool battleAilmentMagicFamily(ConstBattleImageView magic);
bool battleIncapacitationMagicFamily(ConstBattleImageView magic);
bool battleShapeMagicFamily(ConstBattleImageView magic);
// Pure Confuse/Berserk additions; scripted/special variants remain bounded.
bool battleAutoMagicFamily(ConstBattleImageView magic);
bool battlePetrificationMagicFamily(ConstBattleImageView magic);
bool battleUtilityMagicFamily(ConstBattleImageView magic);
bool battleSupportFAbilityFamily(ConstBattleImageView magic);
bool battleFullCureMagicFamily(ConstBattleImageView magic);
bool battleMegaRaiseMagicFamily(ConstBattleImageView magic);
bool battleScriptedPhysicalFamily(ConstBattleImageView magic);
void applyBattleScriptThunderAttack(BattleState&,BattlePersistentState&,unsigned caster,int magic,int power);
void applyBattleScriptRaiseAttack(BattleState&,BattlePersistentState&,unsigned caster,int magic,int power);
struct BattleSpellServices;
// SetMagicTarget's SetAtkTargetBuf for the caster's current pass: action targets, mask, cleared lists.
void setBattleSpellTargets(BattleState&,BattlePersistentState&,unsigned partySlots,unsigned caster,
    const BattleActionServices&,const BattleSpellServices&);
void applyBattleScriptMagicAttack(BattleState&,BattlePersistentState&,unsigned caster,int magic,int power,bool ownedFamilies=false);
// SetTargetNormalMagicAttack: BSC ATTACK sub-ops 1 (INT) and 2 (MND) on the resolved targets.
void applyBattleTargetNormalMagicAttack(BattleState&,BattlePersistentState&,unsigned caster,bool useInt,bool heal,int base);
bool battleBlueHPMagicFamily(ConstBattleImageView magic);
bool battleFormulaMagicFamily(ConstBattleImageView magic);
void calcBattleFormulaHPDamage(BattleState&,BattlePersistentState&,unsigned caster,unsigned target);
bool battleDrainMagicFamily(ConstBattleImageView magic);
void calcBattleTransferMagicDamage(BattleState&,BattlePersistentState&,unsigned caster,unsigned target);
void applyBattleSpellTargetDamage(BattleState&,BattlePersistentState&,unsigned caster,unsigned target);
void setBattleMagicHits(BattleState&,BattlePersistentState&,unsigned partySlots,unsigned caster,bool retainReflection=false);
// Raise/Arise: pure KO removal, with the original optional full-HP special.
bool battleRevivalMagicFamily(ConstBattleImageView magic);
bool battleConsumableMagicFamily(ConstBattleImageView magic);
bool battleConsumableLegacyOwned(const BattleState&,const BattlePersistentState&);
bool calcBattleControlMagicStatus(BattleState&,unsigned target,unsigned type,int duration,unsigned liveTargets);
bool calcBattleRegenMagicStatus(BattleState&,unsigned target,int duration,unsigned liveTargets);
bool calcBattleFactorMagicStatus(BattleState&,unsigned target,unsigned kind,int duration,unsigned liveTargets);
void calcBattlePlainMagicHPDamage(BattleState&,BattlePersistentState&,unsigned attacker,unsigned target);
inline constexpr char battleSpellRandomFallbackLegacyPrefix[]="BattleScene retained Spell requires original random target fallback: formation ";
inline constexpr char battleSpellRandomAllyLegacyPrefix[]="BattleScene retained Spell action target mode 12 requires its native owner: formation ";
struct BattleSpellServices {
    std::function<void(const std::string&,int,int)> message;
    // bank, entry, base, target, variant, priority, weapon, flip
    std::function<void(int,int,int,int,int,int,int,bool)> effect;
    // Original palette color index, after the per-target effect. The adapter
    // owns actual model textures, palette events and actor62a.
    std::function<void(unsigned,unsigned,int)> targetPalette;
    std::function<std::vector<int>(unsigned,int,unsigned)> targetList;
    bool retainHPFamilyBoundary=false;
    bool retainRandomFallback=false; // Archived "Spell requires original random target fallback" stop.
    // Moogle Dance (script 186) runs only with destination effect anchors (the default since
    // 0.1.220); with an older journal's drawn-position anchors its caster drifts, so it stops.
    bool destinationAnchors=false;
    bool retainTargetMode6=false; // Archived "Spell action target mode 6" stops keep stopping.
    bool retainTargetMode12=false;
    bool retainGroupFamilyBoundary=false;
    bool retainStatusFamilyBoundary=false;
    bool retainRegenFamilyBoundary=false;
    bool retainControlFamilyBoundary=false;
    std::function<void(int)> effectDelay;
    bool retainSharedFamilyBoundary=false;
    bool retainAilmentFamilyBoundary=false;
    bool retainIncapacitationFamilyBoundary=false;
    bool retainShapeFamilyBoundary=false;
    bool retainRevivalFamilyBoundary=false;
    bool retainConsumableBoundary=false;
    std::function<int(int)> itemCount;
    std::function<void(int)> consumeItem;
    bool retainReflectionBoundary=false;
    std::function<void(bool)> activateParameters;
};
void execBattleSpellAction(BattleState&,BattlePersistentState&,unsigned partySlots,unsigned slot,
    const BattleActionServices&,const BattleSpellServices&);
}
