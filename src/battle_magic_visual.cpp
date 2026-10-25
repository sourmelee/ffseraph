#include "battle_magic_visual.h"
#include <algorithm>

namespace seraph {
void setBattleMagicTargetPalette(BattleState& battle,unsigned slot,unsigned color,int delay,
    const std::array<BattlePlayerModel,13>& models,const FieldEffects& effects,PaletteControllers& palettes){
    constexpr std::array<std::uint32_t,27> colors{
#include "battle_script_colors.inc"
    };
    if(slot>=13||color>=colors.size())throw Unsupported("Target spell palette selector exceeds its original owner");
    auto actor=battle.actor(slot);const auto& model=models[slot];
    // Native empty image lists do not call either palette function or set62a.
    if(model.textures.empty())return;
    const auto handle=actor.u64(0x648);
    if(!handle||handle>effects.objects.size()||
       std::find(effects.objectPool.used.begin(),effects.objectPool.used.end(),int(handle-1))==effects.objectPool.used.end())
        throw Unsupported("Target spell palette requires its live actor object owner");
    for(int texture:model.textures)if(texture<0||texture>=512)
        throw Unsupported("Target spell palette requires its bound texture owner");
    for(int texture:model.textures){palettes.setMagicTargetRotate(texture,colors[color],delay);actor.put8(0x62a,1);}
}
}
