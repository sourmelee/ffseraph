#pragma once
#include "battle_models.h"
#include <map>
#include <optional>
namespace seraph {
struct BattleEffectEnvironment {
    int mode=0;
    std::array<float,4> multiply{1,1,1,1},add{0,0,0,1};
};
struct BattleEffectTextureColor {
    int blend=0x2100;
    std::array<float,4> environment{},primary{};
};
BattleEffectTextureColor battleEffectTextureColor(const PaletteColor&,std::uint32_t,const BattleEffectEnvironment&);
std::array<unsigned,2> battleEffectBlendFactors(int mode);
std::array<double,4> battleBoostEffectOrientation(int flip);
struct BattleEffectBinding {
    // Original custom-image rectangles: digits and the localized Miss label.
    struct NumberRect {int x=0,y=0;float offset=0;bool visible=false;int width=15,height=15;};
    int bank=0,entry=0,flip=0;
    std::vector<std::shared_ptr<const BattleAnimation>> animations;
    std::vector<std::vector<int>> textures;
    std::vector<int> ownedReferences;
    std::vector<NumberRect> numberRects;
    // MtxEfcCtrl byte 0x19: MtxEfcManager::Exec runs the controller. SetBtlBgEffect clears it;
    // BattleMain then runs background effects 0 and 1 itself (libjniproxy.so_new.c:64690).
    bool managerExec=true;
};
// Stops before 0.1.310 when a battle ended with effects still bound (Shango's duel, 0.1.307).
inline constexpr char battleEffectTeardownLegacyBoundary[]="BattleSceneEnd requires remaining effect texture-binding finalization";
// Effect-owned controllers share the real scene pools. Actor objects are borrowed.
// This adapter supplies original animation/image bindings and bound-object writes
// around the already verified EFD evaluator, without running a field event pass.
class BattleEffects {
public:
    std::map<int,BattleEffectBinding> bindings;
    unsigned played=0,executed=0,released=0;
    std::vector<std::array<int,3>> history; // bank, entry, actual controller index
    // Save states that stopped at "Battle effect requires additional layer ownership" keep that stop.
    bool retainLegacyLayerBoundary=false;
    // true: base / target anchors read the actor object's MovePos destination (placement.home), as
    // the original does. The story runtime clears it only while an older journal replays.
    bool homeAnchors=true;
    bool anchorsDiffered=false; // Set when !homeAnchors and an actor object stood off its destination.
    int play(const std::filesystem::path&,FieldEffects&,FieldResources&,BattleState&,
        const BattlePersistentState&,std::array<BattlePlayerModel,13>&,
        int bank,int entry,int baseSlot,int targetSlot,int variant,int priority,int weapon);
    void attackMotion(const std::filesystem::path&,FieldEffects&,FieldResources&,BattleState&,
        const BattlePersistentState&,std::array<BattlePlayerModel,13>&,unsigned);
    void attackEffect(const std::filesystem::path&,FieldEffects&,FieldResources&,BattleState&,
        const BattlePersistentState&,std::array<BattlePlayerModel,13>&,unsigned,bool);
    int damageNumber(const std::filesystem::path&,FieldEffects&,FieldResources&,BattleState&,
        const BattlePersistentState&,std::array<BattlePlayerModel,13>&,unsigned,bool);
    int miss(const std::filesystem::path&,FieldEffects&,FieldResources&,BattleState&,
        const BattlePersistentState&,std::array<BattlePlayerModel,13>&,unsigned,int language);
    // PlayStanEfc: PlayMissEfc with effect 0/2 and the texture2 word cell x=80, width=72.
    int stun(const std::filesystem::path&,FieldEffects&,FieldResources&,BattleState&,
        const BattlePersistentState&,std::array<BattlePlayerModel,13>&,unsigned,int language);
    void checkAnimations(const FieldEffects&) const;
    void release(int controller,FieldEffects&,FieldResources&);
    // BattleClass::ReleaseEffectWork finalizes every in-use controller (libjniproxy.so_new.c:63410);
    // MtxEfcCtrl::Finalize (40029) returns each owned texture reference (FreeReferenceWork) and
    // finalizes a nested child only while it is still in use. The pools are reset afterwards.
    void releaseRemainingBindings(const FieldEffects&,FieldResources&);
    void exec(FieldEffects&,FieldResources&,BattleState&,std::array<BattlePlayerModel,13>&,
        const std::function<void(int)>& reserveSound);
    // BattleMain's direct MtxEfcCtrl::Exec of a background effect: no event control (sound /
    // flash) and no release, which only the manager does.
    void execDirect(int controller,FieldEffects&,BattleState&,std::array<BattlePlayerModel,13>&);
    // mirrored: the back-attack scene matrix of BattleDraw, Flip(1) then Translate(-490), x -> 490-x.
    void draw(int controller,ImagePixels&,const FieldEffects&,const FieldResources&,bool mirrored=false) const;
private:
    void releaseBindings(int controller,const FieldEffects&,FieldResources&);
    void evaluate(int controller,FieldEffects&,BattleState&,std::array<BattlePlayerModel,13>&,
        std::optional<int>* sound,std::optional<std::array<float,4>>* flash);
};
}
