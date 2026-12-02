#pragma once
#include "field_motor.h"

namespace seraph {
inline constexpr char fieldStationaryJumpLegacyBoundary[]="Stationary jump collision requires native destination-delta pass check";
inline bool fieldPassiveHitLegacyBoundary(const std::string& reason) {
    return reason=="Actor command start requires passive-hit trigger owner" ||
        reason=="Actor command tick requires passive-hit trigger owner";
}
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
    bool retainLegacyDiagonalBoundary=false;
    bool retainLegacyFlyBoundary=false;
    bool retainLegacyRandomTurnBoundary=false;
    bool retainLegacySideTurnBoundary=false; // 0x14..0x19, owned from 0.1.248.
    bool retainLegacyOpacityBoundary=false;
    bool retainLegacyRelativeWaits=false,legacyRelativeWaitsEncountered=false;
    bool retainLegacyLongWaits=false,legacyLongWaitsEncountered=false;
    bool retainLegacyStationaryCollision=false;
    std::vector<FieldTrigger>* passiveContacts=nullptr;
    bool retainLegacyPassiveHitBoundary=false;
    bool start(int target,int owner,int frequency,unsigned flags,const std::vector<std::int32_t>& commands);
    // MoveCharaEvent only; returns its optional actor_move_end trigger.
    std::optional<FieldTrigger> tick(std::size_t slot);
private:
    struct Contacts {
        bool needsOwner=false;
        std::vector<FieldTrigger> pending;
    };
    bool currentParameters(const std::array<std::int32_t,32>&,int count,int cursor);
    unsigned relativeDirection(const FieldActor&,int command,int priorDirection)const;
    void command(FieldActor&,FieldActorAnimationState&,int,bool nativeWait=false);
    void next(FieldActor&,FieldActorAnimationState&,const std::array<std::int32_t,32>&,
        Contacts&);
    void publish(const Contacts&);
};
bool fieldActorActionActive(const FieldActors&,int owner);
bool fieldActorFrequencyLegacyBoundary(const std::string&);
bool fieldActorOpacityLegacyBoundary(const std::string&);
bool fieldActorRelativeLegacyBoundary(const std::string&);
bool fieldActorDiagonalLegacyBoundary(const std::string&);
bool fieldActorFlyLegacyBoundary(const std::string&);
bool fieldActorRandomTurnLegacyBoundary(const std::string&);
bool fieldActorSideTurnLegacyBoundary(const std::string&);
int fieldSideTurnDirection(int look,int cmd);
// CommandToMoveDir cases 6 / 7 (queue commands 0x1a / 0x1b): one GameClass::Rand draw; look is +0x60.
int fieldRandomTurnDirection(int look,int cmd,const std::function<int(int)>& random);
int fieldActorQueueFrequency(int current,int base,int command,const Bytes&);
// Original frequency, jump-end, speed, opacity, pose and flag property rows.
void fieldActorStateCommand(FieldActor&,FieldActorAnimationState&,int,const Bytes&,const Bytes&);
}
