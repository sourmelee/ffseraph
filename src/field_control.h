#pragma once
#include "seraph.h"
#include <functional>

namespace seraph {
// Low nibble: candidate directions. High nibble: blocked candidates.
unsigned fieldControlPassFlags(unsigned mapFlags,unsigned eventDirections);
using FieldControlRandom=std::function<int(unsigned)>;
int fieldControlCommand(unsigned passFlags,unsigned facing,const FieldControlRandom& random);
unsigned fieldKeyboardDirection(std::uint32_t originalKeys);
// Desktop journal modifier. Keep it out of the original game's key state.
inline constexpr std::uint32_t fieldDashInput=0x02000000U;
// Recorded even on release so a completed dash stays at its endpoint.
inline constexpr std::uint32_t fieldSafeDashMotorInput=0x08000000U;

struct FieldControlActor {
    int elapsed=0,duration=0,action=1,speed=3,normalSpeed=3;
    unsigned facing=0;
};
int fieldWalkDuration(const Bytes& constants,int speed);
// Supported SetCharaCommand(...,false)/SetCharaAction scalar branch: walk,
// cardinal face and idle. Animation/resource ownership remains with the caller.
FieldControlActor fieldKeyboardAction(FieldControlActor,int command,const Bytes& constants);
struct FieldControlContext {
    int foregroundEvents=0,mapAge=16;
    bool syncEvent=false,touchCaptured=false;
    std::uint32_t eventFlags=0,previousEventFlags=0,keys=0;
};
struct FieldControlState {
    bool keyActive=false,moveEnded=false;
    int idleTicks=0;
};
struct FieldControlServices {
    std::function<unsigned(unsigned)> passFlags;
    FieldControlRandom random;
    // Commands use SetCharaCommand's keyboard/false branch and update actor.
    std::function<void(int)> command;
    std::function<void()> activeHit,moveAction,moveEnd;
};
// Keyboard branch of MoveCharaControl. The PC host has no analog/touch slide pad.
// Motor, event collision and RNG remain explicit services, not invented state.
void fieldKeyboardStep(FieldControlActor&,FieldControlState&,const FieldControlContext&,
                       const FieldControlServices&);
}
