#include "field_auto.h"

namespace seraph {
namespace {
using A=FieldActor;
bool movement(int action) {return action>=0 && action<9 && ((1U<<action)&0x196)!=0;}
int target(int value,int delta,int size,bool wrap) {
    const int next=fieldCalculate(value,1,delta);
    if(!wrap) return next;
    const int sum=fieldCalculate(next,1,size);
    // Original AArch64 SDIV truncates toward zero and returns zero at divisor0.
    const auto quotient=size?std::int64_t(sum)/size:0;
    return std::int32_t(std::uint32_t(sum)-std::uint32_t(quotient)*std::uint32_t(size));
}
}
unsigned fieldActorPassFlags(const FieldTileMap& map,const A& a,FieldCell from,unsigned directions,
    const std::optional<FieldActorRect>& rectangle,const FieldDirectionPass& pass) {
    constexpr int dx[]{0,0,-1,1},dy[]{-1,1,0,0};
    unsigned result=0;
    for(unsigned d=0;d<4;++d) if(directions&(1U<<d)) {
        if(a[A::pattern]==2) {
            if(!rectangle) throw Unsupported("Actor pass flags require its event-index rectangle");
            const auto& r=*rectangle;
            if(r.x<0 || r.y<0 || r.width<0 || r.height<0 || r.x>255 || r.y>255 || r.width>255 || r.height>255)
                throw Unsupported("Actor rectangle is outside original event bytes");
            const auto* layer=from.layer>=0 && std::size_t(from.layer)<map.layers.size()?&map.layers[std::size_t(from.layer)]:nullptr;
            const int x=target(from.x,dx[d],map.start.width,layer&&layer->wrapX);
            const int y=target(from.y,dy[d],map.start.height,layer&&layer->wrapY);
            if(x<r.x || x>=r.x+r.width || y<r.y || y>=r.y+r.height) continue;
        }
        if(!pass) throw Unsupported("Actor pass flags require collision service");
        result|=(pass(d)==FieldPass::open?1U:17U)<<d;
    }
    return result;
}
int fieldAutoCommand(unsigned flags,const FieldControlRandom& random) {
    if(flags>255 || ((flags>>4)&~flags&15)) throw Unsupported("Invalid automatic actor pass flags");
    if(!flags) return 0xb;
    unsigned count=0;for(unsigned d=0;d<4;++d) count+=(flags>>d)&1;
    if(!random) throw Unsupported("Automatic actor selection requires explicit RNG");
    int choice=random(count);
    if(choice<0 || unsigned(choice)>=count) throw Unsupported("Automatic actor RNG outside candidate count");
    for(unsigned d=0;d<4;++d) if(flags&(1U<<d))
        if(choice--==0) return int((flags&(16U<<d))?d|16:d);
    throw Unsupported("Automatic actor candidate selection failed");
}
void fieldAutoActorCommand(A& a,FieldActorAnimationState& clock,int command,const Bytes& c,const Bytes& types) {
    if((command>=0 && command<4) || (command>=0x10 && command<0x14) || command==0x90)
        fieldActorKeyboardCommand(a,clock,command,c,types);
    else if(command==0xb || command==0x45)
        fieldAppearanceCommand(a,command,c,types,[&](unsigned,int sequence,unsigned rate,bool preserve){clock.select(sequence,rate,preserve);},true);
    else throw Unsupported("Unsupported automatic actor command");
}
bool fieldAutoSelectsDirection(const A& a,int maximumFrequency) {
    return a[A::elapsed]>=a[A::duration] && (a[A::pattern]&~1)==2 &&
        (!movement(a[A::action]) || a[A::frequency]==maximumFrequency);
}
void fieldAutoStep(A& a,int maximumFrequency,const FieldAutoServices& s) {
    if(!s.eventActive || !s.command || !s.motor) throw Unsupported("Automatic actor requires event/command/motor owners");
    if(s.eventActive(a[A::id])) {
        if(!(movement(a[A::action]) && a[A::elapsed]<a[A::duration])) s.command(0x90);
    } else if(a[A::elapsed]>=a[A::duration]) {
        unsigned flags=0;
        if(fieldAutoSelectsDirection(a,maximumFrequency)) {
            if(!s.passFlags) throw Unsupported("Automatic actor requires pass-flag owner");
            flags=s.passFlags();
        }
        if(flags) {
            const int command=fieldAutoCommand(flags,s.random);
            if(!s.passiveHit) throw Unsupported("Automatic actor requires passive-hit owner");
            s.command(command);s.passiveHit(unsigned(a[A::facing]));
        } else s.command(a[A::pattern]==1?0x45:0xb);
    }
    s.motor();
}
}
