#pragma once
#include "image_assets.h"
#include "field_camera.h"
#include "field_control.h"
#include <memory>

namespace seraph {
struct FieldTileLayer {
    bool enabled=false,wrapX=false,wrapY=false;
    unsigned scrollX=0,scrollY=0;
    std::vector<std::uint16_t> tiles;
    std::vector<std::uint8_t> attributes, effects;
};
struct FieldTileMap {
    FieldMapStart start{};
    FieldMapImages images{};
    std::uint32_t color=0;
    unsigned overhead=0;
    int outsideTile=0;
    bool clampCamera=false;
    // LoadMapInfo initializes the raw flag word independently of serialized
    // mirrors. Map flag selectors update only the selected live owners.
    std::uint32_t scriptFlags=0;
    bool optionDc30=false;
    bool optionDc31=false;
    bool optionDc33=false;
    bool optionDc34=false;
    std::vector<FieldTileLayer> layers;
    bool scriptRectChanged=false;
    bool scriptOverheadChanged=false;
    bool scriptCameraClampChanged=false;
    bool scriptReferenceFlagsChanged=false;
    bool retainLegacyWrapBoundary=false;
    bool retainLegacyLayerBoundary=false;
};
inline constexpr const char* fieldWrapLegacyBoundary="Actor motor wrap/attribute planes not implemented";
inline constexpr const char* fieldLayerLegacyBoundary="Actor motor layer transition not implemented";
FieldTileMap fieldTileMap(const Bytes&);
void fieldFillMapRect(FieldTileMap&,unsigned width,unsigned height,int selector,int x,int y,int value);
struct FieldChip {std::uint32_t a=0,b=0;};
// GetReferenceMapPosition's chip/floor leaves. Event lookup retains its live owner.
std::int32_t fieldMapPositionReference(const FieldTileMap&,const std::array<std::vector<FieldChip>,2>&,int type,std::uint32_t packed);
struct FieldCellCollision {std::uint32_t directions=0,effects=1;};
bool fieldDirectionalPass(FieldCellCollision from,FieldCellCollision to,unsigned direction);
FieldCellCollision fieldCellCollision(const FieldTileMap&,const std::array<std::vector<FieldChip>,2>&,
                                      unsigned layer,int x,int y);
std::vector<FieldChip> fieldChipAttributes(const Bytes&,unsigned image);
int fieldChipFrame(const FieldChip&,int tile,int tick,const Bytes& constants);
// Empty actor/event fixture. These are the map portion of CheckMovePass only.
bool fieldMapPass(const FieldTileMap&,const std::array<std::vector<FieldChip>,2>&,
                  unsigned layer,int x,int y,unsigned direction);
std::array<int,2> fieldWalkPosition(int x,int y,unsigned direction,int elapsed,int duration);

// An explicit asset-inspection fixture, independent of the story FieldRuntime.
struct FieldWalkLocation {
    unsigned group=0;
    int map=501;
    std::optional<unsigned> pack;
    std::optional<std::array<int,2>> spawn;
    bool explore=false;
    std::optional<std::filesystem::path> tilesetOverlay;
};
class FieldWalkPreview {
public:
    explicit FieldWalkPreview(const std::filesystem::path& root,bool npcFixture=false,
                              const FieldWalkLocation& location={});
    ~FieldWalkPreview();
    void reset();
    void tick(std::optional<unsigned> direction={});
    void tickKeys(std::uint32_t originalKeys);
    void interact();
    void toggleNpc();
    bool hasNpc() const {return bool(npc_);}
    bool npcVisible() const;
    int talkEvent() const;
    ImagePixels render(int width=640,int height=384) const;
    std::array<int,2> camera(unsigned layer=0,int width=640,int height=384) const;
    const FieldTileMap& map() const {return map_;}
    int x() const {return px_/32;}
    int y() const {return py_/32;}
    int pixelX() const {return px_;}
    int pixelY() const {return py_;}
    unsigned facing() const {return controlActor_.facing;}
    unsigned sequence() const {return sequence_;}
    int elapsed() const {return controlActor_.elapsed;}
    int duration() const {return duration_;}
    int clock() const {return tick_;}
    int steps() const {return steps_;}
    bool walking() const {return controlActor_.action==2 && controlActor_.elapsed<controlActor_.duration;}
    bool blocked() const {return blocked_;}
    bool moveEnded() const {return controlState_.moveEnded;}
    int selectionDraws() const {return selectionDraws_;}
    int interactionChecks() const {return interactionChecks_;}
    const ImagePixels& sheet() const {return actor_;}
private:
    FieldTileMap map_;
    Bytes constants_;
    std::array<std::vector<FieldChip>,2> attributes_;
    std::array<ImagePixels,2> chips_;
    ImagePixels actor_;
    BattleAnimation animation_;
    std::array<unsigned,4> idle_{},walk_{};
    unsigned sequence_=0;
    int px_=0,py_=0,fromX_=0,fromY_=0,duration_=0,tick_=0,steps_=0;
    int animationTime16_=0,animationRate16_=16;
    int selectionDraws_=0,interactionChecks_=0;
    FieldControlActor controlActor_;
    FieldControlState controlState_;
    bool blocked_=false;
    bool explore_=false;
    struct NpcState;
    std::unique_ptr<NpcState> npc_;
    void select(bool walk);
};
}
