#pragma once
#include "field_collision.h"
#include "field_resources.h"

namespace seraph {
inline constexpr char fieldMissingPositionActorBoundary[]="Position script target has no field actor (original NULL dereference)";
// Original 200-byte actor record. Indices are named here to keep motor, script,
// image and animation state in one persistent slot (InitChara: 64 slots).
struct FieldActor {
    enum Word { id=0,image=1,layer=2,x=3,y=4,z=5,facing=6,anime=7,
        drawBias=10,animationSpeed=11,speed=12,offsetX=13,offsetY=14,pattern=15,frequency=16,elapsed=17,flags=18,eventIndex=19,
        slot=20,pixelX=21,pixelY=22,moveDirection=23,look=24,previousLook=25,
        duration=26,alpha=27,eventOwner=28,state=29,action=30,previousAction=31,
        pose=32,commandIndex=33,commandCount=34,origin=38,animeType=39,
        animeBase=40,baseSpeed=41,baseFrequency=42,header40=43,idleAnime=44,
        hiddenAnime=45,normalSpeed=46 };
    std::array<std::int32_t,50> words{};
    std::int32_t& operator[](Word w) {return words[w];}
    std::int32_t operator[](Word w) const {return words[w];}
};
FieldActor initialFieldActor(const Bytes& constants,unsigned slot);
// Only the three commands emitted by appearance initialization/transitions.
// Animation controller execution remains an explicit service: receives final
// sequence, rate in sixteenths and whether its previous phase must be preserved.
using FieldActorAnimation=std::function<void(unsigned,int,unsigned,bool)>;
// Newly adopted unmarked jump queues preserve current speed/frequency natively;
// existing producers retain their recorded baseline-parameter replay contract.
void fieldAppearanceCommand(FieldActor&,int command,const Bytes& constants,
    const Bytes& animationTypes,const FieldActorAnimation&,bool nativeCurrentParameters=false);
struct FieldActorServices {
    std::function<void(FieldActor&,int)> command;
    std::function<int(int)> random;
};
void fieldActorAppear(FieldActor&,const FieldActorServices&);
void fieldActorHide(FieldActor&,const FieldActorServices&);

class FieldActors {
public:
    FieldActors(const Bytes& constants,FieldResources&,FieldActorServices);
    const std::array<FieldActor,64>& slots() const {return slots_;}
    FieldActor& at(std::size_t i) {return slots_.at(i);}
    const FieldActor& at(std::size_t i) const {return slots_.at(i);}
    // GetCharaCommands: fixed 32-word storage for each persistent actor slot.
    std::array<std::int32_t,32>& commands(std::size_t i) {return commands_.at(i);}
    const std::array<std::int32_t,32>& commands(std::size_t i) const {return commands_.at(i);}
    FieldPaletteScene& palette() {return resources_.palette;}
    std::optional<std::size_t> find(int eventId) const;
    // MoveScript0x21 changes only visibility bit0x400, not appearance state.
    // False means the original lookup missed; the script still advances.
    bool setVisible(int eventId,bool visible);
    // MoveScript0x24 changes only collision bit0x40; missing ID is unchanged.
    bool setCollisionEnabled(int eventId,bool enabled);
    std::optional<std::size_t> setScriptParameters(int eventId,std::uint32_t descriptor,const std::array<std::int32_t,8>& values);
    // MoveScript0x22/0x23 replace one signed pixel offset; missing ID is unchanged.
    bool setOffset(int eventId,bool vertical,std::int32_t pixels);
    void setSpeed(int eventId,unsigned packetSpeed,const Bytes& constants,std::optional<int>& playerAnimationDuration);
    // MoveScript0x20: resolved layer/x/y/direction/z-tile operands and update mask.
    // Always recenters/clamps coordinates and refreshes packed origin/direction.
    void setPosition(int eventId,unsigned updateMask,const std::array<std::int32_t,5>&,
        const FieldTileMap&);
    // FieldClass::SetCharaPosition(int*, layer, x, y, dir) (libjniproxy.so_new.c:114469), op 0x55's
    // player placement: no clamp to the loaded map (the map id may name another map), z = 0.
    void setCharaPosition(std::size_t slot,int layer,int x,int y,int dir);
    // First free slot; false/empty on original capacity exhaustion.
    std::optional<std::size_t> initialize(const FieldEvent&,int eventIndex);
    // InitInit's image invalidation only; preserves IDs, positions and action
    // state until the later InitChara. Caller first releases animation owners.
    void disposeImagesForMapInit();
    void resetForLoadMap(const Bytes& constants);
    void initializePlayer(const Bytes& constants,int layer,int x,int y,int direction);
    void setControlImage(int image,int palette,int animation);
    void setAppearanceImage(unsigned slot,int image,int palette);
    void reloadImage(const FieldEvent&);
    void restoreResumeActor(const FieldActor&,const std::array<std::int32_t,32>&,int image,int palette);
    void update(const std::vector<FieldEvent>&,const FieldBanks&);
    void update(const FieldEvent&,bool appears);
    // Snapshot keeps original slot indices; stationary destinations come from
    // the saved action origin. Moving actors require a motor-owned destination.
    std::vector<FieldCollisionActor> collision() const;
    std::vector<FieldCollisionActor> collision(const FieldTileMap&,
        const std::array<std::vector<FieldChip>,2>&) const;
private:
    std::array<FieldActor,64> slots_;
    std::array<std::array<std::int32_t,32>,64> commands_{};
    FieldResources& resources_;
    FieldActorServices services_;
    void sync(std::size_t);
};
}
