#pragma once
#include "battle_appearance.h"

namespace seraph {
void setBattleScriptScreenFade(BattleState&,unsigned layer,unsigned color,unsigned from,unsigned to,unsigned frames,bool continuous);
void clearBattleScriptScreenFade(BattleState&,unsigned layer);
void setBattleScriptBackgroundFade(BattleState&,PaletteControllers&,int color,unsigned strength,unsigned frames,bool reverse);
void setBattleScriptActorOrder(const BattleState&,int selected,unsigned order,unsigned partySlots,
    std::array<BattlePlayerModel,13>&,const FieldEffects&);
void setBattleScriptPaletteEffect(BattleState&,int selected,unsigned who,unsigned kind,unsigned color,
    const std::array<BattlePlayerModel,13>&,const FieldEffects&,PaletteControllers&);
void setBattleScriptAnimation(BattleState&,unsigned slot,unsigned sequence,bool reverse,
    BattlePlayerModel&,FieldEffects&,PaletteControllers&);
void setBattleScriptPlayerModel(BattleState&,BattlePersistentState&,int selected,unsigned image,unsigned palette,unsigned animation,
    const std::function<void(unsigned)>& setModel,const std::function<void(unsigned)>& waitAnimation);
void setBattleScriptPaletteFade(const BattleState&,int selected,unsigned mode,unsigned color,unsigned strength,unsigned duration,bool reverse,
    unsigned partySlots,const std::array<BattlePlayerModel,13>&,const FieldEffects&,PaletteControllers&);
// SHOW / HIDE and BSC_SetEventStartParam. Selector: 0 the selected actor, 1 the party,
// 2 slots 5..12, 3 the current targets, other all thirteen; absent actors are skipped.
void setBattleScriptActorsShown(BattleState&,int selected,unsigned selector,bool shown,std::array<BattlePlayerModel,13>&);
struct BattleScriptEventStartServices {
    std::function<void(unsigned)> waitAnimation,setPlayerModel,setStatusPalette;
};
void setBattleScriptEventStart(BattleState&,int selected,unsigned selector,bool on,bool revive,const BattleScriptEventStartServices&);
void setBattleScriptPaletteNormal(BattleState&,int selected,unsigned mode,unsigned partySlots,
    std::array<BattlePlayerModel,13>&,const FieldEffects&,PaletteControllers&);
void dispatchBattleScriptEffect(BattleState&,const BattlePersistentState&,int base,int target,unsigned mode,bool hitOnly,
    unsigned kind,int entry,unsigned variant,unsigned priority,
    const std::function<bool(unsigned,int,int,int,unsigned,unsigned,int,bool)>& play);
}
