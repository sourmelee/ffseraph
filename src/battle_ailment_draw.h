#pragma once
#include "battle_render.h"
namespace seraph {
struct BattleAilmentAnimation {
    int sequence=0,tick=0;
    std::array<float,3> position{};
    unsigned flip=0;
    std::uint32_t color=0xffffffffU;
};
// Read-only StatusDispDraw / DrawBtlStatusAnime projection for Blind, Silence,
// Poison, Venom, Sleep and Paralysis. Uses borrowed sysanm entry3, never runtime texture owners.
std::optional<BattleAilmentAnimation> battleBasicAilmentDraw(const BattleState&,unsigned slot,
    bool visible,std::array<float,2> position,std::array<float,2> offset,unsigned flip);
std::vector<BattleDrawCommand> battleBasicAilmentSprites(const BattleAilmentAnimation&,
    std::shared_ptr<const BattleAnimation>,bool mirrored=false);
void drawBattleBasicAilmentSprite(ImagePixels&,const ImagePixels&,const BattleDrawCommand&);
}
