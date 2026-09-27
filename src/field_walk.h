#pragma once
#include "image_assets.h"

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
    std::vector<FieldTileLayer> layers;
};
FieldTileMap fieldTileMap(const Bytes&);
struct FieldChip {std::uint32_t a=0,b=0;};
std::vector<FieldChip> fieldChipAttributes(const Bytes&,unsigned image);
int fieldChipFrame(const FieldChip&,int tile,int tick,const Bytes& constants);
// Empty actor/event fixture. These are the map portion of CheckMovePass only.
bool fieldMapPass(const FieldTileMap&,const std::array<std::vector<FieldChip>,2>&,
                  unsigned layer,int x,int y,unsigned direction);
int fieldWalkDuration(const Bytes& constants,int speed);
std::array<int,2> fieldWalkPosition(int x,int y,unsigned direction,int elapsed,int duration);

// An explicit asset-inspection fixture, independent of the story FieldRuntime.
class FieldWalkPreview {
public:
    explicit FieldWalkPreview(const std::filesystem::path& root);
    void reset();
    void tick(std::optional<unsigned> direction={});
    ImagePixels render(int width=640,int height=384) const;
    const FieldTileMap& map() const {return map_;}
    int x() const {return px_/32;}
    int y() const {return py_/32;}
    int pixelX() const {return px_;}
    int pixelY() const {return py_;}
    unsigned facing() const {return facing_;}
    unsigned sequence() const {return sequence_;}
    int elapsed() const {return elapsed_;}
    int duration() const {return duration_;}
    int clock() const {return tick_;}
    int steps() const {return steps_;}
    bool walking() const {return moving_;}
    bool blocked() const {return blocked_;}
    const ImagePixels& sheet() const {return actor_;}
private:
    FieldTileMap map_;
    Bytes constants_;
    std::array<std::vector<FieldChip>,2> attributes_;
    std::array<ImagePixels,2> chips_;
    ImagePixels actor_;
    BattleAnimation animation_;
    std::array<unsigned,4> idle_{},walk_{};
    unsigned facing_=0,sequence_=0;
    int px_=0,py_=0,fromX_=0,fromY_=0,elapsed_=0,duration_=0,tick_=0,steps_=0;
    int animationTime16_=0,animationRate16_=16;
    bool moving_=false,blocked_=false;
    void select(bool walk);
};
}
