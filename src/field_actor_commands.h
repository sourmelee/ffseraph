#pragma once
#include "field_motor.h"

namespace seraph {
inline constexpr char fieldStationaryJumpLegacyBoundary[]="Stationary jump collision requires native destination-delta pass check";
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
    bool retainLegacyFrequencyBoundary=false;
    bool retainLegacyFrequencyWaits=false,legacyFrequencyWaitsEncountered=false;
    bool legacyFrequencyBoundaryEncountered=false;
    bool retainLegacyRelativeBoundary=false;
    bool retainLegacyRelativeWaits=false,legacyRelativeWaitsEncountered=false;
    bool retainLegacyStationaryCollision=false;
    bool start(int target,int owner,int frequency,unsigned flags,const std::vector<std::int32_t>& commands);
    // MoveCharaEvent only; returns its optional actor_move_end trigger.
    std::optional<FieldTrigger> tick(std::size_t slot);
private:
    bool currentParameters(const std::array<std::int32_t,32>&,int count,int cursor);
    unsigned relativeDirection(const FieldActor&,int command,int priorDirection)const;
    void command(FieldActor&,FieldActorAnimationState&,int,bool nativeWait=false);
    void next(FieldActor&,FieldActorAnimationState&,const std::array<std::int32_t,32>&,
        std::vector<FieldTrigger>&);
};
bool fieldActorActionActive(const FieldActors&,int owner);
bool fieldActorFrequencyLegacyBoundary(const std::string&);
bool fieldActorRelativeLegacyBoundary(const std::string&);
int fieldActorQueueFrequency(int current,int base,int command,const Bytes&);
// Original frequency0x20..0x24, jump-end, speed, pose and flag property rows.
void fieldActorStateCommand(FieldActor&,FieldActorAnimationState&,int,const Bytes&,const Bytes&);
}
