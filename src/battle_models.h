#pragma once
#include "battle_init.h"
#include "field_resources.h"
#include "field_motor.h"

namespace seraph {
struct BattlePlayerAppearance {
    int image=0,palette=0,animation=0;
    std::uint32_t packed() const;
};
BattlePlayerAppearance battlePlayerAppearance(const MemberStatusImage&,const BattleMemberTables&,
    std::uint32_t status,bool forceStone=true,bool useJob=true);
// Embedded native MtxAnm controller and object presentation ownership.
// Object release ownership and model draw visibility are separate original bytes.
struct BattlePlayerModel {
    // MtxObjCtrl home/current positions and movement work. The shared scene
    // object's x/y mirror current; no manager Exec occurs during appearance.
    struct Placement {
        std::array<float,3> home{},current{},from{},to{},offset{};
        std::uint32_t flip=0;
        bool reverse=false,invisible=false,moving=false;
        int elapsed=0,duration=0,interpolation=-1;
    } placement;
    struct Presentation {
        std::array<float,3> position{};
        std::uint32_t flip=0;
        std::uint32_t color=0xffffffffU;
        float rotation=0;std::array<float,3> scale{1,1,1};
        bool valid=false;
    } presentation;
    struct Disintegration {
        float top=0,height=0,offsetX=0;
    };
    std::optional<Disintegration> disintegration;
    std::shared_ptr<const BattleAnimation> data;
    std::vector<int> textures;
    FieldActorAnimationState clock;
    float rotation=0;std::array<float,3> scale{1,1,1};
    std::uint32_t baseColor=0xffffffffU; // MtxObjCtrl+44; cached draw color is separate.
    float statusOffsetY=0; // Embedded AnmCtrl+58 (object+c8), separate from object shake.
    std::uint32_t displayFlags=0; // MtxObjCtrl+174 status-display flags.
    bool mode18=false,visible=true,singleImage=true,sharedSizes=false;
    std::array<float,2> box{32,48};
    int objectPriority=0,animationPriority=0;
    std::vector<std::string> calls;
};
using BattleAnimationLoader=std::function<std::shared_ptr<const BattleAnimation>(unsigned)>;
// Release only the embedded animation payload. Its scene object, placement,
// box, mode18 and unrelated actor words have separate lifetimes.
void releaseBattleModelAnimation(BattlePlayerModel&);
void setBattlePlayerModel(BattlePlayerModel&,BattleImageView,const MemberStatusImage&,
    const BattleMemberTables&,unsigned partySlots,FieldEffects&,FieldResources&,const BattleAnimationLoader&);
// Neutral, Stone, basic ailments, Sleep/Paralysis and owned timed palettes. Other
// original status effects retain their explicit presentation boundaries.
inline constexpr char battleStaticEnemyStatusLegacyPrefix[]=
    "BattleScene retained SetStatusPal requires static enemy status fade: formation ";
void setBattleStatusPalette(BattlePlayerModel&,BattleImageView,PaletteControllers&,bool* legacyCurseStop=nullptr);
void finishBattlePlayer(BattlePlayerModel&,BattlePlayerObject&,BattleState&,BattlePersistentState&);
}
