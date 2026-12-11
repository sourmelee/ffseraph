#pragma once
#include "image_assets.h"

namespace seraph {
struct FieldEffectCommand {
    int bank=0,entry=0,observe=0,drawOrder=0,variant=0;
    int sourceMode=0,sourceX=0,sourceY=0,targetMode=0,targetX=0,targetY=0;
    std::uint32_t flags=0;
};
// Decode only: actor lookup and map/screen coordinate conversion belong to playback.
FieldEffectCommand fieldEffectCommand(const Bytes&);
int localizedFieldEffect(int bank,int entry,int language);
int effectVariantIndex(int requested,std::size_t count);
bool fieldScreenLogoReveal(int bank,int entry);
bool fieldScreenLogoAnimation(int bank,int entry);
std::string fieldEffectBindingBoundary(const FieldEffectCommand&);
bool fieldScreenLogoLegacyBoundary(const std::string&);
bool fieldCoordinateAnimationLegacyBoundary(const std::string&);
// Bank-7 entries of SetEffect's localisation table (DAT_00419024): the chapter title cards, each an
// event layer and one efcimg bank-3 image layer, like the opening's 7/8.
bool fieldTitleCardEffect(int bank,int entry);
bool fieldTitleCardLegacyBoundary(const std::string&);
// Archived stops at a non-bank-7 screen effect, owned from 0.1.248.
bool fieldScreenRectLegacyBoundary(const std::string&);
struct EffectKey {int frame=0,interpolate=0,value=0;};
struct EffectTrack {
    int kind=0;
    std::vector<EffectKey> keys;
    std::vector<AnimationLoop> loops;
};
struct EffectLayer {
    int category=0,type=0,bank=0,entry=0,parent=0,reserved=0;
    std::vector<EffectTrack> tracks;
};
struct EffectData {
    std::size_t sourceOffset=0;
    Bytes record; // Contiguous storage: original value interpolation can cross section boundaries.
    int duration=0;
    std::array<Bytes,24> sections;
    std::vector<EffectLayer> layers;
    std::vector<std::int32_t> variants;
};
EffectData effectData(const Bytes&,unsigned bank,unsigned entry);
// Screen-space effect whose drawn layers are all solid type-5 rectangles (no image resources).
bool fieldScreenRectEffect(const EffectData&);
int effectTrackFrame(const EffectTrack&,int frame);
std::optional<std::size_t> effectTrackKey(const EffectTrack&,int frame);
// Field GetEffectState's original comparison is intentionally preserved. Inputs
// represent the two actors' first matching live effect, not a fabricated lifetime.
struct EffectActorClock {int duration;float elapsed;};
int fieldEffectState(std::optional<EffectActorClock> source,std::optional<EffectActorClock> target);

struct EffectImageKey {
    static constexpr int characterBank=-1;
    int bank,entry,variant;
};
struct PreparedEffectImage {EffectImageKey key;FieldImage asset;};
struct PreparedEffectAnimation {
    int bank,entry;
    BattleAnimation data;
    std::vector<std::optional<std::size_t>> images;
};
struct EffectLayerBinding {std::optional<std::size_t> image,animation;};
struct PreparedFieldEffect {
    FieldEffectCommand command;
    int resolvedEntry;
    EffectData data;
    std::vector<EffectLayerBinding> bindings;
    std::vector<PreparedEffectImage> images;
    std::vector<PreparedEffectAnimation> animations;
};
using EffectImageLoader=std::function<FieldImage(const EffectImageKey&)>;
// Asset preparation only. Does not allocate original actors/controllers, advance
// the field PC, emit completion or approximate nested/actor-dependent bindings.
PreparedFieldEffect prepareFieldEffect(const FieldEffectCommand&,int language,
    const Bytes& effects,const Bytes& animations,const EffectImageLoader&);
// A loose PNG for the same key can supply an atlas whose crop origins fit the
// retained animation when a legacy DAT beside it uses a different layout.
FieldImage loadEffectImage(const std::filesystem::path&,const EffectImageKey&,std::array<unsigned,2> minimumCanvas={});
}
