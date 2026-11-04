#pragma once
#include "field_motor.h"

namespace seraph {
struct FieldActorRect {int x=0,y=0,width=0,height=0;};
using FieldDirectionPass=std::function<FieldPass(unsigned)>;
// GetPassFlags: rectangle filtering precedes collision. The collision provider
// owns map/event/actor checks; wrapping here only selects rectangle candidates.
unsigned fieldActorPassFlags(const FieldTileMap&,const FieldActor&,FieldCell,unsigned directions,
    const std::optional<FieldActorRect>&,const FieldDirectionPass&);
int fieldAutoCommand(unsigned passFlags,const FieldControlRandom&);
void fieldAutoActorCommand(FieldActor&,FieldActorAnimationState&,int,const Bytes&,const Bytes&);
struct FieldAutoServices {
    std::function<bool(int)> eventActive;
    std::function<unsigned()> passFlags;
    FieldControlRandom random;
    std::function<void(int)> command;
    std::function<void(unsigned)> passiveHit;
    std::function<void()> motor;
};
bool fieldAutoSelectsDirection(const FieldActor&,int maximumFrequency);
// One original MoveCharaAuto decision followed by one motor call. Services
// observe the same actor, including the facing written by a selected command.
void fieldAutoStep(FieldActor&,int maximumFrequency,const FieldAutoServices&);
inline constexpr const char* fieldAutoLegacyBoundary="Automatic actor movement needs its pass-flag/RNG service";
}
