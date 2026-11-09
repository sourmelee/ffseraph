#pragma once
#include "field_walk.h"
#include "field_runtime.h"

namespace seraph {
struct FieldCell {int layer=0,x=0,y=0;};
struct FieldCollisionActor {
    int eventId=-1;
    std::uint32_t flags=0;
    FieldCell cell;
    // Decoded GetAfterPosition result. Never guess a moving actor's destination.
    std::optional<FieldCell> after;
    unsigned facing=0;
    int action=0,elapsed=0,duration=0;
    unsigned lookDirection=0,previousLookDirection=0;
};
struct FieldContactEvent {int id=0;unsigned type=0,flags=0;};
using FieldEventAt=std::function<std::optional<FieldContactEvent>(FieldCell)>;
enum class FieldPass {open=0,terrain=1,actor=2};
std::array<int,2> fieldWalkOffset(unsigned direction);
FieldCell fieldAdjacentCell(const FieldTileMap&,FieldCell,unsigned direction);
unsigned fieldDirectionToward(FieldCell from,FieldCell target);
std::optional<std::size_t> fieldActorAt(const std::vector<FieldCollisionActor>&,FieldCell);
FieldPass fieldMovePass(const FieldTileMap&,const std::array<std::vector<FieldChip>,2>&,
    const std::vector<FieldCollisionActor>&,std::size_t mover,std::size_t player,unsigned direction,const FieldEventAt&);
FieldPass fieldDestinationMovePass(const FieldTileMap&,const std::array<std::vector<FieldChip>,2>&,
    const std::vector<FieldCollisionActor>&,std::size_t mover,std::size_t player,FieldCell destination,const FieldEventAt&);
FieldPass fieldDiagonalMovePass(const FieldTileMap&,const std::array<std::vector<FieldChip>,2>&,
    const std::vector<FieldCollisionActor>&,std::size_t mover,std::size_t player,FieldCell destination,const FieldEventAt&);
std::optional<FieldTrigger> fieldActiveHit(const FieldTileMap&,const std::array<std::vector<FieldChip>,2>&,
    const std::vector<FieldCollisionActor>&,std::size_t mover,std::size_t player,const FieldEventAt&);
std::optional<FieldTrigger> fieldPassiveHit(const FieldTileMap&,const std::array<std::vector<FieldChip>,2>&,
    const std::vector<FieldCollisionActor>&,std::size_t mover,std::size_t player,unsigned direction,const FieldEventAt&);
bool fieldSelectedEvent(const FieldTileMap&,const std::array<std::vector<FieldChip>,2>&,
    const std::vector<FieldCollisionActor>&,std::size_t mover,unsigned direction,const FieldEventAt&);
struct FieldLookChange {std::size_t actor;unsigned direction,previous;};
struct FieldEventSelection {std::optional<FieldTrigger> trigger;std::optional<FieldLookChange> look;};
// SelectedEvent differs from IsSelectedEvent: non-character events also emit0x1e.
// Direction is the caller's move direction (+5c), not necessarily physical facing.
FieldEventSelection fieldSelectEvent(const FieldTileMap&,const std::array<std::vector<FieldChip>,2>&,
    const std::vector<FieldCollisionActor>&,std::size_t mover,unsigned moveDirection,const FieldEventAt&);
// Original local-event order; caller supplies actual appearance-condition results.
std::optional<FieldContactEvent> fieldAppearingEventAt(const std::vector<FieldEvent>&,
    const std::vector<FieldCollisionActor>&,FieldCell,const std::function<bool(const FieldEvent&)>& appears);
}
