#include "field_motor.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace seraph {
namespace {
using A=FieldActor;
const FieldTileLayer& motorLayer(const FieldTileMap& map,int layer) {
    if(map.start.width<=0 || map.start.height<=0 || map.start.width>256 || map.start.height>256 ||
       layer<0 || std::size_t(layer)>=map.layers.size()) throw Unsupported("Invalid flat actor geometry");
    const auto& l=map.layers[std::size_t(layer)];
    if((map.retainLegacyWrapBoundary&&(l.wrapX || l.wrapY)) || !l.attributes.empty()) throw Unsupported(fieldWrapLegacyBoundary);
    return l;
}
FieldCell stepCell(const FieldTileMap& map,FieldCell cell,unsigned direction) {
    auto next=fieldAdjacentCell(map,cell,direction);
    next.x=std::clamp(next.x,0,map.start.width-1);
    next.y=std::clamp(next.y,0,map.start.height-1);
    return next;
}
int terrainLayer(const FieldTileMap& map,const std::array<std::vector<FieldChip>,2>& chips,FieldCell c,bool permitChange) {
    const auto flags=fieldCellCollision(map,chips,unsigned(c.layer),c.x,c.y).effects;
    const int layer=(flags&4)?0:(flags&8)?1:(flags&0x800)?2:c.layer;
    if(layer!=c.layer && (!permitChange || map.retainLegacyLayerBoundary))throw Unsupported(fieldLayerLegacyBoundary);
    if(std::size_t(layer)>=map.layers.size())throw Unsupported("Terrain selects an absent actor layer");
    return layer;
}
void direction(int d) {if(d<0 || d>=4) throw Unsupported("Actor motor requires cardinal direction");}
}
void FieldActorAnimationState::select(int id,unsigned rate16,bool preservePhase) {
    if(id<0 || rate16>255) throw Unsupported("Invalid field animation selection");
    sequence=id;if(!preservePhase) phase=0;rate=float(rate16)*0.0625f;
}
void FieldActorAnimationState::advance() {
    if(enabled) phase+=rate;
    if(!std::isfinite(phase)) throw Unsupported("Field animation phase exhausted");
}
int FieldActorAnimationState::tick() const {
    if(!std::isfinite(phase) || phase<0 || double(phase)>std::numeric_limits<int>::max())
        throw Unsupported("Field animation phase outside supported key range");
    return int(phase);
}
FieldCell fieldWalkDestination(const FieldTileMap& map,const std::array<std::vector<FieldChip>,2>& chips,FieldCell origin,unsigned direction) {
    motorLayer(map,origin.layer);
    auto destination=stepCell(map,origin,direction);
    destination.layer=terrainLayer(map,chips,destination,true);
    return destination;
}
FieldCell fieldActorDestination(const A& a,const FieldTileMap& map,const std::array<std::vector<FieldChip>,2>& chips) {
    FieldCell cell{a[A::layer],a[A::origin]&255,(a[A::origin]>>8)&255};
    if(a[A::action]==2)
        return fieldWalkDestination(map,chips,cell,unsigned(a[A::moveDirection]));
    motorLayer(map,a[A::layer]);
    if(a[A::action]==4) {
        const auto x=std::int64_t(cell.x)+a.words[35],y=std::int64_t(cell.y)+a.words[36];
        if(x<0 || y<0 || x>=map.start.width || y>=map.start.height)
            throw Unsupported("Actor jump destination outside map");
        cell.x=int(x);cell.y=int(y);
        terrainLayer(map,chips,cell,false);
    }
    return cell;
}
bool fieldActorMotor(A& a,FieldActorAnimationState& controller,const FieldTileMap& map,
    const std::array<std::vector<FieldChip>,2>& chips,const Bytes& types,bool safeShortWalk) {
    const auto& layer=motorLayer(map,a[A::layer]);
    if(a[A::action]<0 || a[A::action]>9)
        throw Unsupported("Non-flat actor action not implemented");
    if(a[A::elapsed]<0 || a[A::elapsed]==std::numeric_limits<int>::max() || a[A::duration]<0)
        throw Unsupported("Actor motor clock outside supported range");
    A next=a;auto animation=controller;++next[A::elapsed];
    // At one or two ticks per tile, repeating the last interpolation delta can
    // cross the next tile's boundary. A blocked input may leave the old walk
    // selected. Advance its clock and animation without moving past the endpoint.
    const bool finishedShortWalk=safeShortWalk&&a[A::action]==2&&a[A::elapsed]>=a[A::duration]&&a[A::duration]<=2;
    if((next[A::action]==2&&!finishedShortWalk)||next[A::action]==4) {
        const bool walking=next[A::action]==2;
        const auto step=walking?fieldWalkOffset(unsigned(next[A::moveDirection])):
            std::array<int,2>{next.words[35],next.words[36]};
        const auto t=std::min(next[A::elapsed],next[A::duration]);
        const auto previous=std::min(std::max(t-1,0),next[A::duration]-1);
        const auto axis=[&](int pixel,int move,int size,bool wrap) {
            const auto delta=[&](int time){return next[A::duration]?std::int64_t(time)*move*32/next[A::duration]:0;};
            const auto position=std::int64_t(pixel)-delta(previous)+delta(t);
            const std::int64_t extent=size*32;
            int out=int(wrap?(position+extent)%extent:std::clamp(position,std::int64_t(16),extent-16));
            if(t==next[A::duration]) out=(out&~31)|16;
            return out;
        };
        next[A::pixelX]=axis(next[A::pixelX],step[0],map.start.width,layer.wrapX);
        next[A::pixelY]=axis(next[A::pixelY],step[1],map.start.height,layer.wrapY);
    }
    if(next[A::action]==4) {
        const int t=std::min(next[A::elapsed],next[A::duration]),previous=std::min(std::max(t-1,0),next[A::duration]-1);
        const auto height=[&](int elapsed){
            const int displacement=next[A::duration]
                ?fieldCalculate(fieldCalculate(fieldCalculate(a.words[8],3,32),3,elapsed),4,next[A::duration]):0;
            return fieldCalculate(displacement,1,fieldParabola(a.words[9],elapsed,next[A::duration]));
        };
        next[A::z]=fieldCalculate(fieldCalculate(a[A::z],2,height(previous)),1,height(t));
        if(t==next[A::duration])next[A::z]=(next[A::z]>=0?next[A::z]:fieldCalculate(next[A::z],1,31))&~31;
        // MoveCharaActionOfJump (libjniproxy_c.c 104525): the look turns in quarter steps as
        // word 37 (turn total - 8) is spread over the duration.
        const int d=next[A::duration];
        const int now=d?int(std::int64_t(next.words[37])*t/d):0,before=d?int(std::int64_t(next.words[37])*previous/d):0;
        if(now!=before) {
            static constexpr int sides[4][2]{{2,3},{3,2},{1,0},{0,1}}; // DAT_001798c0
            const int side=now!=0&&now>=0?1:0,old=next[A::look];int look=old;
            for(int n=std::abs(now-before);n>0;--n) {
                if(look<0||look>3)throw Unsupported("Jump turn requires a cardinal look");
                look=sides[look][side];
            }
            if(!(next[A::flags]&0x100)) {next[A::look]=look;next[A::previousLook]=old;}
        }
    }
    if(next[A::action]==7||next[A::action]==8) {
        // MoveCharaAction (libjniproxy.so_new.c:115950): one cell of height over the duration,
        // action 7 up, action 8 down.
        const int d=next[A::duration],t=std::min(next[A::elapsed],d),previous=std::min(std::max(t-1,0),d-1);
        const int now=d?(t<<5)/d:0,before=d?(previous<<5)/d:0;
        next[A::z]=fieldCalculate(a[A::z],1,next[A::action]==7?now-before:before-now);
    }
    next[A::x]=next[A::pixelX]/32;next[A::y]=next[A::pixelY]/32;
    next[A::layer]=terrainLayer(map,chips,{next[A::layer],next[A::x],next[A::y]},next[A::action]!=4);
    if(next[A::previousLook]!=next[A::look]) {
        constexpr int kind[]{0,1,2,1,1,4,3,2,2,5};
        int offset=0;
        const auto type=kind[next[A::action]];
        if(type>=1 && type<=3) {
            direction(next[A::look]);
            if(next[A::animeType]<0 || next[A::animeType]>=types.be16(0)) throw Unsupported("Unknown actor animation type");
            offset=types.u8(std::size_t(next[A::animeType])*9+7+next[A::look]);
        } else if(type==4) offset=next[A::pose];
        next[A::anime]=next[A::animeBase]+offset;next[A::previousLook]=next[A::look];
        if(!(next[A::flags]&0x200)) animation.sequence=next[A::anime]; // Direction changes preserve phase/rate.
    }
    if(next[A::flags]&2) animation.advance();
    a=next;controller=animation;return a[A::elapsed]<a[A::duration];
}
int fieldParabola(int amplitude,int tick,int duration) {
    if(!duration) return -1;
    const int curved=fieldCalculate(fieldCalculate(fieldCalculate(fieldCalculate(amplitude,3,tick),3,tick),3,-4),4,duration);
    const int line=fieldCalculate(fieldCalculate(amplitude,3,tick),3,4);
    return fieldCalculate(fieldCalculate(curved,1,line),4,duration);
}
namespace {
// FieldClass command table (libjniproxy.so 0x418d40, 68 rows): command and the low 12 bits of its
// word. Bits 0..3 are the action kind (2 walk, 4 jump, 7 / 8 altitude up / down, 1 turn); bits 4..11
// select CommandToMoveDir's case.
struct FieldCommandRow {int command,word;};
constexpr FieldCommandRow fieldCommandRows[]{
    {0x0,0x002},{0x1,0x012},{0x2,0x022},{0x3,0x032},{0x4,0x042},{0x5,0x052},{0x6,0x062},{0x7,0x072},
    {0x8,0x102},{0x9,0x112},{0xa,0x122},{0xb,0x123},{0xc,0x127},{0xd,0x128},{0x10,0x001},{0x11,0x011},
    {0x12,0x021},{0x13,0x031},{0x14,0x081},{0x15,0x091},{0x16,0x081},{0x17,0x091},{0x18,0x081},{0x19,0x091},
    {0x1a,0x0e1},{0x1b,0x0f1},{0x1c,0x101},{0x1d,0x111},{0x20,0x120},{0x21,0x120},{0x22,0x120},{0x23,0x120},
    {0x24,0x120},{0x25,0x120},{0x26,0x120},{0x27,0x120},{0x28,0x120},{0x29,0x120},{0x2a,0x120},{0x2b,0x120},
    {0x2c,0x120},{0x2d,0x120},{0x30,0x124},{0x31,0x120},{0x32,0x124},{0x33,0x120},{0x40,0x005},{0x41,0x005},
    {0x42,0x005},{0x43,0x005},{0x44,0x005},{0x45,0x126},{0x80,0x120},{0x81,0x120},{0x82,0x120},{0x83,0x120},
    {0x84,0x120},{0x85,0x120},{0x86,0x120},{0x87,0x120},{0x88,0x120},{0x89,0x120},{0x8a,0x120},{0x8b,0x120},
    {0x8c,0x120},{0x8d,0x120},{0x90,0x121},{0x91,0x129}};
std::optional<int> fieldCommandWord(int command) {
    for(const auto& row:fieldCommandRows)if(row.command==command)return row.word;
    return std::nullopt;
}
// FieldClass::CommandToMoveDir(int, int, int, int) (libjniproxy_c.c 105716). `from` is the running
// cell; toward / away read the controlled actor's cell (FieldClass+0x9a68 words 3 / 4).
int fieldCommandToMoveDir(int direction,FieldCell from,int command,const std::optional<FieldCell>& player) {
    if(direction<0||direction>7)throw Unsupported("Jump lookahead requires an original direction");
    static constexpr int cardinal[8]{0,1,2,3,0,1,0,1};      // DAT_001797e0
    static constexpr int sides[4][2]{{2,3},{3,2},{1,0},{0,1}}; // DAT_001798c0
    const auto word=fieldCommandWord(command);if(!word)return 0; // No row: the default returns 0.
    const int select=*word&0xff0,c=cardinal[direction];
    switch(select) {
    case 0x080:return sides[c][0];
    case 0x090:return sides[c][1];
    case 0x0a0:case 0x0b0:return c^1;
    case 0x0c0:case 0x0d0:return c;
    case 0x0e0:case 0x0f0:
        // Cases 6 / 7 draw GameClass::Rand, and the original repeats this lookahead outside the jump start.
        throw Unsupported("Jump destination needs native moving/turning queue evaluation");
    case 0x100:case 0x110: {
        if(!player)throw Unsupported("Jump lookahead toward / away needs the controlled actor");
        const int toward=int(fieldDirectionToward(from,*player));
        return select==0x110?toward^1:toward;
    }
    case 0x120:return direction;
    default:return select>>4; // Rows below 0x80: absolute direction.
    }
}
}
FieldJumpDestination fieldJumpDestination(const A& a,const std::array<std::int32_t,32>& queue,int cursor,
    const FieldTileMap& map,const std::array<std::vector<FieldChip>,2>& chips,const Bytes& constants,
    const std::optional<FieldCell>& player) {
    // FieldClass::GetAfterPositionOfJump (libjniproxy_c.c 106081): every row passes through
    // CommandToMoveDir with the running direction (from the actor's move direction); walk rows
    // step in it, altitude rows clamp, the turn total is not part of the cell.
    if(cursor<0 || cursor>a[A::commandCount] || a[A::commandCount]>32)
        throw Unsupported("Jump destination needs native moving/turning queue evaluation");
    motorLayer(map,a[A::layer]);
    FieldCell destination{a[A::layer],a[A::x],a[A::y]};
    const int startAltitude=(a[A::z]/32)&15; // GetAfterPosition unpacks the saved origin's Z nibble.
    int altitude=startAltitude,direction=a[A::moveDirection],turn=8;
    for(int i=cursor;i<a[A::commandCount];++i){
        const auto next=queue.at(std::size_t(i));if((std::uint32_t(next)&~2U)==0x31)break;
        direction=fieldCommandToMoveDir(direction,destination,next,player);
        // GetCommandTurnCount (DAT_00418f7c): 0x14..0x19 add -1, 1, -2, 2, -4, 4; the total stays in 0..16.
        static constexpr int turns[6]{-1,1,-2,2,-4,4};
        turn=std::min(std::max((next>=0x14&&next<=0x19?turns[next-0x14]:0)+turn,0),16);
        const auto word=fieldCommandWord(next);if(!word)continue;
        const int kind=*word&15;
        if(kind==2) {
            destination=stepCell(map,destination,unsigned(direction));
            terrainLayer(map,chips,destination,false);
        }else if(kind==7) {
            altitude=std::min(altitude+1,int(constants.u8(0x5b))-1);
        }else if(kind==8) {
            altitude=std::max(altitude-1,0);
        }
    }
    return {destination,(altitude&15)-startAltitude,turn};
}
bool fieldJumpCommandRow(int command) {return fieldCommandWord(command).has_value();}
void fieldActorJumpCommand(A& a,FieldActorAnimationState& clock,int cmd,FieldJumpDestination destination,const Bytes& c,const Bytes& types) {
    if(cmd!=0x30 && cmd!=0x32) throw Unsupported("Unknown jump start command");
    A next=a;auto animation=clock;fieldActorKeyboardCommand(next,animation,0x90,c,types);
    next[A::action]=4;next[A::duration]=fieldWalkDuration(c,next[A::speed]);
    next.words[8]=destination.altitudeDelta;next.words[37]=(destination.turn&15)-8; // CompressToTurnCount - 8.
    next.words[35]=destination.cell.x-a[A::x];next.words[36]=destination.cell.y-a[A::y];
    next.words[9]=cmd==0x32?0:c.u8(0x5a);
    a=next;clock=animation;
}
void fieldActorFlyCommand(A& a,FieldActorAnimationState& animation,int command,const Bytes& c,const Bytes& types) {
    // SetCharaCommand rows 0x0c / 0x0d (ELF 0x318d40: e4555127 / e4555128): actions 7 / 8, the
    // direction, pose, frequency, alpha and flag fields of the pause row 0x0b. SetCharaAction
    // (c:117762) gives actions 2, 4, 7 and 8 the walking duration and the walking animation kind.
    if(command!=0xc && command!=0xd) throw Unsupported("Unsupported actor fly command");
    A next=a;
    if(std::uint32_t(next[A::speed])>=0xfffffffeU) next[A::speed]=next[A::normalSpeed];
    next[A::elapsed]=0;next[A::duration]=fieldWalkDuration(c,next[A::speed]);
    next[A::previousAction]=a[A::action];next[A::action]=command==0xc?7:8;next[A::pose]=0;
    next[A::origin]=std::int32_t(std::uint32_t(a[A::x])|(std::uint32_t(a[A::y])<<8)|
        (std::uint32_t(a[A::z]/32)<<16)|(std::uint32_t(a[A::layer])<<20));
    direction(a[A::look]);const int facing=a[A::look];
    next[A::moveDirection]=a[A::look];next[A::facing]=facing;
    if(!(a[A::flags]&0x100)) next[A::look]=facing;
    next[A::previousLook]=next[A::look];
    if(!(a[A::flags]&0x200)) {
        if(a[A::animeType]<0 || a[A::animeType]>=types.be16(0)) throw Unsupported("Unknown fly animation type");
        const auto row=std::size_t(a[A::animeType])*9;
        next[A::animeBase]=types.u8(row+4);next[A::anime]=next[A::animeBase]+types.u8(row+7+next[A::look]);
        if(next[A::anime]!=a[A::anime]) {
            if(a.words[11]<0) throw Unsupported("Negative actor animation speed");
            animation.select(next[A::anime],c.u8(0x4a+std::size_t(a.words[11])),(a[A::flags]&16)!=0);
        }
    }
    a=next;
}
void fieldActorKeyboardCommand(A& a,FieldActorAnimationState& animation,int command,const Bytes& c,const Bytes& types) {
    FieldControlActor control{a[A::elapsed],a[A::duration],a[A::action],a[A::speed],a[A::normalSpeed],unsigned(a[A::look])};
    const auto scalar=fieldKeyboardAction(control,command,c);
    A next=a;
    next[A::speed]=scalar.speed;next[A::elapsed]=0;next[A::duration]=scalar.duration;
    next[A::previousAction]=a[A::action];next[A::action]=scalar.action;next[A::pose]=0;
    next[A::origin]=std::int32_t(std::uint32_t(a[A::x])|(std::uint32_t(a[A::y])<<8)|
        (std::uint32_t(a[A::z]/32)<<16)|(std::uint32_t(a[A::layer])<<20));
    next[A::moveDirection]=int(scalar.facing);next[A::facing]=int(scalar.facing);
    if(!(a[A::flags]&0x100)) next[A::look]=int(scalar.facing);
    next[A::previousLook]=next[A::look];
    // These command rows preserve current speed/frequency (unlike appearance rows).
    if(!(a[A::flags]&0x200)) {
        direction(next[A::look]);
        if(a[A::animeType]<0 || a[A::animeType]>=types.be16(0)) throw Unsupported("Unknown keyboard animation type");
        const auto row=std::size_t(a[A::animeType])*9;
        const int base=scalar.action==2 ? types.u8(row+4) : a[A::idleAnime]-std::max(a[A::idleAnime]-1,0)%4;
        next[A::animeBase]=base;next[A::anime]=base+types.u8(row+7+next[A::look]);
        if(next[A::anime]!=a[A::anime]) animation.select(next[A::anime],c.u8(0x4a+std::size_t(a.words[11])),(a[A::flags]&16)!=0);
    }
    a=next;
}
}
