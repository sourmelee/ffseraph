#pragma once
#include "battle_action_exec.h"
#include "battle_models.h"
#include "effect_runtime.h"
#include "field_palette.h"
namespace seraph {
struct BattleDisappearanceSource {
    std::vector<int> textures;
    int width=0,height=0;
    std::array<float,2> home{}; // Native MtxObjCtrl+28/+2c, before presentation offsets.
};
// Returns the original hide-model decision; exhausted pools skip individual strips.
bool beginBattleDisappearance(FieldEffects&,PaletteControllers&,const BattleDisappearanceSource&);
void validateBattleParticles(const FieldEffects&);
void execBattleParticles(FieldEffects&);
void execBattleEnemyDeathAction(BattleState&,unsigned,const BattleActionServices&);
inline constexpr char battleBossDeathLegacyPrefix[]="BattleScene retained ChrActionExec action 25 step 0 requires its native handler: formation ";
struct BattleBossDeathServices {
    std::function<int(unsigned)> playEffect;
    std::function<bool(int)> effectBeforeDisintegration;
    std::function<void(int)> reserveSecondarySE;
    std::function<void(unsigned,int)> setAnimation;
};
void execBattleBossDeath(BattleState&,unsigned,BattlePlayerModel&,FieldEffects&,PaletteControllers&,BattleRandom&,const BattleBossDeathServices&);
}
