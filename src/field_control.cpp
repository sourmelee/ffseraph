#include "field_control.h"
#include <algorithm>
#include <limits>

namespace seraph {
int fieldWalkDuration(const Bytes& constants,int speed) {
    if(speed>=128 && speed<=255) return constants.u8(0x11e + std::size_t(speed&15));
    if(speed<0) throw Unsupported("Sentinel field walking speed requires a live cached duration");
    if(speed>255) throw Unsupported("Field walking speed is outside the native unsigned byte range");
    const int low=constants.u8(0x32),high=constants.u8(0x34)-1;
    if(high<low) throw std::runtime_error("Invalid field speed interval");
    return constants.u8(0x37+std::clamp(speed,low,high));
}
FieldControlActor fieldKeyboardAction(FieldControlActor actor,int command,const Bytes& constants) {
    if(actor.facing>=4) throw Unsupported("Noncardinal field keyboard facing");
    if(command>=0 && command<4) {actor.facing=unsigned(command);actor.action=2;}
    else if(command>=0x10 && command<0x14) {actor.facing=unsigned(command-0x10);actor.action=1;}
    else if(command==0x90) actor.action=1;
    else throw Unsupported("Unsupported flat keyboard command");
    if(actor.speed==-1 || actor.speed==-2) actor.speed=actor.normalSpeed;
    actor.elapsed=0;actor.duration=actor.action==2 ? fieldWalkDuration(constants,actor.speed) : 0;
    return actor;
}
unsigned fieldControlPassFlags(unsigned mapFlags,unsigned eventDirections) {
    if(mapFlags>255 || ((mapFlags>>4)&~mapFlags&15)) throw Unsupported("Invalid field candidate/block flags");
    return mapFlags|((mapFlags&~eventDirections&15)<<4);
}
int fieldControlCommand(unsigned passFlags,unsigned facing,const FieldControlRandom& random) {
    if(passFlags>255 || ((passFlags>>4)&~passFlags&15) || facing>=4)
        throw Unsupported("Invalid cardinal field control selection");
    if(!passFlags) return 0xb;
    unsigned count=0;
    for(unsigned d=0;d<4;++d) count+=(passFlags>>d)&1;
    if(!random) throw Unsupported("Field direction selection requires an explicit random source");
    int choice=random(count); // The original consumes a draw even for one candidate.
    if(choice<0 || unsigned(choice)>=count) throw Unsupported("Field random result outside candidate count");
    for(unsigned d=0;d<4;++d) if(passFlags&(1U<<d)) {
        if(choice--!=0) continue;
        if(!(passFlags&(16U<<d))) return int(d);
        return d==facing ? -1 : int(d|16);
    }
    throw Unsupported("Field control candidate selection failed");
}
unsigned fieldKeyboardDirection(std::uint32_t keys) {
    if(keys&0x20000) return 1;
    if(keys&0x80000) return 2;
    if(keys&0x10000) return 4;
    if(keys&0x40000) return 8;
    return 0;
}
void fieldKeyboardStep(FieldControlActor& actor,FieldControlState& state,const FieldControlContext& context,
                       const FieldControlServices& services) {
    if(!services.command || !services.moveAction || !services.activeHit || !services.moveEnd)
        throw Unsupported("Field control requires command, movement and interaction services");
    const auto restoreSpeed=[&] {if(actor.speed==-1 || actor.speed==-2) actor.speed=actor.normalSpeed;};
    if(actor.elapsed<actor.duration || context.foregroundEvents>0) restoreSpeed();
    else {
        const bool enabled=!context.syncEvent && ((context.eventFlags^context.previousEventFlags)>>16)==0 &&
            context.mapAge>15 && !context.touchCaptured;
        const auto direction=enabled ? fieldKeyboardDirection(context.keys) : 0;
        if(direction) {
            if(!services.passFlags) throw Unsupported("Field control requires collision/event pass flags");
            const int command=fieldControlCommand(services.passFlags(direction),actor.facing,services.random);
            if(command>=0) {
                if(actor.speed!=-1 && actor.speed!=-2) actor.normalSpeed=actor.speed;
                actor.speed=-1;
                services.command(command);
            }
            services.activeHit();state.keyActive=true;
        } else {
            if(state.idleTicks==std::numeric_limits<int>::max()) throw Unsupported("Field input idle counter exhausted");
            state.keyActive=false;++state.idleTicks;restoreSpeed();services.command(0x90);
        }
    }
    services.moveAction();
    if(actor.action==2 && actor.elapsed==actor.duration) {services.moveEnd();state.moveEnded=true;}
}
}
