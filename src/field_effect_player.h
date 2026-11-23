#pragma once
#include "effect_runtime.h"
#include "field_palette.h"
namespace seraph {
const std::array<std::array<float,2>,16>& fieldVignetteRim();
void drawFieldVignette(ImagePixels&,int originX,int originY,std::uint32_t centre,std::uint32_t rim);
void drawEffectCircleFan(ImagePixels&,const std::array<double,6>& transform,double radius,int vertices,
    std::uint32_t centre,std::uint32_t rim,int blend); // Original FillCircle argument order, also used by battle effects.
void drawAffineEffectSprite(ImagePixels&,const ImagePixels&,const std::array<double,6>& transform,
    const std::array<int,4>& crop,int flip,std::uint32_t layerColor,std::uint32_t partColor,int blend,
    const PaletteColor* texturePalette=nullptr); // The texture's palette slot colour; neutral when absent.
// Scene asset bindings for screen effects and actor-attached effects.
class FieldEffectPlayer {
public:
    explicit FieldEffectPlayer(const std::filesystem::path&,int language);
    std::shared_ptr<FieldEffects> runtime;
    void draw(ImagePixels& opaqueCanvas,int originX=0,int originY=0) const;
    void drawEffect(int controller,ImagePixels& opaqueCanvas,int originX,int originY) const;
    int playEncounter(int bank,int entry);
    // Preserve running effect clocks and game state while refreshing PNG pixels.
    void refreshPresentationImages(const std::filesystem::path& androidRoot);
    void releaseSceneResources(); // Completed field effects' prepared image owners.
    const PaletteControllers* palettes=nullptr; // Texture palette colours of the slots EffectPlay referenced.
private:
    std::shared_ptr<std::vector<std::shared_ptr<PreparedFieldEffect>>> prepared_;
    std::function<void(const FieldEffectCommand&)> prepare_;
};
}
