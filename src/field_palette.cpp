#include "field_palette.h"
#include <cmath>
#include <algorithm>

namespace seraph {
void PaletteControllers::setReferences(int id,int n) {textures_.at(std::size_t(id)).references=n;}
namespace {
std::size_t paletteId(int id) {
    if(id<0 || id>=512) throw Unsupported("Palette controller outside original 512 slots");
    return std::size_t(id);
}
std::int32_t wrap(std::uint32_t n) {
    return n<=0x7fffffffU ? std::int32_t(n) : std::int32_t(std::int64_t(n)-0x100000000LL);
}
}
const PaletteController& PaletteControllers::controller(int id) const { return controllers_[paletteId(id)]; }
const PaletteTexture& PaletteControllers::texture(int id) const { return textures_[paletteId(id)]; }
void PaletteControllers::resetWork(int id) { controllers_[paletteId(id)]={}; }
void PaletteControllers::resetEvent(int id) {
    auto& c=controllers_[paletteId(id)];c.eventMode=0;c.elapsed=0;c.duration=0;c.reverse=false;c.eventLoops=0;c.staticAttackFlash=false;c.staticDisappearance=false;c.scriptFade=false;c.magicRotate=false;c.statusRotate=false;c.statusColor=false;
}
void PaletteControllers::disposeImage(int id) { const auto i=paletteId(id);textures_[i]={};controllers_[i]={}; }
void PaletteControllers::loadImage(int id,bool valid,int references) {
    if(references<0) throw Unsupported("Negative texture reference count");
    disposeImage(id);auto& t=textures_[paletteId(id)];t.valid=valid;t.references=references;
}
void PaletteControllers::replaceTexture(int id,bool valid,int references) {
    if(references<0) throw Unsupported("Negative texture reference count");
    auto& t=textures_[paletteId(id)];t.valid=valid;t.references=references;
}
void PaletteControllers::releaseTexture(int id) {textures_[paletteId(id)]={};}
void PaletteControllers::setOriginal(int id) {
    const auto i=paletteId(id);
    if(textures_[i].valid) {textures_[i].color={};controllers_[i]={};}
}
void PaletteControllers::setChange(int id,int mode,const std::array<std::uint8_t,4>& rgba,
    std::int32_t duration,std::int32_t loops,bool forward) {
    const auto i=paletteId(id);auto& t=textures_[i];auto& c=controllers_[i];
    if(!t.valid) return; // No flags or target colors change for a missing image.
    if((mode>=0 && mode<=4) || mode==7) {
        c.target.blend=0xbe2;
        for(std::size_t n=0;n<4;++n) c.target.multiply[n]=float(rgba[n])/255.0f;
        c.target.add=mode==7 ? c.target.multiply : std::array<float,4>{0,0,0,1};
    } else if(mode==-1) { c.target={};forward=true; }
    // Unrecognized modes retain the old target, but still apply the timing path.
    if(duration<1) t.color=c.target; // Does not cancel previous activity.
    else {
        c.flags|=1;c.elapsed=0;c.duration=duration;c.loops=loops;c.reverse=!forward;
    }
}
bool PaletteControllers::changing(int id) const { return (controller(id).flags&5)==1; }
void PaletteControllers::setStaticAttackFlash(int id) {
    auto& c=controllers_[paletteId(id)];const PaletteColor neutral;
    if((c.flags&1U) || c.target.blend!=neutral.blend || c.target.multiply!=neutral.multiply || c.target.add!=neutral.add)
        throw Unsupported("Static attack flash requires its original neutral base palette");
    c.eventMode=2;c.elapsed=0;c.duration=1;c.reverse=false;c.eventLoops=0;c.staticAttackFlash=true;
    c.staticDisappearance=false;c.scriptFade=false;c.magicRotate=false;c.statusRotate=false;c.statusColor=false;c.eventEnd={0xbe2,{1,1,1,1},{1,1,1,1}};
}
void PaletteControllers::setStaticDisappearance(int id){
    const auto i=paletteId(id);auto& c=controllers_[i];const PaletteColor neutral;
    if((c.flags&1U)||c.target.blend!=neutral.blend||c.target.multiply!=neutral.multiply||c.target.add!=neutral.add)
        throw Unsupported("Static disappearance requires its original neutral change work");
    if(textures_[i].valid){c.eventStart={0x2100,{1,64.f/255,1,1},{64.f/255,32.f/255,64.f/255,1}};textures_[i].color=c.eventStart;textures_[i].color.blend=0xbe2;textures_[i].color.staticDisappearance=true;}
    c.eventEnd={0xbe2,{1,0,1,0},{1,0,1,1}};c.eventMode=1;c.elapsed=0;c.duration=20;c.reverse=false;c.eventLoops=0;
    c.staticAttackFlash=false;c.staticDisappearance=true;c.scriptFade=false;c.magicRotate=false;c.statusRotate=false;c.statusColor=false;
}
void PaletteControllers::setEventFade(int id,std::uint32_t rgba,int strength,int duration,bool reverse,int delay){
    auto& c=controllers_[paletteId(id)];c.eventEnd.blend=0xbe2;const float scale=float(strength)/255.f;
    for(unsigned k=0;k<3;++k){const float channel=float((rgba>>(24-8*k))&255U)/255.f;
        c.eventEnd.multiply[k]=std::min(1.f,std::fmaf(scale,channel,1.f)*0.5f);c.eventEnd.add[k]=channel*0.4f;}
    c.eventEnd.multiply[3]=float(rgba&255U)/255.f;c.eventEnd.add[3]=1;
    c.eventMode=1;c.elapsed=0;c.duration=duration;c.reverse=reverse;c.eventLoops=delay;
    c.scriptFade=true;c.staticAttackFlash=false;c.staticDisappearance=false;c.magicRotate=false;c.statusRotate=false;c.statusColor=false;
}
void PaletteControllers::setEnemyReturnFade(int id) {
    // EneActionReturn uses SetPaletteEventAll with a transparent white
    // multiplier and black additive color, then reverses toward the base.
    auto& c=controllers_[paletteId(id)];
    c.eventEnd={0xbe2,{1,1,1,0},{0,0,0,1}};
    c.eventMode=1;c.elapsed=0;c.duration=20;c.reverse=true;c.eventLoops=0;
    c.scriptFade=true;c.staticAttackFlash=false;c.staticDisappearance=false;
    c.magicRotate=false;c.statusRotate=false;c.statusColor=false;
}
void PaletteControllers::setMagicTargetRotate(int id,std::uint32_t rgba,int delay){
    const auto i=paletteId(id);
    // CreatePaletteFade(texture,0,rgba,255) changes only the texture's blend
    // and multiply words. SetPaletteEvent then installs its separate end work.
    if(textures_[i].valid){auto& color=textures_[i].color;color.blend=0xbe2;color.eventBlend=true;color.staticDisappearance=false;
        for(unsigned k=0;k<4;++k)color.multiply[k]=float((rgba>>(24-8*k))&255U)/255.f;}
    setEventFade(id,rgba,255,8,true,delay);auto& c=controllers_[i];
    c.eventMode=2;c.scriptFade=false;c.magicRotate=true;
}
void PaletteControllers::setStatusFactorRotate(int id,std::uint32_t rgba){
    setEventFade(id,rgba,160,6,false,0);auto& c=controllers_[paletteId(id)];
    c.eventMode=2;c.scriptFade=false;c.statusRotate=true;
}
void PaletteControllers::setScriptTargetFade(int id,std::uint32_t rgba){
    const auto i=paletteId(id);auto& t=textures_[i];if(!t.valid)return;const float remaining=float(128)/-255.f+1.f;
    t.color.blend=0xbe2;t.color.eventBlend=true;for(unsigned k=0;k<4;++k){const float channel=float((rgba>>(24-8*k))&255U)/255.f;t.color.multiply[k]=std::fma(1.f-channel,remaining,channel);}controllers_[i].statusColor=true;
}
void PaletteControllers::setStatusRegenRotate(int id){
    setEventFade(id,0xff0000ffU,96,6,false,0);auto& c=controllers_[paletteId(id)];
    c.eventMode=2;c.scriptFade=false;c.statusRotate=true;
}
void PaletteControllers::setStatusSapRotate(int id){
    setEventFade(id,0x008000ffU,96,6,false,0);auto& c=controllers_[paletteId(id)];c.eventMode=2;c.scriptFade=false;c.statusRotate=true;
}
void PaletteControllers::setStatusStateRotate(int id,std::uint32_t rgba){
    setEventFade(id,rgba,96,6,false,0);auto& c=controllers_[paletteId(id)];c.eventMode=2;c.scriptFade=false;c.statusRotate=true;
}
void PaletteControllers::setStatusReflectRotate(int id){
    setEventFade(id,0x00ff00ffU,96,6,false,0);auto& c=controllers_[paletteId(id)];c.eventMode=2;c.scriptFade=false;c.statusRotate=true;
}
void PaletteControllers::setStatusStopColor(int id){
    const auto i=paletteId(id);if(!textures_[i].valid)return;auto& c=controllers_[i];
    c.eventEnd.blend=0xbe2;c.eventStart.multiply={1,1,1,1};c.eventStart.add={128.f/255,128.f/255,128.f/255,1};
    textures_[i].color=c.eventStart;textures_[i].color.blend=0xbe2;textures_[i].color.eventBlend=true;c.statusColor=true;
}
void PaletteControllers::setStatusStoneColor(int id){
    const auto i=paletteId(id);if(!textures_[i].valid)return;auto& c=controllers_[i];
    c.eventEnd.blend=0xbe2;c.eventStart.multiply={112.f/255,112.f/255,112.f/255,1};
    c.eventStart.add={154.f/255,154.f/255,154.f/255,1};
    textures_[i].color=c.eventStart;textures_[i].color.blend=0xbe2;textures_[i].color.eventBlend=true;c.statusColor=true;
}
void PaletteControllers::setStatusGradualStoneColor(int id,int count){
    const auto word=[](std::int64_t n){const auto u=std::uint32_t(n);return int(u<=INT32_MAX?std::int64_t(u):std::int64_t(u)-0x100000000LL);};
    const int shade=word(std::int64_t(count)*96)/20;
    const int add=word(std::int64_t(shade)*154+0x2680)/255;
    const int mul=word(std::int64_t(word(191LL-shade))*143)/255+112;
    const auto pack=[](int value){const auto u=std::uint32_t(value);return (u<<24)|(u<<16)|(u<<8)|255U;};
    const auto i=paletteId(id);if(!textures_[i].valid)return;auto& c=controllers_[i];
    c.eventEnd.blend=0xbe2;const auto m=pack(mul),a=pack(add);
    for(unsigned k=0;k<4;++k){c.eventStart.multiply[k]=float((m>>(24-8*k))&255U)/255.f;c.eventStart.add[k]=float((a>>(24-8*k))&255U)/255.f;}
    textures_[i].color=c.eventStart;textures_[i].color.blend=0xbe2;textures_[i].color.eventBlend=true;c.statusColor=true;
}
void PaletteControllers::setStatusAilmentFade(int id,std::uint32_t rgba){
    const auto i=paletteId(id);auto& texture=textures_[i];if(!texture.valid)return;
    const float remaining=float(64)/-255.f+1.f;texture.color.blend=0xbe2;texture.color.eventBlend=true;
    for(unsigned k=0;k<4;++k){const float channel=float((rgba>>(24-8*k))&255U)/255.f;texture.color.multiply[k]=std::fma(1.f-channel,remaining,channel);}
    controllers_[i].statusColor=true;
}
std::int32_t PaletteControllers::time(int id) const {
    const auto& c=controller(id);
    if(!(c.flags&1) || c.loops==0) return 0;
    return wrap(std::uint32_t(c.duration)-std::uint32_t(c.elapsed)+std::uint32_t(c.duration)*std::uint32_t(c.loops));
}
void PaletteControllers::pause(int id) { controllers_[paletteId(id)].flags|=4; }
void PaletteControllers::restart(int id) { controllers_[paletteId(id)].flags&=~4U; }
void PaletteControllers::resetChange(int id) {
    auto& c=controllers_[paletteId(id)];
    if(c.flags&1) {c.flags&=~4U;c.loops=1;c.elapsed=wrap(std::uint32_t(c.duration)-1U);}
}
void PaletteControllers::sync() {
    for(std::size_t i=0;i<controllers_.size();++i) {
        auto& c=controllers_[i];auto& t=textures_[i];
        if((c.flags&5)!=1 || !t.valid) continue;
        c.elapsed=wrap(std::uint32_t(c.elapsed)+1U);
        if(c.elapsed<c.duration) continue;
        const auto remaining=wrap(std::uint32_t(c.loops)-1U);
        if(remaining==0) {
            c.flags&=~1U;
            if(!c.reverse) t.color=c.target;
            // Original keeps the old elapsed/duration/loop counters here.
        } else {
            c.elapsed=0;c.reverse=!c.reverse;
            if(c.loops!=0) c.loops=remaining; // Zero loops is endless.
        }
    }
}
void PaletteControllers::exec() {
    // PaletteExec tests +4, independently of the change flag tested by Sync.
    // All slots are visited, including slots with no current texture owner.
    for(const auto& c:controllers_)if(c.eventMode!=0 &&
        !c.scriptFade && !c.magicRotate && !c.statusRotate &&
        ((!c.staticAttackFlash || c.eventMode!=2 || c.duration!=1 || c.elapsed<0 || c.elapsed>1) &&
         (!c.staticDisappearance || c.eventMode!=1 || c.duration!=20 || c.elapsed<0 || c.elapsed>20) || c.eventLoops!=0 || (c.flags&1U)))
        throw Unsupported("PaletteExec active event mode requires original palette effect execution");
    for(std::size_t i=0;i<controllers_.size();++i){auto& c=controllers_[i];if(!c.eventMode)continue;
        if(c.magicRotate||c.statusRotate){
            const int duration=c.statusRotate?6:8;
            if(c.eventMode!=2||c.duration!=duration||c.elapsed<0||c.elapsed>duration)
                throw Unsupported("Target spell palette requires its original event2 timing");
            if(c.eventLoops>0){--c.eventLoops;continue;}
            const int progress=c.reverse?255-(c.elapsed*255)/c.duration:(c.elapsed*255)/c.duration;
            const float amount=float(progress)/255.f;
            if(textures_[i].valid){auto& color=textures_[i].color;color.blend=0xbe2;color.eventBlend=true;
                for(unsigned k=0;k<4;++k){color.multiply[k]=std::fma(c.eventEnd.multiply[k]-c.eventStart.multiply[k],amount,c.eventStart.multiply[k]);color.add[k]=std::fma(c.eventEnd.add[k]-c.eventStart.add[k],amount,c.eventStart.add[k]);}}
            const auto old=c.elapsed++;if(old>=c.duration){c.elapsed=0;c.reverse=!c.reverse;}
            continue;
        }
        if(c.scriptFade){
            if(c.eventLoops>0){--c.eventLoops;continue;}
            const int progress=c.duration<1?255:(c.reverse?255-(c.elapsed*255)/c.duration:(c.elapsed*255)/c.duration);
            const float amount=float(progress)/255.f;
            if(textures_[i].valid){auto& color=textures_[i].color;color.blend=0xbe2;color.eventBlend=true;
                for(unsigned k=0;k<4;++k){color.multiply[k]=std::fma(c.eventEnd.multiply[k]-c.eventStart.multiply[k],amount,c.eventStart.multiply[k]);color.add[k]=std::fma(c.eventEnd.add[k]-c.eventStart.add[k],amount,c.eventStart.add[k]);}}
            if(c.duration>0){const auto old=c.elapsed++;if(old>=c.duration){c.eventMode=0;c.elapsed=0;c.duration=0;c.reverse=false;c.eventLoops=0;c.scriptFade=false;}}
            continue;
        }
        if(c.staticDisappearance){
            const float amount=float((c.elapsed*255)/c.duration)/255.f;
            if(textures_[i].valid){auto& color=textures_[i].color;color.blend=0xbe2;color.staticDisappearance=true;
                for(unsigned k=0;k<4;++k){color.multiply[k]=std::fma(c.eventEnd.multiply[k]-c.eventStart.multiply[k],amount,c.eventStart.multiply[k]);color.add[k]=std::fma(c.eventEnd.add[k]-c.eventStart.add[k],amount,c.eventStart.add[k]);}}
            const auto old=c.elapsed++;if(old>=c.duration){c.eventMode=0;c.elapsed=0;c.duration=0;c.reverse=false;c.eventLoops=0;}continue;
        }
        const float amount=float(c.reverse?1-c.elapsed:c.elapsed);
        if(textures_[i].valid)textures_[i].color={0xbe2,{1,1,1,1},{amount,amount,amount,1}};
        const auto old=c.elapsed++;if(old>=c.duration){c.elapsed=0;c.reverse=!c.reverse;}
    }
}
std::bitset<512> FieldPaletteTargets::select(int kind,int maskOrEvent,const PaletteControllers& palettes) const {
    std::bitset<512> out;
    auto actor=[&](const FieldPaletteActor& a) {
        if(!a.active || a.imageInfo==-1) return;
        if(a.imageInfo<0 || a.imageInfo>=64) throw Unsupported("Field character image slot outside original registry");
        out.set(std::size_t(a.imageInfo+44));
    };
    if(kind==0) {
        if(maskOrEvent&2) for(const auto& a:actors) actor(a);
        if(maskOrEvent&1) for(std::size_t i=0;i<mapChips.size();++i) if(mapChips[i]!=-1) out.set(108+i);
        if(maskOrEvent&4) {
            for(std::size_t i=111;i<127;++i) out.set(i); // Always selected, including unloaded slots.
            for(int i=127;i<512;++i) if(palettes.texture(i).references>1) out.set(std::size_t(i));
        }
    } else if(kind==1) {
        for(const auto& a:actors) if(a.eventId==maskOrEvent) {actor(a);return out;}
        // Original unbounded search would leave the actor array for an absent ID.
        throw Unsupported("Palette target event has no field actor");
    }
    return out; // Other target kinds select nothing in the original.
}
void fieldPaletteUpdate(PaletteControllers& palettes,const FieldPaletteTargets& targets,int kind,int selection) {
    // libjniproxy.so_new.c:123666; Mobile method_384(0) (FFOracle mobile/palette_fx.py control).
    const auto selected=targets.select(kind,selection,palettes);
    for(int id=44;id<512;++id) if(selected.test(std::size_t(id))) {
        if(palettes.changing(id)) palettes.pause(id);
        else palettes.restart(id);
    }
}
int fieldPaletteChange(PaletteControllers& palettes,const FieldPaletteTargets& targets,int modeIndex,
    const std::array<std::uint8_t,4>& rgba,int duration,int loops,int kind,int maskOrEvent) {
    static constexpr std::array<int,7> modes{-1,0,1,2,3,4,7};
    if(modeIndex<0 || std::size_t(modeIndex)>=modes.size()) throw Unsupported("Field palette mode index outside original table");
    const auto selected=targets.select(kind,maskOrEvent,palettes);int first=-1;
    for(int id=44;id<512;++id) if(selected.test(std::size_t(id))) {
        if(first==-1) first=id;
        palettes.setChange(id,modes[std::size_t(modeIndex)],rgba,duration,loops,true);
    }
    return first;
}
}
