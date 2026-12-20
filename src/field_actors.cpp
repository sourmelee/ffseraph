#include "field_actors.h"
#include "field_motor.h"
#include <algorithm>

namespace seraph {
namespace {
using A=FieldActor;
int direction(int d) {
    constexpr int table[]{0,1,2,3,0,1,0,1}; // ELF0x797e0
    if(d<0 || d>=8) throw Unsupported("Field actor direction outside original table");
    return table[d];
}
std::int32_t packed(int layer,int x,int y,int z=0) {
    return std::int32_t(std::uint32_t(x)|(std::uint32_t(y)<<8)|
        (std::uint32_t(layer)<<20)|(std::uint32_t(z)<<16));
}
void clearEvent(A& a) {
    if(a[A::state]!=4) return;
    a[A::eventOwner]=-1;a[A::commandIndex]=a[A::commandCount]=0;
}
}
FieldActor initialFieldActor(const Bytes& c,unsigned slot) {
    if(slot>=64) throw Unsupported("Original field actor capacity exceeded");
    A a;a[A::id]=a[A::image]=a[A::eventIndex]=a[A::eventOwner]=-1;
    a[A::slot]=int(slot);a[A::idleAnime]=1;
    a[A::speed]=a[A::baseSpeed]=a[A::normalSpeed]=c.u8(0x35);
    a[A::frequency]=a[A::baseFrequency]=c.u8(0x41);
    a[A::alpha]=c.u8(0x59);a.words[11]=c.u8(0x49);a.words[10]=c.u8(0x51);
    a[A::pixelX]=a[A::pixelY]=16;a[A::flags]=0x443;
    a[A::moveDirection]=a[A::facing]=a[A::look]=1;
    return a;
}
void fieldAppearanceCommand(A& a,int cmd,const Bytes& c,const Bytes& types,const FieldActorAnimation& animation,bool nativeCurrentParameters) {
    if(cmd!=0xb && cmd!=0x45 && cmd!=0x91) throw Unsupported("Unsupported actor appearance command");
    A next=a;
    // ELF0x318d40: b=e4555123,45=e4555126,91=e4555129.
    const int action=cmd==0xb?3:cmd==0x45?6:9;
    const int facing=direction(a[A::look]);
    next[A::speed]=nativeCurrentParameters?(a[A::speed]==-1||a[A::speed]==-2?a[A::normalSpeed]:a[A::speed]):a[A::baseSpeed];next[A::elapsed]=0;
    next[A::previousAction]=a[A::action];next[A::action]=action;next[A::pose]=0;
    next[A::frequency]=nativeCurrentParameters?a[A::frequency]:a[A::baseFrequency];next[A::duration]=0;
    next[A::origin]=packed(a[A::layer],a[A::x],a[A::y],a[A::z]/32);
    next[A::moveDirection]=a[A::look];next[A::facing]=facing;
    if(!(a[A::flags]&0x100)) next[A::look]=facing;
    next[A::previousLook]=next[A::look];
    if(action==3 || action==6) {
        if(next[A::frequency]<0) throw Unsupported("Negative actor frequency");
        next[A::duration]=c.u8(0x42+std::size_t(next[A::frequency]));
    }
    if(!(a[A::flags]&0x200)) {
        int base=0,offset=0;
        if(action==9) base=a[A::hiddenAnime];
        else {
            if(a[A::animeType]<0 || unsigned(a[A::animeType])>=types.be16(0))
                throw Unsupported("Actor animation type outside table");
            if(next[A::look]<0 || next[A::look]>=4) throw Unsupported("Actor animation requires cardinal look");
            const auto row=std::size_t(a[A::animeType])*9;
            base=action==3 ? a[A::idleAnime]-(std::max(a[A::idleAnime]-1,0)%4) : types.u8(row+5);
            offset=types.u8(row+7+std::size_t(next[A::look]));
        }
        next[A::animeBase]=base;next[A::anime]=base+offset;
        if(next[A::anime]!=a[A::anime]) {
            if(!animation) throw Unsupported("Actor animation change requires a controller service");
            if(a.words[11]<0) throw Unsupported("Negative actor animation speed");
            animation(unsigned(a[A::slot]),next[A::anime],c.u8(0x4a+std::size_t(a.words[11])),(a[A::flags]&16)!=0);
        }
    }
    a=next;
}
void fieldActorAppear(A& a,const FieldActorServices& s) {
    if(a[A::state]!=2 && (!s.command || !s.random)) throw Unsupported("Actor appearance needs command and explicit RNG services");
    A next=a;next[A::flags]|=0x4c00;
    if(next[A::state]!=2) {
        clearEvent(next);next[A::state]=2;s.command(next,next[A::pattern]==1?0x45:0xb);
        next[A::elapsed]=s.random(next[A::duration]); // Includes Rand(0); never invent a stream.
        if(next[A::duration]<0 || next[A::elapsed]<0 ||
           (next[A::duration] ? next[A::elapsed]>=next[A::duration] : next[A::elapsed]!=0))
            throw Unsupported("Actor appearance RNG result outside original bound");
    }
    a=next;
}
void fieldActorHide(A& a,const FieldActorServices& s) {
    if(a[A::state]!=5 && !s.command) throw Unsupported("Actor hiding needs command service");
    A next=a;next[A::flags]&=~0x4c00;if(next[A::flags]&4) next[A::flags]|=0xc00;
    if(next[A::state]!=5) {clearEvent(next);next[A::state]=5;s.command(next,0x91);}
    a=next;
}
FieldActors::FieldActors(const Bytes& c,FieldResources& resources,FieldActorServices services)
    :resources_(resources),services_(std::move(services)) {
    for(unsigned i=0;i<64;++i) slots_[i]=initialFieldActor(c,i);
}
std::optional<std::size_t> FieldActors::find(int id) const {
    if(id==-1) return {};
    for(std::size_t i=0;i<64;++i) if(slots_[i][A::id]==id) return i;
    return {};
}
void FieldActors::sync(std::size_t i) {
    const auto& a=slots_[i];auto& target=resources_.palette.targets.actors[i];
    // SetPaletteChangeTarget reads enabled bit 0x800, including hidden actors.
    // Visibility (0x400) must not prevent a later original-palette restoration.
    target.eventId=a[A::id];target.active=(a[A::flags]&0x800)!=0;
}
bool FieldActors::setVisible(int eventId,bool visible) {
    const auto i=find(eventId);if(!i) return false;
    auto& flags=slots_[*i][A::flags];
    if(visible) flags|=0x400;else flags&=~0x400;
    sync(*i);return true;
}
bool FieldActors::setCollisionEnabled(int eventId,bool enabled) {
    const auto slot=find(eventId);if(!slot) return false;
    auto& flags=slots_[*slot][A::flags];
    flags=enabled?flags|0x40:flags&~0x40;return true;
}
std::optional<std::size_t> FieldActors::setScriptParameters(int eventId,std::uint32_t descriptor,
    const std::array<std::int32_t,8>& values) {
    // GetCharaOfEventID scans the raw table, including an indirect -1 match.
    const auto actor=std::find_if(slots_.begin(),slots_.end(),[&](const A& a){return a[A::id]==eventId;});
    if(actor==slots_.end())return {};
    auto& a=*actor;
    const auto mask=(descriptor>>8)&0x7ffU;
    a[A::flags]=std::int32_t((std::uint32_t(a[A::flags])&~mask)|((descriptor>>19)&mask));
    constexpr std::array<A::Word,8> fields{A::pattern,A::speed,A::frequency,A::look,A::animationSpeed,A::drawBias,A::animeType,A::alpha};
    for(unsigned i=0;i<fields.size();++i) {
        if(!(descriptor&(1U<<i)))continue;
        if(fields[i]==A::look) {
            if((a[A::flags]&0x100) && !(descriptor&0x10000U))continue;
            a[A::previousLook]=a[A::look];
        }
        a[fields[i]]=values[i];
    }
    const auto slot=std::size_t(actor-slots_.begin());
    sync(slot);
    return slot;
}
bool FieldActors::setOffset(int eventId,bool vertical,std::int32_t pixels) {
    const auto slot=find(eventId);if(!slot) return false;
    slots_[*slot][vertical?A::offsetY:A::offsetX]=pixels;return true;
}
void FieldActors::setSpeed(int eventId,unsigned packetSpeed,const Bytes& c,std::optional<int>& playerDuration) {
    if(packetSpeed>255) throw Unsupported("Actor speed is an unsigned packet byte");
    const auto i=find(eventId);if(!i) return;
    const int speed=packetSpeed==255 ? -1 : packetSpeed>=128 ? int(packetSpeed) :
        std::min(std::max(int(packetSpeed),int(c.u8(0x32))),int(c.u8(0x34))-1);
    auto duration=playerDuration;
    if(eventId==c.u8(11)) {
        if(packetSpeed==255) duration=c.u8(0x11e);
        else if(speed==-1) {if(!duration) throw Unsupported("Actor speed depends on uninitialized player animation duration");}
        else if(speed&128) duration=c.u8(0x11e +std::size_t(speed&15));
        else duration=c.u8(0x37+std::size_t(std::min(std::max(speed,int(c.u8(0x32))),int(c.u8(0x34))-1)));
    }
    slots_[*i][A::speed]=speed;playerDuration=duration;
}
void FieldActors::setPosition(int eventId,unsigned updateMask,const std::array<std::int32_t,5>& values,
    const FieldTileMap& map) {
    // This packet can indirectly name -1, which literally matches a free slot
    // in GetCharaOfEventID. Keep find()'s occupied-actor semantics unchanged.
    const auto actor=std::find_if(slots_.begin(),slots_.end(),[&](const A& a){return a[A::id]==eventId;});
    if(actor==slots_.end()) throw Unsupported(fieldMissingPositionActorBoundary);
    if(map.start.width<=0 || map.start.height<=0) throw Unsupported("Position script requires positive map dimensions");
    A next=*actor;
    std::array<std::int32_t,5> position{next[A::layer],next[A::x],next[A::y],next[A::moveDirection],next[A::z]/32};
    for(unsigned i=0;i<5;++i) if(updateMask&(1U<<i)) position[i]=values[i];
    const auto facing=direction(position[3]); // Validate before any actor mutation.
    position[1]=std::clamp<std::int32_t>(position[1],0,map.start.width-1);
    position[2]=std::clamp<std::int32_t>(position[2],0,map.start.height-1);
    const auto signedBits=[](std::uint32_t bits) {
        return bits<=0x7fffffffU ? std::int32_t(bits) : std::int32_t(std::int64_t(bits)-0x100000000LL);
    };
    next[A::pixelX]=signedBits((std::uint32_t(position[1])<<5)|16U);
    next[A::pixelY]=signedBits((std::uint32_t(position[2])<<5)|16U);
    next[A::layer]=position[0];next[A::x]=next[A::pixelX]/32;next[A::y]=next[A::pixelY]/32;
    next[A::z]=signedBits(std::uint32_t(position[4])<<5);
    next[A::origin]=signedBits(std::uint32_t(next[A::x])|(std::uint32_t(next[A::y])<<8)|
        (std::uint32_t(position[0])<<20)|(std::uint32_t(position[4])<<16));
    next[A::moveDirection]=position[3];next[A::facing]=facing;
    if(!(next[A::flags]&0x100)) {next[A::previousLook]=next[A::look];next[A::look]=facing;}
    *actor=next;
}
void FieldActors::setCharaPosition(std::size_t slot,int layer,int x,int y,int dir) {
    auto& actor=slots_.at(slot);
    const auto facing=direction(dir); // DAT_001797e0[dir]; validate before any mutation.
    const auto signedBits=[](std::uint32_t bits) {
        return bits<=0x7fffffffU ? std::int32_t(bits) : std::int32_t(std::int64_t(bits)-0x100000000LL);
    };
    A next=actor;
    next[A::pixelX]=signedBits((std::uint32_t(x)<<5)|16U);
    next[A::pixelY]=signedBits((std::uint32_t(y)<<5)|16U);
    next[A::layer]=layer;next[A::x]=next[A::pixelX]/32;next[A::y]=next[A::pixelY]/32;next[A::z]=0;
    next[A::origin]=packed(layer,next[A::x],next[A::y]); // CompressPosition(layer, x, y, 0, 0).
    next[A::moveDirection]=dir;next[A::facing]=facing;
    if(!(next[A::flags]&0x100)) {next[A::previousLook]=next[A::look];next[A::look]=facing;}
    actor=next;
}
void FieldActors::disposeImagesForMapInit() {
    resources_.disposeCharacterImages();
    for(auto& a:slots_) {a[A::image]=-1;a[A::flags]&=~0x8000;}
}
void FieldActors::resetForLoadMap(const Bytes& c) {
    for(unsigned i=0;i<64;++i) {slots_[i]=initialFieldActor(c,i);commands_[i].fill(0);sync(i);}
}
void FieldActors::initializePlayer(const Bytes& c,int layer,int x,int y,int dir) {
    if(!services_.command) throw Unsupported("InitPlayer requires command ownership");
    auto& a=slots_[0];a[A::id]=c.u8(11);
    a[A::speed]=a[A::baseSpeed]=a[A::normalSpeed]=c.u8(0x36);
    a[A::pixelX]=std::int32_t((std::uint32_t(x)<<5)|16U);
    a[A::pixelY]=std::int32_t((std::uint32_t(y)<<5)|16U);
    a[A::layer]=layer;a[A::x]=a[A::pixelX]/32;a[A::y]=a[A::pixelY]/32;a[A::z]=0;
    a[A::flags]|=0xc00;a[A::origin]=packed(layer,a[A::x],a[A::y]);
    a[A::moveDirection]=dir;a[A::facing]=direction(dir);
    if(!(a[A::flags]&0x100)) {a[A::previousLook]=a[A::look];a[A::look]=a[A::facing];}
    if(a[A::state]!=3) {clearEvent(a);a[A::state]=3;services_.command(a,0x90);}
    sync(0);
}
void FieldActors::setControlImage(int image,int palette,int animation) {
    auto& a=slots_[0];if(a[A::flags]&0x8000) return;
    resources_.setCharacterImage(0,image,palette);
    a[A::image]=resources_.palette.targets.actors[0].imageInfo;a[A::header40]=animation;
}
void FieldActors::setAppearanceImage(unsigned slot,int image,int palette) {
    resources_.setCharacterImage(int(slot),image,palette);
    slots_.at(slot)[A::image]=resources_.palette.targets.actors.at(slot).imageInfo;
}
void FieldActors::reloadImage(const FieldEvent& e) {
    const auto slot=find(e.id());
    if(e.header[7]!=0 || !slot) throw Unsupported("Reload character event has no retained actor");
    const int image=int(e.header[43])*256+e.header[44];
    if(image>=32768) throw Unsupported("Negative reload actor image ID");
    resources_.setCharacterImage(int(*slot),image,e.header[45]);
    slots_[*slot][A::image]=resources_.palette.targets.actors[*slot].imageInfo;
}
void FieldActors::restoreResumeActor(const FieldActor& actor,const std::array<std::int32_t,32>& commands,int image,int palette) {
    const auto slot=std::size_t(actor[A::slot]);
    auto& target=slots_.at(slot);
    if(target[A::id]!=actor[A::id]||target[A::eventIndex]!=actor[A::eventIndex])
        throw Unsupported("Field resume actor does not match the loaded map");
    if(image<0)resources_.releaseCharacterImage(int(slot));
    else resources_.setCharacterImage(int(slot),image,palette);
    target=actor;target[A::image]=resources_.palette.targets.actors[slot].imageInfo;
    commands_[slot]=commands;sync(slot);
}
std::optional<std::size_t> FieldActors::initialize(const FieldEvent& e,int index) {
    if(e.header[7]!=0) throw Unsupported("Actor initialization requires character event");
    if(e.id()==-1) throw Unsupported("Character event uses free-slot sentinel");
    auto free=std::find_if(slots_.begin(),slots_.end(),[](const A& a){return a[A::id]==-1;});
    if(free==slots_.end()) return {};
    if(!services_.command) throw Unsupported("Actor initialization requires command service");
    const auto i=std::size_t(free-slots_.begin());A a=*free;const auto& h=e.header;
    a[A::id]=e.id();a[A::eventIndex]=index;
    const int image=int(h[43])*256+h[44];
    if(image>=32768) throw Unsupported("Negative actor image ID");
    a[A::layer]=h[46];a[A::x]=int(h[57])+h[2];a[A::y]=int(h[58])+h[3];a[A::z]=0;
    a[A::pixelX]=a[A::x]*32|16;a[A::pixelY]=a[A::y]*32|16;
    a[A::origin]=packed(a[A::layer],a[A::x],a[A::y]);
    a[A::moveDirection]=h[54];a[A::facing]=direction(h[54]);
    if(!(a[A::flags]&0x100)) {a[A::previousLook]=a[A::look];a[A::look]=a[A::facing];}
    a[A::header40]=h[40];a[A::idleAnime]=h[41];a[A::hiddenAnime]=h[42];a[A::anime]=int(h[41])-a[A::look];
    a[A::speed]=a[A::normalSpeed]=a[A::baseSpeed]=h[56];a[A::pattern]=h[53];
    a[A::frequency]=a[A::baseFrequency]=h[59];a.words[11]=h[52];a.words[10]=h[51];
    a[A::elapsed]=0;a[A::animeType]=h[60];a[A::flags]=h[55]|((h[6]&3)<<6);
    if(a[A::flags]&4) a[A::flags]|=0xc00;
    resources_.setCharacterImage(int(i),image,h[45]);
    a[A::image]=resources_.palette.targets.actors[i].imageInfo;
    if(a[A::state]!=5) {clearEvent(a);a[A::state]=5;services_.command(a,0x91);}
    *free=a;sync(i);return i;
}
void FieldActors::update(const FieldEvent& e,bool appears) {
    if(e.header[7]!=0) return;
    const auto i=find(e.id());if(!i) throw Unsupported("Appearance event has no persistent actor");
    auto& a=slots_[*i];const bool previous=(a[A::flags]&0x4000)!=0;
    if(appears!=previous) {if(appears) fieldActorAppear(a,services_);else fieldActorHide(a,services_);}
    sync(*i);
}
void FieldActors::update(const std::vector<FieldEvent>& events,const FieldBanks& banks) {
    for(const auto& e:events) update(e,fieldEventAppears(e,banks));
}
std::vector<FieldCollisionActor> FieldActors::collision() const {
    std::vector<FieldCollisionActor> out;out.reserve(64);
    for(const auto& a:slots_) {
        FieldCollisionActor c;c.eventId=a[A::id];c.flags=a[A::id]==-1?0:std::uint32_t(a[A::flags]);
        c.cell={a[A::layer],a[A::x],a[A::y]};c.facing=unsigned(a[A::facing]);
        c.action=a[A::action];c.elapsed=a[A::elapsed];c.duration=a[A::duration];
        c.lookDirection=unsigned(a[A::look]);c.previousLookDirection=unsigned(a[A::previousLook]);
        if(a[A::action]!=2 && a[A::action]!=4) c.after=FieldCell{a[A::layer],a[A::origin]&255,(a[A::origin]>>8)&255};
        out.push_back(c);
    }
    return out;
}
std::vector<FieldCollisionActor> FieldActors::collision(const FieldTileMap& map,const std::array<std::vector<FieldChip>,2>& chips) const {
    auto out=collision();
    for(std::size_t i=0;i<out.size();++i) if(slots_[i][A::id]!=-1)
        out[i].after=fieldActorDestination(slots_[i],map,chips);
    return out;
}
}
