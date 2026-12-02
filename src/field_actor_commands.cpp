#include "field_actor_commands.h"
#include <algorithm>

namespace seraph {
namespace {
using A=FieldActor;
bool movement(int action) {return action>=0 && action<9 && ((1U<<action)&0x196)!=0;}
bool diagonalWalk(int cmd) {return cmd>=4&&cmd<=7;}
bool relativeWalk(int cmd) {return cmd>=0x08&&cmd<=0x0a;}
bool relativeCommand(int cmd) {return relativeWalk(cmd)||cmd==0x1c||cmd==0x1d;}
FieldCell cellOf(const A& actor) {return {actor[A::layer],actor[A::x],actor[A::y]};}
bool newStationaryQueue(const std::array<std::int32_t,32>& queue,int count,bool frequency=true) {
    // Scope the measured wait correction to newly adopted queue forms. Existing
    // paired/nonjump journals retain their previously frozen restoration seam.
    if(count<0 || count>32)throw Unsupported("Actor queue outside original 32-word storage");
    // Newly admitted frequency queues must wait with their current parameters.
    // The original CommandToFrequency family is0x20..0x24, despite the old table label.
    if(frequency)for(int i=0;i<count;i++)if(queue[i]>=0x20&&queue[i]<=0x24)return true;
    for(int i=0;i<count;i++)if(queue[i]==0x30 || queue[i]==0x32)
        if(i+1==count || (queue[i+1]!=0x31 && queue[i+1]!=0x33))return true;
    return false;
}
}
bool FieldActorCommands::currentParameters(const std::array<std::int32_t,32>& queue,int count,int cursor) {
    const bool old=newStationaryQueue(queue,count,false);
    // Earlier supported commands in an archived queue keep their old waits
    // until the first newly supported command is actually reached.
    for(int i=0;i<std::min(cursor,count);++i)
        if(relativeCommand(queue[i])||diagonalWalk(queue[i]))return true;
    if(retainLegacyFrequencyWaits){
        for(int i=0;i<count;++i)if(queue[i]>=0x20&&queue[i]<=0x24)legacyFrequencyWaitsEncountered=true;
        return old;
    }
    return old||newStationaryQueue(queue,count,true);
}
bool fieldActorFrequencyLegacyBoundary(const std::string& reason) {
    for(int cmd=0x20;cmd<=0x24;++cmd)if(reason.rfind("Actor queue command "+std::to_string(cmd)+" is not implemented for actor ",0)==0)return true;
    return false;
}
bool fieldActorOpacityLegacyBoundary(const std::string& reason) {
    for(int cmd=0x2a;cmd<=0x2d;++cmd)if(reason.rfind("Actor queue command "+std::to_string(cmd)+" is not implemented for actor ",0)==0)return true;
    return false;
}
bool fieldActorRelativeLegacyBoundary(const std::string& reason) {
    for(int cmd:{0x08,0x09,0x0a,0x1c,0x1d})
        if(reason.rfind("Actor queue command "+std::to_string(cmd)+" is not implemented for actor ",0)==0)return true;
    return false;
}
bool fieldActorFlyLegacyBoundary(const std::string& reason) {
    for(int cmd:{0x0c,0x0d})
        if(reason.rfind("Actor queue command "+std::to_string(cmd)+" is not implemented for actor ",0)==0)return true;
    return false;
}
bool fieldActorRandomTurnLegacyBoundary(const std::string& reason) {
    for(int cmd:{0x1a,0x1b})
        if(reason.rfind("Actor queue command "+std::to_string(cmd)+" is not implemented for actor ",0)==0)return true;
    return false;
}
bool fieldActorSideTurnLegacyBoundary(const std::string& reason) {
    for(int cmd=0x14;cmd<=0x19;++cmd)
        if(reason.rfind("Actor queue command "+std::to_string(cmd)+" is not implemented for actor ",0)==0)return true;
    return false;
}
int fieldSideTurnDirection(int look,int cmd) {
    // SetCharaCommand passes the look (word 24) to CommandToMoveDir. Rows 0x14 / 0x16 / 0x18 are
    // table word 0x081 and 0x15 / 0x17 / 0x19 are 0x091: a turn to DAT_001798c0[cardinal][0 / 1].
    // The turn totals at 0x418f7c belong to jump lookahead only; a turn action has no duration.
    if(look<0||look>7)throw Unsupported("Side actor turn requires an original look value");
    if(cmd<0x14||cmd>0x19)throw Unsupported("Side actor turn outside 0x14..0x19");
    static constexpr int cardinal[8]{0,1,2,3,0,1,0,1};      // DAT_001797e0
    static constexpr int sides[4][2]{{2,3},{3,2},{1,0},{0,1}}; // DAT_001798c0
    return sides[cardinal[look]][cmd&1];
}
int fieldRandomTurnDirection(int look,int cmd,const std::function<int(int)>& random) {
    // FieldClass::CommandToMoveDir (libjniproxy.so_new.c:118146), checked on 40 original ARM runs.
    if(look<0||look>7)throw Unsupported("Random actor turn requires an original look value");
    if(!random)throw Unsupported("Random actor turn requires explicit RNG");
    static constexpr int cardinal[8]{0,1,2,3,0,1,0,1};
    static constexpr int sides[4][2]{{2,3},{3,2},{1,0},{0,1}}; // DAT_001798c0
    if(cmd==0x1a)return sides[cardinal[look]][random(2)];
    if(cmd!=0x1b)throw Unsupported("Random actor turn outside 0x1a / 0x1b");
    const int u=random(3);if(u==0)return 0;
    const int b=(0xae>>look)&1;
    if(u!=b)return (u-b==((0x5d>>look)&1))?2:0;
    return 1;
}
bool fieldActorDiagonalLegacyBoundary(const std::string& reason) {
    for(int cmd=4;cmd<=7;++cmd)
        if(reason.rfind("Actor queue command "+std::to_string(cmd)+" is not implemented for actor ",0)==0)return true;
    return false;
}
unsigned FieldActorCommands::relativeDirection(const A& actor,int cmd,int priorDirection)const {
    if(cmd==0x0a) {
        if(priorDirection<0||priorDirection>=4)throw Unsupported("Relative actor walk requires a cardinal direction");
        return unsigned(priorDirection);
    }
    const auto toward=fieldDirectionToward(cellOf(actor),cellOf(actors.at(controlSlot)));
    return (cmd==0x09||cmd==0x1d)?toward^1U:toward;
}
int fieldActorQueueFrequency(int current,int base,int command,const Bytes& c) {
    switch(command){
    case 0x20:return std::min(fieldCalculate(current,1,1),int(c.u8(0x40))-1);
    case 0x21:return std::max(fieldCalculate(current,2,1),int(c.u8(0x3f)));
    case 0x22:return int(c.u8(0x40))-1;
    case 0x23:return c.u8(0x3f);
    case 0x24:return base;
    default:throw Unsupported("Unsupported actor frequency command");
    }
}
void fieldActorStateCommand(A& a,FieldActorAnimationState& clock,int cmd,const Bytes& c,const Bytes& types) {
    const bool endJump=cmd==0x31 || cmd==0x33;
    const bool pose=cmd>=0x40 && cmd<=0x44;
    const bool speed=cmd>=0x25 && cmd<=0x29;
    const bool frequency=cmd>=0x20 && cmd<=0x24;
    const bool opacity=cmd>=0x2a && cmd<=0x2d;
    if(!pose && !speed && !frequency && !opacity && !endJump && (cmd<0x80 || cmd>0x8d)) throw Unsupported("Unsupported actor state command");
    A next=a;auto animation=clock;
    if(std::uint32_t(next[A::speed])>=0xfffffffeU) next[A::speed]=next[A::normalSpeed];
    if(frequency)next[A::frequency]=fieldActorQueueFrequency(a[A::frequency],a[A::baseFrequency],cmd,c);
    else if(speed) {
        switch(cmd) {
        case 0x25:next[A::speed]=std::min(fieldCalculate(next[A::speed],1,1),int(c.u8(0x33))-1);break;
        case 0x26:next[A::speed]=std::max(fieldCalculate(next[A::speed],2,1),int(c.u8(0x32)));break;
        case 0x27:next[A::speed]=int(c.u8(0x33))-1;break;
        case 0x28:next[A::speed]=c.u8(0x32);break;
        case 0x29:next[A::speed]=a[A::baseSpeed];break;
        }
    } else if(opacity) {
        // CommandToAlpha uses the high command-table nibble and the field alpha limits.
        switch(cmd) {
        case 0x2a:next[A::alpha]=std::min(fieldCalculate(a[A::alpha],1,1),int(c.u8(0x58)));break;
        case 0x2b:next[A::alpha]=std::max(fieldCalculate(a[A::alpha],2,1),int(c.u8(0x57)));break;
        case 0x2c:next[A::alpha]=c.u8(0x58);break;
        case 0x2d:next[A::alpha]=c.u8(0x57);break;
        }
    } else if(!pose && !endJump) {
        constexpr unsigned masks[]{0x100,0x40,2,0x200,0x400,8,16};
        const auto mask=masks[(cmd-0x80)/2];
        next[A::flags]=(cmd&1)?next[A::flags]&~int(mask):next[A::flags]|int(mask);
    }
    next[A::elapsed]=0;next[A::duration]=0;next[A::previousAction]=a[A::action];
    next[A::action]=pose?5:0;next[A::pose]=pose?cmd-0x40:0;
    next[A::origin]=std::int32_t(std::uint32_t(a[A::x])|(std::uint32_t(a[A::y])<<8)|
        (std::uint32_t(a[A::z]/32)<<16)|(std::uint32_t(a[A::layer])<<20));
    const int facing=pose?0:a[A::look];
    if(facing<0 || facing>=4) throw Unsupported("Actor pose/flag requires cardinal look");
    next[A::moveDirection]=next[A::facing]=facing;
    if(!(next[A::flags]&0x100)) next[A::look]=facing;
    next[A::previousLook]=next[A::look];
    if(pose) {
        if(a[A::frequency]<0) throw Unsupported("Negative actor pose frequency");
        next[A::duration]=c.u8(0x42+std::size_t(a[A::frequency]));
        if(!(next[A::flags]&0x200)) {
            if(a[A::animeType]<0 || a[A::animeType]>=types.be16(0)) throw Unsupported("Unknown actor pose animation type");
            next[A::animeBase]=types.u8(std::size_t(a[A::animeType])*9+6);
            next[A::anime]=next[A::animeBase]+next[A::pose];
            if(next[A::anime]!=a[A::anime]) {
                if(a.words[11]<0) throw Unsupported("Negative actor pose animation speed");
                animation.select(next[A::anime],c.u8(0x4a+std::size_t(a.words[11])),(next[A::flags]&16)!=0);
            }
        }
    } // Action0 returns before touching the animation controller or anime words.
    a=next;clock=animation;
}
bool fieldActorActionActive(const FieldActors& actors,int owner) {
    return std::any_of(actors.slots().begin(),actors.slots().end(),[&](const A& a) {
        return (a[A::flags]&0x800) && a[A::eventOwner]==owner && a[A::state]==4;
    });
}
void FieldActorCommands::command(A& a,FieldActorAnimationState& clock,int cmd,bool nativeWait) {
    if(cmd>=0x20 && cmd<=0x24){
        if(retainLegacyFrequencyBoundary||retainLegacyFrequencyWaits){legacyFrequencyBoundaryEncountered=true;throw Unsupported("Actor queue command "+std::to_string(cmd)+" is not implemented for actor "+std::to_string(a[A::id])+" slot "+std::to_string(a[A::slot])+" owner "+std::to_string(a[A::eventOwner])+" index "+std::to_string(a[A::commandIndex]-1));}
        fieldActorStateCommand(a,clock,cmd,constants,animationTypes);return;
    }
    if(relativeCommand(cmd)&&!retainLegacyRelativeBoundary) {
        const int resolved=int(relativeDirection(a,cmd,a[A::look]));
        fieldActorKeyboardCommand(a,clock,relativeWalk(cmd)?resolved:0x10+resolved,constants,animationTypes);
    }else if(diagonalWalk(cmd)&&!retainLegacyDiagonalBoundary) {
        // The diagonal moves on both axes and uses its vertical facing for animation.
        fieldActorKeyboardCommand(a,clock,cmd&1,constants,animationTypes);
        a[A::moveDirection]=cmd;
    }else if((cmd>=0 && cmd<=3) || (cmd>=16 && cmd<=19) || cmd==0x90)
        fieldActorKeyboardCommand(a,clock,cmd,constants,animationTypes);
    else if((cmd==0xc || cmd==0xd) && !retainLegacyFlyBoundary)
        fieldActorFlyCommand(a,clock,cmd,constants,animationTypes);
    else if((cmd==0x1a || cmd==0x1b) && !retainLegacyRandomTurnBoundary)
        // Same table entry as face 0x10..0x13 except the direction: a face with a random direction.
        fieldActorKeyboardCommand(a,clock,0x10+fieldRandomTurnDirection(a[A::look],cmd,random),constants,animationTypes);
    else if(cmd>=0x14 && cmd<=0x19 && !retainLegacySideTurnBoundary)
        fieldActorKeyboardCommand(a,clock,0x10+fieldSideTurnDirection(a[A::look],cmd),constants,animationTypes);
    else if(cmd==0xb || cmd==0x45 || cmd==0x91)
        fieldAppearanceCommand(a,cmd,constants,animationTypes,[&](unsigned,int seq,unsigned rate,bool preserve) {clock.select(seq,rate,preserve);},nativeWait);
    else if(cmd==0x31 || cmd==0x33 || (cmd>=0x25 && cmd<=0x29) ||
            (cmd>=0x2a && cmd<=0x2d && !retainLegacyOpacityBoundary) ||
            (cmd>=0x40 && cmd<=0x44) || (cmd>=0x80 && cmd<=0x8d))
        fieldActorStateCommand(a,clock,cmd,constants,animationTypes);
    else throw Unsupported("Actor queue command "+std::to_string(cmd)+" is not implemented for actor "+std::to_string(a[A::id])+" slot "+std::to_string(a[A::slot])+" owner "+std::to_string(a[A::eventOwner])+" index "+std::to_string(a[A::commandIndex]-1));
}
void FieldActorCommands::next(A& a,FieldActorAnimationState& clock,const std::array<std::int32_t,32>& queue,
    Contacts& contacts) {
    if(a[A::commandIndex]<0 || a[A::commandCount]<0 || a[A::commandCount]>32)
        throw Unsupported("Actor queue outside original 32-word storage");
    while(a[A::commandIndex]<a[A::commandCount]) {
        const auto cmd=queue.at(std::size_t(a[A::commandIndex]));
        const bool relative=relativeCommand(cmd)&&!retainLegacyRelativeBoundary;
        const bool diagonal=diagonalWalk(cmd)&&!retainLegacyDiagonalBoundary;
        const bool nativeWait=currentParameters(queue,a[A::commandCount],a[A::commandIndex]);
        if(a[A::action]==4) {
            // The original table marks frequency, speed, and opacity as action-0 properties.
            if(retainLegacyFrequencyWaits&&cmd>=0x20&&cmd<=0x24){legacyFrequencyBoundaryEncountered=true;throw Unsupported("Jump continuation needs the next command's original action kind");}
            const bool property=cmd==0x31 || cmd==0x33 || (cmd>=0x20 && cmd<=0x2d) || (cmd>=0x80 && cmd<=0x8d);
            // Every other command-table row has a nonzero action kind (walk, turn, jump, pose, ...).
            const bool known=property || fieldJumpCommandRow(cmd);
            if(!known) throw Unsupported("Jump continuation needs the next command's original action kind");
            if(!property) {++a[A::commandIndex];continue;} // Original skips nonzero action rows while leaving jump4.
        }
        const bool jump=cmd==0x30||cmd==0x32;
        const bool checkJump=jump&&(a[A::flags]&0xc40)==0xc40;
        if(checkJump&&retainLegacyStationaryCollision)throw Unsupported(fieldStationaryJumpLegacyBoundary);
        if(movement(a[A::action]) && a[A::frequency]!=int(constants.u8(0x40))-1) {
            if(relative&&!nativeWait&&retainLegacyRelativeWaits)legacyRelativeWaitsEncountered=true;
            command(a,clock,0xb,nativeWait||(relative&&!retainLegacyRelativeWaits));
            return;
        }
        if(jump) {
            const int cursor=a[A::commandIndex]+1;
            if(retainLegacyJumpBoundary&&(cursor>=a[A::commandCount]||(queue.at(cursor)!=0x31&&queue.at(cursor)!=0x33)))
                throw Unsupported("Jump destination needs native moving/turning queue evaluation");
            const auto& control=actors.at(controlSlot);
            const auto destination=fieldJumpDestination(a,queue,cursor,map,chips,constants,cellOf(control));
            if(checkJump) {
                auto collision=actors.collision(map,chips);
                const auto slot=std::size_t(a[A::slot]);
                collision.at(slot).cell=cellOf(a);
                collision[slot].flags=std::uint32_t(a[A::flags]);
                if(fieldDestinationMovePass(map,chips,collision,slot,controlSlot,destination.cell,eventAt)!=FieldPass::open) {
                    if(!(a[A::flags]&0x2000)) {command(a,clock,0xb,true);return;}
                    ++a[A::commandIndex];continue;
                }
            }
            a[A::commandIndex]=cursor;fieldActorJumpCommand(a,clock,cmd,destination,constants,animationTypes);return;
        }
        if((cmd>=0 && cmd<=3) || diagonal || (relative&&relativeWalk(cmd))) {
            const unsigned dir=relative?relativeDirection(a,cmd,a[A::facing]):unsigned(cmd);
            const auto& target=actors.at(controlSlot);
            const bool coincident=cmd==0x08&&a[A::x]==target[A::x]&&a[A::y]==target[A::y];
            // Original validates the clamped destination, not a cell beyond the map.
            // Keep the collidable edge case explicit until the delta-based check is ported.
            const auto destination=fieldAdjacentCell(map,cellOf(a),dir);
            if(!diagonal&&!coincident&&(a[A::flags]&0xc40)==0xc40 && (destination.x<0 || destination.y<0 || destination.x>=map.start.width || destination.y>=map.start.height))
                throw Unsupported("Actor queue clamped edge collision requires destination-delta service");
            auto collision=actors.collision(map,chips);
            const auto slot=std::size_t(a[A::slot]);
            collision.at(slot).cell={a[A::layer],a[A::x],a[A::y]};
            collision[slot].flags=std::uint32_t(a[A::flags]);
            auto pass=FieldPass::open;
            if(diagonal) {
                if((a[A::flags]&0xc40)==0xc40)
                    pass=fieldDiagonalMovePass(map,chips,collision,slot,controlSlot,fieldWalkDestination(map,chips,cellOf(a),dir),eventAt);
            }else pass=coincident?FieldPass::terrain:fieldMovePass(map,chips,collision,slot,controlSlot,dir,eventAt);
            if(pass!=FieldPass::open) {
                command(a,clock,16+(diagonal?cmd&1:int(dir)),nativeWait||relative||diagonal);
                const auto hitDir=relative?relativeDirection(a,cmd,a[A::facing]):dir;
                if(const auto hit=fieldPassiveHit(map,chips,collision,slot,controlSlot,hitDir,eventAt)) {
                    if(passiveContacts&&(diagonal||!retainLegacyPassiveHitBoundary))contacts.pending.push_back(*hit);
                    else contacts.needsOwner=true;
                }
                if(!(a[A::flags]&0x2000)) {command(a,clock,0xb,nativeWait||relative||diagonal);return;}
                ++a[A::commandIndex];continue;
            }
        }
        // An explicit long pause uses the frequency selected by StartEntityAction.
        // Appearance initialization and automatic idle commands retain their own paths.
        const bool longWait=cmd==0x45;
        if(longWait&&retainLegacyLongWaits&&!nativeWait)legacyLongWaitsEncountered=true;
        ++a[A::commandIndex];command(a,clock,cmd,nativeWait||relative||(longWait&&!retainLegacyLongWaits));
        if(a[A::action]!=0) return; // Original executes consecutive property commands in one call.
    }
}
void FieldActorCommands::publish(const Contacts& contacts) {
    for(const auto& hit:contacts.pending)
        if(passiveContacts->size()<32)passiveContacts->push_back(hit);
}
bool FieldActorCommands::start(int target,int owner,int frequency,unsigned flags,const std::vector<std::int32_t>& values) {
    const auto it=std::find_if(actors.slots().begin(),actors.slots().end(),[&](const A& a){return a[A::id]==target;});
    if(it==actors.slots().end()) return false;
    if(values.size()>32) throw Unsupported("Actor command packet exceeds original slot storage");
    const auto slot=std::size_t(it-actors.slots().begin());
    if((*it)[A::slot]!=int(slot) || !animation) throw Unsupported("Actor command controller slot ownership mismatch");
    std::array<std::int32_t,32> queue{};
    for(std::size_t i=0;i<values.size();++i) {if(values[i]<0 || values[i]>255) throw Unsupported("Actor command outside packet byte range");queue[i]=values[i];}
    A a=*it;auto clock=animation(slot);Contacts contacts;
    a[A::eventOwner]=owner;a[A::frequency]=frequency;a[A::commandIndex]=0;a[A::commandCount]=int(values.size());a[A::flags]|=int(flags);
    if(a[A::state]!=4) {a[A::state]=4;next(a,clock,queue,contacts);}
    // A producer needs a shared queue before a script can acknowledge its effects.
    if(contacts.needsOwner) throw Unsupported("Actor command start requires passive-hit trigger owner");
    actors.commands(slot)=queue;actors.at(slot)=a;animation(slot)=clock;
    publish(contacts);return true;
}
std::optional<FieldTrigger> FieldActorCommands::tick(std::size_t slot) {
    A a=actors.at(slot);if(a[A::state]!=4) throw Unsupported("MoveCharaEvent requires event state");
    auto clock=animation(slot);Contacts contacts;
    const bool nativeWait=currentParameters(actors.commands(slot),a[A::commandCount],a[A::commandIndex]);
    if(a[A::elapsed]>=a[A::duration]) {
        if(a[A::commandIndex]<a[A::commandCount]) next(a,clock,actors.commands(slot),contacts);
        else {
            a[A::eventOwner]=-1;a[A::commandIndex]=a[A::commandCount]=0;
            a[A::state]=slot==controlSlot?3:2;
            command(a,clock,slot==controlSlot?0x90:a[A::pattern]==1?0x45:0xb,nativeWait);
            if(slot!=controlSlot) {
                if(!random) throw Unsupported("Actor queue completion requires explicit RNG");
                a[A::elapsed]=random(a[A::duration]);
            }
        }
    }
    if(contacts.needsOwner) throw Unsupported("Actor command tick requires passive-hit trigger owner");
    fieldActorMotor(a,clock,map,chips,animationTypes);
    const bool ended=a[A::elapsed]>=a[A::duration] && a[A::commandIndex]>=a[A::commandCount];
    actors.at(slot)=a;animation(slot)=clock;publish(contacts);
    return ended?std::optional<FieldTrigger>{{0x14,a[A::slot]}}:std::nullopt;
}
}
