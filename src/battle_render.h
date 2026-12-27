#pragma once
#include "field_story.h"

namespace seraph {
struct BattleDrawCommand {
    int texture=-1,actor=-1,priority=0,flip=0;
    std::array<int,4> source{};
    std::array<float,4> destination{};
    std::uint32_t color=0xffffffffU;
    std::optional<std::array<float,4>> sourceUV; // Native particle strips can have fractional source edges.
    std::optional<std::array<float,6>> transform; // Local rectangle to canvas: a,b,c,d,x,y.
    bool clampSource=false; // Native static boss fragments may straddle the texture edge.
};
std::array<float,6> battleActorTransform(float degrees,unsigned facing,std::array<float,2> anchor);
std::array<float,6> battleActorTransform(float degrees,unsigned facing,std::array<float,2> anchor,
    std::array<float,3> scale);
// DrawBtlBg geometry/color only. Does not run its screen/effect producers.
BattleDrawCommand battleBackgroundDraw(int width,int height,int phase,int timer,
    std::array<int,2> shake={});
// Flat desktop raster seam: pixel-center nearest sampling, clipping and alpha.
// Android filtering/GL pixel parity is deliberately not asserted.
void drawBattleRectangle(ImagePixels&,const ImagePixels&,const BattleDrawCommand&,const PaletteColor& = {});
std::optional<BattleDrawCommand> battleParticleDraw(const ParticleImage&,bool clampSource=false);
std::vector<BattleDrawCommand> battleModelDraw(const BattlePlayerModel&,
    std::array<float,2> anchor,std::uint32_t facing=0);
struct BattleRenderAssets {
    int background=-1,palette=-1;
    FieldImage image;
};
BattleRenderAssets prepareBattleRenderAssets(const std::filesystem::path&,const BattleState&);
BattleRenderAssets prepareBattleRenderAssets(const FieldStoryRuntime&); // Snapshot the installed native background; no file reload.
enum class BattleRenderMode { sceneVisibility,setupInspection,startupInspection };
struct BattleRenderImage {
    ImagePixels pixels;
    std::vector<unsigned> actors;
    std::vector<BattleDrawCommand> commands;
};
// Reads the actual pending encounter and its native owners. setupInspection
// projects a stationary layout without executing appearance or changing actors.
BattleRenderImage renderBattleStory(const FieldStoryRuntime&,const BattleRenderAssets&,
    BattleRenderMode mode=BattleRenderMode::sceneVisibility);
// Live scenes borrow the current native texture only after the white entry frame.
BattleRenderImage renderBattleStory(const FieldStoryRuntime&,BattleRenderMode);
// Reuse a previous frame's storage. No input pixel survives the new frame.
BattleRenderImage renderBattleStory(const FieldStoryRuntime&,BattleRenderMode,BattleRenderImage previous);
}
