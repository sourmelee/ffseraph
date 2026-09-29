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
// Supported flat MoveCharaAction, including UpdateCharaAnimeDir and Exec order.
bool fieldActorMotor(FieldActor&,FieldActorAnimationState&,const FieldTileMap&,
    const std::array<std::vector<FieldChip>,2>&,const Bytes& animationTypes);
void fieldActorKeyboardCommand(FieldActor&,FieldActorAnimationState&,int command,
    const Bytes& constants,const Bytes& animationTypes);
}
