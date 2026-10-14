#pragma once
#include "effect_runtime.h"
namespace seraph {
// Opening's proven effect slice. Generic lifecycle/evaluation live separately;
// this binding refuses other resources until their render services are connected.
class FieldEffectPlayer {
public:
    explicit FieldEffectPlayer(const std::filesystem::path&,int language);
    std::shared_ptr<FieldEffects> runtime;
    void draw(ImagePixels& opaqueCanvas) const;
    int playEncounter(int bank,int entry);
    void releaseSceneResources(); // Completed field effects' prepared image owners.
private:
    std::shared_ptr<std::vector<std::shared_ptr<PreparedFieldEffect>>> prepared_;
    std::function<void(const FieldEffectCommand&)> prepare_;
};
}
