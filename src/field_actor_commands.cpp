#include "field_actor_commands.h"
#include <algorithm>

namespace seraph {
namespace {
using A=FieldActor;
bool movement(int action) {return action>=0 && action<9 && ((1U<<action)&0x196)!=0;}
}
bool fieldActorActionActive(const FieldActors& actors,int owner) {
    return std::any_of(actors.slots().begin(),actors.slots().end(),[&](const A& a) {
        return (a[A::flags]&0x800) && a[A::eventOwner]==owner && a[A::state]==4;
    });
}
void FieldActorCommands::command(A& a,FieldActorAnimationState& clock,int cmd) {
    if((cmd>=0 && cmd<=3) || (cmd>=16 && cmd<=19) || cmd==0x90)
        fieldActorKeyboardCommand(a,clock,cmd,constants,animationTypes);
    else if(cmd==0xb || cmd==0x45 || cmd==0x91)
        fieldAppearanceCommand(a,cmd,constants,animationTypes,[&](unsigned,int seq,unsigned rate,bool preserve) {clock.select(seq,rate,preserve);});
    else throw Unsupported("Actor queue command "+std::to_string(cmd)+" is not implemented");
}
void FieldActorCommands::next(A& a,FieldActorAnimationState& clock,const std::array<std::int32_t,32>& queue,
    std::vector<FieldTrigger>& triggers) {
    if(a[A::commandIndex]<0 || a[A::commandCount]<0 || a[A::commandCount]>32)
        throw Unsupported("Actor queue outside original 32-word storage");
    while(a[A::commandIndex]<a[A::commandCount]) {
        const auto cmd=queue.at(std::size_t(a[A::commandIndex]));
        if(a[A::action]==4) throw Unsupported("Actor queue continuation from a jump is not implemented");
        if(movement(a[A::action]) && a[A::frequency]!=int(constants.u8(0x40))-1) {command(a,clock,0xb);return;}
        if(cmd>=0 && cmd<=3) {
            constexpr int dx[]{0,0,-1,1},dy[]{-1,1,0,0};
            // Original validates the clamped destination, not a cell beyond the map.
            // Keep the collidable edge case explicit until the delta-based check is ported.
            const int x=a[A::x]+dx[cmd],y=a[A::y]+dy[cmd];
            if((a[A::flags]&0xc40)==0xc40 && (x<0 || y<0 || x>=map.start.width || y>=map.start.height))
                throw Unsupported("Actor queue clamped edge collision requires destination-delta service");
            auto collision=actors.collision(map,chips);
            const auto slot=std::size_t(a[A::slot]);
            collision.at(slot).cell={a[A::layer],a[A::x],a[A::y]};
            collision[slot].flags=std::uint32_t(a[A::flags]);
            const auto pass=fieldMovePass(map,chips,collision,slot,controlSlot,unsigned(cmd),eventAt);
            if(pass!=FieldPass::open) {
                command(a,clock,cmd+16);
                if(const auto hit=fieldPassiveHit(map,chips,collision,slot,controlSlot,unsigned(cmd),eventAt)) triggers.push_back(*hit);
                if(!(a[A::flags]&0x2000)) {command(a,clock,0xb);return;}
                ++a[A::commandIndex];continue;
            }
        }
        ++a[A::commandIndex];command(a,clock,cmd);return;
    }
}
bool FieldActorCommands::start(int target,int owner,int frequency,unsigned flags,const std::vector<std::int32_t>& values) {
    const auto it=std::find_if(actors.slots().begin(),actors.slots().end(),[&](const A& a){return a[A::id]==target;});
    if(it==actors.slots().end()) return false;
    if(values.size()>32) throw Unsupported("Actor command packet exceeds original slot storage");
    const auto slot=std::size_t(it-actors.slots().begin());
    if((*it)[A::slot]!=int(slot) || !animation) throw Unsupported("Actor command controller slot ownership mismatch");
    std::array<std::int32_t,32> queue{};
    for(std::size_t i=0;i<values.size();++i) {if(values[i]<0 || values[i]>255) throw Unsupported("Actor command outside packet byte range");queue[i]=values[i];}
    A a=*it;auto clock=animation(slot);std::vector<FieldTrigger> triggers;
    a[A::eventOwner]=owner;a[A::frequency]=frequency;a[A::commandIndex]=0;a[A::commandCount]=int(values.size());a[A::flags]|=int(flags);
    if(a[A::state]!=4) {a[A::state]=4;next(a,clock,queue,triggers);}
    // A producer needs a shared queue before a script can acknowledge its effects.
    if(!triggers.empty()) throw Unsupported("Actor command start requires passive-hit trigger owner");
    actors.commands(slot)=queue;actors.at(slot)=a;animation(slot)=clock;return true;
}
std::optional<FieldTrigger> FieldActorCommands::tick(std::size_t slot) {
    A a=actors.at(slot);if(a[A::state]!=4) throw Unsupported("MoveCharaEvent requires event state");
    auto clock=animation(slot);std::vector<FieldTrigger> triggers;
    if(a[A::elapsed]>=a[A::duration]) {
        if(a[A::commandIndex]<a[A::commandCount]) next(a,clock,actors.commands(slot),triggers);
        else {
            a[A::eventOwner]=-1;a[A::commandIndex]=a[A::commandCount]=0;
            a[A::state]=slot==controlSlot?3:2;
            command(a,clock,slot==controlSlot?0x90:a[A::pattern]==1?0x45:0xb);
            if(slot!=controlSlot) {
                if(!random) throw Unsupported("Actor queue completion requires explicit RNG");
                a[A::elapsed]=random(a[A::duration]);
            }
        }
    }
    if(!triggers.empty()) throw Unsupported("Actor command tick requires passive-hit trigger owner");
    fieldActorMotor(a,clock,map,chips,animationTypes);
    const bool ended=a[A::elapsed]>=a[A::duration] && a[A::commandIndex]>=a[A::commandCount];
    actors.at(slot)=a;animation(slot)=clock;
    return ended?std::optional<FieldTrigger>{{0x14,a[A::slot]}}:std::nullopt;
}
}
