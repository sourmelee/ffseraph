#pragma once
#include "battle_scene.h"

namespace seraph {
struct BattleAllocationTags;
// JobsMenuSlidePad's initialized owner. Input execution is a separate service;
// constructing the field widget does not manufacture a touch or a movement.
struct FieldSceneSlidePad {
    int id=1;
    std::array<int,4> rect{0,0,640,384};
    bool active=true,visible=true,touch=true;
    std::array<std::uint8_t,3> workA2{}; // a2/a3/a4, cleared by the constructor.
    int workA8=0;
    float workB4=0,workB8=1;
};
// The eight MtxPrimitive(4,1,0xccc) owners are real CPU allocations. The
// original does not initialize buffer contents; counts alone govern reads.
struct FieldScenePrimitive {
    int kind=0,attributes=0,capacity=0;
    std::array<int,4> counts{}; // 14/18/1c/20.
    std::array<float,4> color{1,1,1,1};
    std::unique_ptr<float[]> vertices,normals,uv;
    std::unique_ptr<std::uint32_t[]> colors;
    void initialize();
};
// Only FieldSceneInit-owned UI/primitive and scalar work lives here. Actors,
// event records, field mode, map and battle-pause state remain with their
// existing owners and are deliberately not constructor parameters.
struct FieldSceneOwnership {
    static constexpr std::uint64_t mainWidgetHandle=1,slidePadHandle=2,
        system20Handle=3,system443Handle=4,secondaryWidgetHandle=5,primitivesHandle=6;
    std::unique_ptr<BattleMenuWidget> mainWidget,secondaryWidget;
    std::unique_ptr<FieldSceneSlidePad> slidePad;
    std::unique_ptr<BattleMenuButton> system20,system443; // 0x20 and decimal443.
    std::unique_ptr<std::array<FieldScenePrimitive,8>> primitives;
    // Original pointer aliases use native handles, never host addresses.
    std::uint64_t fbd8=0,fbe0=0,fbf0=0,fbe8=0,fc00=0,dbb0=0;
    std::uint32_t fc10=0,scalar60=0,fbd0=0;
    std::uint8_t fbf8=0;
    std::uint64_t scalar40=0,scalar48=0,scalar50=0,scalar58=0;
    int primitiveAllocationCategory=0;
    bool initialized=false;
    std::vector<std::string> phases;
};
struct FieldSceneInitServices {
    std::function<std::string(int)> systemMessage;
    std::function<int(const std::string&)> stringWidth;
};
// Original FieldSceneInit: UI, category8 primitives, exact scalar
// writes, allocation-category restore. Requires previously released owners.
void initFieldSceneOwnership(FieldSceneOwnership&,BattleAllocationTags&,
    const FieldSceneInitServices&);
}
