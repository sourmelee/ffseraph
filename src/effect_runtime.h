#pragma once
#include "effect_keyframe.h"
#include "particle_runtime.h"
#include <memory>

namespace seraph {
class FieldActors;
struct FieldTileMap;
struct FieldScrollLayer;
inline constexpr char fieldAttachedEffectLegacyBoundary[]="Character-attached effects require field actor binding";
inline constexpr char fieldAttachedAnimationLegacyBoundary[]="Attached effect needs a field drawing primitive or image owner";
struct EffectFieldScene {
    const FieldActors& actors;
    const FieldTileMap& map;
    const std::vector<FieldScrollLayer>& scroll;
    const std::array<int,16>& shake;
};
struct EffectPool {
    std::vector<int> free,used;
    explicit EffectPool(int count=0);
    int allocate();
    void release(int);
};
struct EffectRecord {
    int state=0,index=0;std::uint32_t flags=0;
    int sourceCharacter=-1,targetCharacter=-1,sourceActor=-1,targetActor=-1,observe=0;
    std::array<int,4> position{};
    int controller=-1;
};
struct EffectController {
    int index=0,autoRelease=1,active=1,playing=1,duration=0,base=-1,target=-1,variant=-1,drawOrder=0;
    float elapsed=0,speed=1;
    bool externallyDriven=false,notCheckPlaying=false,releaseProtected=false;
    std::vector<int> boundObjects,animations,nested;
    std::array<float,2> baseStart{},targetStart{};
    std::shared_ptr<const EffectData> data;
    std::vector<EffectKeyState> keys;
};
struct EffectRuntimeView {
    std::array<float,2> screen{640,384},camera{320,192},zoom{1,1};
    std::array<int,2> origin{},wrap{},map{};int layers=0;
};
// Scene-owned effect pools and borrowed battle-actor slots. Defaults are original
// capacities. Test adapters may supply smaller pools to verify exhaustion order.
class FieldEffects {
public:
    using Definition=std::function<std::shared_ptr<const EffectData>(int,int)>;
    using Images=std::function<std::vector<std::array<int,2>>(int,int)>;
    FieldEffects(Definition,Images,int objects=32,int effects=256,int animations=1024);
    EffectRuntimeView view;
    std::optional<EffectFieldScene> field;
    bool retainLegacyAttachmentBoundary=false;
    bool retainLegacyAttachedAnimationBoundary=false;
    std::string legacyBindingBoundary;
    int language=0;
    const std::array<float,721>* sine=nullptr;
    std::function<void(const FieldEffectCommand&,bool retainLegacyAnimation)> validateCommand;
    std::array<EffectRecord,13> records;
    std::array<int,13> present{},actorObject;
    EffectPool objectPool,controllerPool,animationPool;
    EffectPool particlePool{512};
    std::vector<BattleParticle> particles{512};
    unsigned particlesCreated=0,particlesExecuted=0,particlesReleased=0;
    std::vector<EffectObjectView> objects;
    std::vector<EffectController> controllers;
    std::vector<int> active;
    std::vector<EffectImageKey> textureReferences;
    std::optional<int> start(const FieldEffectCommand&);
    int playPrepared(std::shared_ptr<const EffectData>,int base,int target,int variant,int draw,const Images&);
    int playControlled(int bank,int entry); // EffectPlay without synthetic field actors.
    void executeControlled(int controller,const std::function<void(std::size_t,const EffectKeyState&,EffectView&)>& apply={});
    void releaseControlled(int controller);
    void remove(int record);
    void resetForFieldInit(); // ReleaseEffectWork / InitBtlAct / InitEffectWork(127).
    void initBattleManagers(); // InitEffectWork: same pools, not field record/actor reset.
    // ReleaseEffectWork: particle/effect/object physical slot order. Object
    // payloads held outside this pool are finalized by their actual owner.
    void releaseBattleManagers(const std::function<void(int)>& finalizeObject={});
    std::optional<int> observe(int id) const;
    // Caller appends returned scan triggers to the shared bounded field queue.
    void advance(const std::function<void(int,int)>& trigger);
    int state(int record) const;
private:
    Definition definition_;Images images_;
    int play(int bank,int entry,int base,int target,int variant,int draw,unsigned depth=0,std::shared_ptr<const EffectData> prepared={},Images preparedImages={});
    void finalize(int controller);
    int toScreen(int value,unsigned axis) const;
    int toFieldScreen(int layer,int value,unsigned axis) const;
};
}
