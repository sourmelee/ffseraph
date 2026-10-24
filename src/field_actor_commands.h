#pragma once
#include "field_motor.h"

namespace seraph {
// Borrows the actor's existing controller. Command storage stays in FieldActors.
struct FieldActorCommands {
    FieldActors& actors;
    const Bytes& constants;
    const Bytes& animationTypes;
    const FieldTileMap& map;
    const std::array<std::vector<FieldChip>,2>& chips;
    std::function<FieldActorAnimationState&(std::size_t)> animation;
    FieldEventAt eventAt;
    std::function<int(int)> random;
    std::size_t controlSlot=0;
    bool retainLegacyJumpBoundary=false; // Validate old failed tick before replaying its prefix.
    bool start(int target,int owner,int frequency,unsigned flags,const std::vector<std::int32_t>& commands);
    // MoveCharaEvent only; returns its optional actor_move_end trigger.
    std::optional<FieldTrigger> tick(std::size_t slot);
private:
    void command(FieldActor&,FieldActorAnimationState&,int,const std::array<std::int32_t,32>* queue=nullptr,bool nativeWait=false);
    void next(FieldActor&,FieldActorAnimationState&,const std::array<std::int32_t,32>&,
        std::vector<FieldTrigger>&);
};
bool fieldActorActionActive(const FieldActors&,int owner);
// Original jump-end0x31/0x33, speed0x25..0x29, pose0x40..0x44 and flag0x80..0x8d rows.
void fieldActorStateCommand(FieldActor&,FieldActorAnimationState&,int,const Bytes&,const Bytes&);
}
