#pragma once
#include "field_actors.h"

namespace seraph {
// Scalar MtxAnmCtrl state used by field actors. Parsed animation/texture ownership
// lives with the caller; phase is original float32, not a global preview clock.
struct FieldActorAnimationState {
    int sequence=0;
    float phase=0,rate=1;
    bool enabled=true;
    void select(int sequence,unsigned rate16,bool preservePhase=false);
    void advance();
    int tick() const;
};
FieldCell fieldActorDestination(const FieldActor&,const FieldTileMap&,
    const std::array<std::vector<FieldChip>,2>&);
FieldCell fieldWalkDestination(const FieldTileMap&,const std::array<std::vector<FieldChip>,2>&,FieldCell,unsigned direction);
// MoveCharaAction, including terrain layer selection before animation updates.
bool fieldActorMotor(FieldActor&,FieldActorAnimationState&,const FieldTileMap&,
    const std::array<std::vector<FieldChip>,2>&,const Bytes& animationTypes,bool safeShortWalk=false);
// Original GameClass::GetParabolaY signed32 arithmetic, not a synthetic table.
int fieldParabola(int amplitude,int tick,int duration);
struct FieldJumpDestination {
    FieldCell cell;
    int altitudeDelta=0; // 32-pixel cells, independent of the terrain layer.
    int turn=8; // GetAfterPositionOfJump's turn total, 0..16; the jump stores (turn & 15) - 8.
};
// Rows of the original command table (CommandToAction finds them).
bool fieldJumpCommandRow(int command);
// GetAfterPositionOfJump: walk, turn and altitude lookahead through 0x31/0x33 or queue end. `player`
// is the controlled actor's cell for toward / away rows; random turns stay explicit.
FieldJumpDestination fieldJumpDestination(const FieldActor&,const std::array<std::int32_t,32>&,int cursor,
    const FieldTileMap&,const std::array<std::vector<FieldChip>,2>&,const Bytes& constants,
    const std::optional<FieldCell>& player=std::nullopt);
void fieldActorJumpCommand(FieldActor&,FieldActorAnimationState&,int command,FieldJumpDestination destination,
    const Bytes&,const Bytes& animationTypes);
// Queue commands 0x0c / 0x0d: rise / descend one cell of height (actions 7 / 8).
void fieldActorFlyCommand(FieldActor&,FieldActorAnimationState&,int command,const Bytes& constants,const Bytes& animationTypes);
void fieldActorKeyboardCommand(FieldActor&,FieldActorAnimationState&,int command,
    const Bytes& constants,const Bytes& animationTypes);
}
