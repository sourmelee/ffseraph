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
// EneActionZanntetuDead (libjniproxy.so_new.c:100672), action 27: Odin's Zantetsuken / Iai.
void execBattleZantetsukenDeathAction(BattleState&,unsigned,const BattleActionServices&);
// Its step-0 picture: SetPaletteEvent(texture, 1, 0, 0xa0, 0x3c) on every model texture, and for a
// single-image model three horizontal strips sliding apart (alternately left / right by width / 60
// per frame) and fading out over 60 frames. Returns true when the model is hidden.
bool beginBattleZantetsukenDisappearance(FieldEffects&,PaletteControllers&,const BattleDisappearanceSource&,bool split);
inline constexpr char battleBossDeathLegacyPrefix[]="BattleScene retained ChrActionExec action 25 step 0 requires its native handler: formation ";
struct BattleBossDeathServices {
    std::function<int(unsigned)> playEffect;
    std::function<bool(int)> effectBeforeDisintegration;
    std::function<void(int)> reserveSecondarySE;
    std::function<void(unsigned,int)> setAnimation;
};
void execBattleBossDeath(BattleState&,unsigned,BattlePlayerModel&,FieldEffects&,PaletteControllers&,BattleRandom&,const BattleBossDeathServices&);
}
