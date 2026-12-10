#include "effect_runtime.h"
#include "field_actors.h"
#include "field_walk.h"
#include <algorithm>
#include <cmath>

namespace seraph {
namespace {
int word(std::uint32_t n) {return n<=INT32_MAX ? int(n) : int(std::int64_t(n)-0x100000000LL);}
int trunc32(float f) {if(!std::isfinite(f)) throw Unsupported("Non-finite effect coordinate/clock");if(f>=2147483648.f) return INT32_MAX;if(f<=-2147483648.f) return INT32_MIN;return int(f);}
void erase(std::vector<int>& a,int i) {const auto p=std::find(a.begin(),a.end(),i);if(p==a.end()) throw std::runtime_error("Effect pool/list ownership mismatch");a.erase(p);}
}
EffectPool::EffectPool(int count) {if(count<0) throw std::runtime_error("Negative effect pool capacity");for(int i=count-1;i>=0;--i) free.push_back(i);}
int EffectPool::allocate() {if(free.empty()) return -1;int i=free.front();free.erase(free.begin());used.push_back(i);return i;}
void EffectPool::release(int i) {erase(used,i);free.insert(free.begin(),i);}
FieldEffects::FieldEffects(Definition d,Images a,int no,int ne,int na):objectPool(no),controllerPool(ne),animationPool(na),objects(no),controllers(ne),definition_(std::move(d)),images_(std::move(a)) {
    actorObject.fill(-1);for(int i=0;i<13;++i) records[i].index=i;
    for(auto& p:particles)initializeParticle(p.image);
}
int FieldEffects::toScreen(int x,unsigned axis) const {
    const int camera=trunc32(view.camera[axis]);
    if(view.layers>0 && view.wrap[axis]) {
        const int width=word(std::uint32_t(view.map[axis])*32U);
        const int value=word(std::uint32_t(x)-std::uint32_t(view.origin[axis])+std::uint32_t(width));
        const auto rem=width ? std::int64_t(value)%width : value;
        return word(std::uint32_t(rem)-std::uint32_t(camera));
    }
    return word(std::uint32_t(x)-std::uint32_t(view.origin[axis])-std::uint32_t(camera));
}
int FieldEffects::toFieldScreen(int layer,int value,unsigned axis) const {
    const auto& map=field->map;
    const auto& plane=map.layers.at(std::size_t(layer));
    // ToScreenX / ToScreenY (libjniproxy_c.c 101953) read the scroll record's base, as DrawChara does.
    const auto origin=field->scroll.at(std::size_t(layer)).base[axis];
    const bool wraps=axis?plane.wrapY:plane.wrapX;
    const auto width=(axis?map.start.height:map.start.width)*32;
    auto delta=word(std::uint32_t(value)-std::uint32_t(origin));
    if(wraps&&width) delta=word(std::uint32_t(delta)+std::uint32_t(width))%width;
    return word(std::uint32_t(delta)-std::uint32_t(trunc32(view.camera[axis])));
}
void FieldEffects::resetForFieldInit() {
    // Finalize before reinitializing the free lists. Definitions remain global
    // resources; controller keys and borrowed object/animation bindings do not.
    while(!active.empty()) {const int i=active.back();active.pop_back();finalize(i);}
    objectPool=EffectPool(int(objects.size()));controllerPool=EffectPool(int(controllers.size()));
    animationPool=EffectPool(int(animationPool.free.size()+animationPool.used.size()));
    for(auto& o:objects) o={};for(auto& c:controllers) c={};
    present.fill(0);actorObject.fill(-1);records={};leakedObjects.clear();
    for(int i=0;i<13;++i) records[i].index=i;
    textureReferences.clear();textureSlots.clear();
    particlePool=EffectPool(int(particlePool.free.size()+particlePool.used.size()));
    particles.resize(particlePool.free.size());for(auto& p:particles){initializeParticle(p.image);p.disappearance=false;p.bossFragment=false;}
}
void FieldEffects::initBattleManagers() {
    // Original Initialize rebuilds allocator heads in animation/object/effect/
    // particle order. RAII drops native controller payloads; field records and
    // borrowed actor associations are not the work owned by this routine.
    animationPool=EffectPool(int(animationPool.free.size()+animationPool.used.size()));
    objectPool=EffectPool(int(objects.size()));for(auto& o:objects) o={};
    controllerPool=EffectPool(int(controllers.size()));for(auto& c:controllers) c={};
    active.clear();textureReferences.clear();textureSlots.clear();
    particlePool=EffectPool(int(particlePool.free.size()+particlePool.used.size()));
    particles.resize(particlePool.free.size());for(auto& p:particles){initializeParticle(p.image);p.disappearance=false;p.bossFragment=false;}
}
void FieldEffects::releaseBattleManagers(const std::function<void(int)>& finalizeObject) {
    // Original ReleaseEffectWork finalizes occupied physical slots before each
    // manager's Initialize pass. It does not initialize the animation manager
    // or the field event/actor records that borrow these pools.
    const auto validatePool=[](const EffectPool& pool,std::size_t count) {
        if(pool.free.size()+pool.used.size()!=count) throw Unsupported("Battle manager pool capacity/ownership mismatch");
        std::vector<bool> seen(count,false);
        for(const auto* list:{&pool.free,&pool.used}) for(int id:*list) {
            if(id<0 || std::size_t(id)>=count || seen[id]) throw Unsupported("Battle manager pool has an invalid/duplicate slot");
            seen[id]=true;
        }
    };
    validatePool(objectPool,objects.size());validatePool(controllerPool,controllers.size());
    validatePool(animationPool,animationPool.free.size()+animationPool.used.size());
    validatePool(particlePool,particlePool.free.size()+particlePool.used.size());
    for(int id:particlePool.used)if(std::size_t(id)>=particles.size()||!particles[id].disappearance)
        throw Unsupported("ReleaseEffectWork requires native particle payload finalization");
    if(!textureReferences.empty()) throw Unsupported("ReleaseEffectWork requires tracked field effect texture ownership");
    if(!objectPool.used.empty() && !finalizeObject) throw Unsupported("ReleaseEffectWork requires the object animation owner finalizer");
    const auto occupied=[](const EffectPool& p,int i) {return std::find(p.used.begin(),p.used.end(),i)!=p.used.end();};
    const auto animationCount=animationPool.free.size()+animationPool.used.size();
    for(int id:active) if(id<0 || std::size_t(id)>=controllers.size() || !occupied(controllerPool,id))
        throw Unsupported("Battle manager active controller has no pool owner");
    for(int id:controllerPool.used) {
        const auto& c=controllers[id];
        if(c.animations.size()!=c.nested.size()) throw Unsupported("Battle manager effect layer ownership is incomplete");
        for(std::size_t layer=0;layer<c.animations.size();++layer) {
            const int a=c.animations[layer],n=c.nested[layer];
            if(a < -1 || (a>=0 && std::size_t(a)>=animationCount) || n < -1 || (n>=0 && std::size_t(n)>=controllers.size()) || (a>=0 && n>=0))
                throw Unsupported("Battle manager effect layer has invalid ownership");
        }
    }
    // The original checks a child's in-use byte before unlinking. A shared or
    // previously finalized child is not released twice. Cycles lack a native
    // faithful finite execution and remain an explicit boundary.
    std::vector<unsigned char> visited(controllers.size());
    std::function<void(int)> checkChildren=[&](int id) {
        if(!occupied(controllerPool,id) || visited[id]==2) return;
        if(visited[id]==1) throw Unsupported("Battle manager effect ownership cycle");
        visited[id]=1;
        for(int child:controllers[id].nested) if(child>=0) checkChildren(child);
        visited[id]=2;
    };
    for(int id:controllerPool.used) checkChildren(id);
    for(int id:particlePool.used){initializeParticle(particles[id].image);particles[id].disappearance=false;particles[id].bossFragment=false;++particlesReleased;}
    particlePool=EffectPool(int(particlePool.free.size()+particlePool.used.size()));
    std::function<void(int)> releaseEffect=[&](int id) {
        auto& c=controllers[id];
        for(std::size_t layer=0;layer<c.animations.size();++layer) {
            const int a=c.animations[layer],n=c.nested[layer];
            if(a>=0) {if(occupied(animationPool,a)) animationPool.release(a);}
            else if(n>=0 && occupied(controllerPool,n)) {releaseEffect(n);controllers[n]={};controllerPool.release(n);}
        }
        c.base=c.target=-1;c.duration=0;c.boundObjects.clear();c.animations.clear();c.nested.clear();c.keys.clear();c.data.reset();c.elapsed=0;c.speed=1;c.playing=1;
    };
    for(std::size_t id=0;id<controllers.size();++id) if(occupied(controllerPool,int(id))) releaseEffect(int(id));
    controllerPool=EffectPool(int(controllers.size()));for(auto& c:controllers) c={};active.clear();
    for(std::size_t id=0;id<objects.size();++id) if(occupied(objectPool,int(id)) && finalizeObject) finalizeObject(int(id));
    objectPool=EffectPool(int(objects.size()));for(auto& o:objects) o={};
}
void FieldEffects::releaseFieldManagers() {
    // FieldEffect::start creates empty endpoint objects; bank 0/1 layers borrow
    // those objects, not a loaded actor model. RemoveEffect can retain a bound
    // endpoint until ReleaseEffectWork finalizes its embedded empty controller.
    auto owned=leakedObjects,used=objectPool.used;
    std::array<int,13> live{};
    // FieldClass::ReleaseEffect releases the pools before clearing its records.
    for(const auto& record:records) if(record.state) {
        for(int actor:{record.sourceActor,record.targetActor}) {
            if(actor<0||std::size_t(actor)>=present.size()||live[actor]++)
                throw Unsupported("Field effect cleanup requires its retained endpoint object owners");
            owned.push_back(actorObject[actor]);
        }
    }
    std::sort(owned.begin(),owned.end());std::sort(used.begin(),used.end());
    if(owned!=used||std::adjacent_find(owned.begin(),owned.end())!=owned.end()||live!=present)
        throw Unsupported("Field effect cleanup requires its retained endpoint object owners");
    releaseBattleManagers([this](int object){objects.at(std::size_t(object))={};});
    leakedObjects.clear();present.fill(0);actorObject.fill(-1);
    records={};for(int i=0;i<13;++i)records[i].index=i;
}
std::optional<int> FieldEffects::start(const FieldEffectCommand& command) {
    const bool attached=command.sourceMode==0 || command.targetMode==0;
    if(attached&&(!field || retainLegacyAttachmentBoundary)) throw Unsupported(fieldAttachedEffectLegacyBoundary);
    int k=-1,s=-1,t=-1;
    for(int i=0;i<13;++i) if(records[i].state==0) {k=i;break;}
    if(k<0) return std::nullopt;
    for(int i=0;i<12;++i) if(!present[i]) {s=i;break;}
    if(s<0) return std::nullopt;
    for(int i=s+1;i<13;++i) if(!present[i]) {t=i;break;}
    if(t<0) return std::nullopt;
    if(!legacyBindingBoundary.empty()&&legacyBindingBoundary==fieldEffectBindingBoundary(command))
        throw Unsupported(legacyBindingBoundary);
    if(validateCommand) validateCommand(command,retainLegacyAttachedAnimationBoundary);
    auto r=EffectRecord{};r.index=k;r.state=1;r.flags=command.flags;
    if(!(r.flags&12)) r.flags=1;
    r.observe=(r.flags&2) ? 0 : command.observe;r.sourceActor=s;r.targetActor=t;
    r.sourceCharacter=r.targetCharacter=-1;r.controller=-1;
    r.position={command.sourceX,command.sourceY,command.targetX,command.targetY};
    for(unsigned side=0;side<2;++side) {
        const int mode=side?command.targetMode:command.sourceMode;
        if(mode==0) {
            const auto slot=field->actors.find(r.position[side*2]);
            if(!slot) throw Unsupported("Original NULL dereference: effect event ID has no field actor");
            const auto& actor=field->actors.at(*slot);
            (side?r.targetCharacter:r.sourceCharacter)=actor[FieldActor::slot];
            r.position[side*2]=actor[FieldActor::pixelX];
            r.position[side*2+1]=word(std::uint32_t(actor[FieldActor::pixelY])-24U);
        }
        for(unsigned axis=0;axis<2;++axis) {
            auto& p=r.position[side*2+axis];
            const float shift=(view.screen[axis]-(axis ? 384.f : 640.f))*0.5f;
            if(mode!=0) p=trunc32(shift+float(p));
            if(r.flags&(0x100U<<side)) p=word((std::uint32_t(p)<<5)|16U);
            if(!(r.flags&(0x1000U<<side))) p=attached?toFieldScreen(0,p,axis):toScreen(p,axis);
        }
    }
    records[k]=r;
    for(unsigned side=0;side<2;++side) {
        const int actor=side ? t : s,idx=objectPool.allocate();actorObject[actor]=idx;
        if(idx>=0) {objects[idx]={float(r.position[side*2]),float(r.position[side*2+1]),32,48};present[actor]=1;}
    }
    if(!present[s] || !present[t]) {remove(k);return k;} // Original NULL-controller fault is explicit below.
    const auto controller=play(command.bank,localizedFieldEffect(command.bank,command.entry,language),actorObject[s],actorObject[t],command.variant,command.drawOrder);
    records[k].controller=controller;
    if(controller>=0) controllers[controller].autoRelease=(r.flags>>1)&1;
    return k;
}
int FieldEffects::play(int bank,int entry,int base,int target,int variant,int draw,unsigned depth,std::shared_ptr<const EffectData> prepared,Images preparedImages) {
    if(depth>64) throw Unsupported("Nested effect depth exceeds safety bound");
    const auto data=prepared ? prepared : definition_(bank,entry);if(!data) return -1;
    const int i=controllerPool.allocate();if(i<0) return -1;
    auto& c=controllers[i];c=EffectController{};c.index=i;c.duration=data->duration;c.base=base;c.target=target;c.data=data;c.drawOrder=draw;
    c.baseStart=base<0 ? std::array<float,2>{} : std::array<float,2>{objects[base].x,objects[base].y};
    c.targetStart=target<0 ? std::array<float,2>{} : std::array<float,2>{objects[target].x,objects[target].y};
    const auto n=data->layers.size();c.boundObjects.assign(n,-1);c.animations.assign(n,-1);c.nested.assign(n,-1);c.keys.resize(n);
    if(variant>0 && std::size_t(variant)<=data->variants.size()) c.variant=variant-1;
    active.push_back(i);bool seen[2]={false,false};
    for(std::size_t li=0;li<n;++li) {
        const auto& l=data->layers[li];if(l.category!=0 || l.bank<0 || l.entry<0) continue;
        if(l.type==2 || l.type==3) {
            if(l.bank<2) {
                const int obj=l.bank==0 ? base : target;
                if(!seen[l.bank]) c.boundObjects[li]=obj;
                else if(obj>=0) c.animations[li]=animationPool.allocate();
                seen[l.bank]=true;
            } else {
                // Bank 5 (battle only, through playPrepared): its images are monster / character
                // references bound by BattleEffects, not effect-image packs.
                c.animations[li]=animationPool.allocate();
                if(c.animations[li]>=0 && l.bank!=2 && !(l.bank==6 && l.entry==0)) {
                    if(l.bank==5) {
                        if(!preparedImages)for(const auto& ref:images_(l.bank,l.entry))
                            if(ref[1]>=0)referenceTexture({EffectImageKey::characterBank,ref[1],0});
                    } else for(const auto& ref:(preparedImages ? preparedImages : images_)(l.bank,l.entry))
                        referenceTexture({ref[0],ref[1],0});
                }
            }
        } else if(l.type==4) {
            const int sub=play(l.bank,l.entry,base,target,0,draw,depth+1);c.nested[li]=sub;
            if(sub>=0) {erase(active,sub);controllers[sub].autoRelease=1;controllers[sub].active=0;}
        } else if(l.type==1) referenceTexture({l.bank,l.entry,0});
    }
    return i;
}
void FieldEffects::referenceTexture(const EffectImageKey& key) {
    textureReferences.push_back(key);
    // EffectPlay's ReadPackBufferImage(group, entry, 0): a texture-manager reference that effect
    // teardown never returns (FFOracle effects.md §2.4). BattleEffects takes its own references.
    if(acquireTexture&&!preparedPlay_) {
        const int slot=acquireTexture(key);
        if(slot>=0) textureSlots[(unsigned(key.bank+1)<<24)|unsigned(key.entry)|(unsigned(key.variant)<<16)]=slot;
    }
}
int FieldEffects::textureSlot(const EffectImageKey& key) const {
    const auto found=textureSlots.find((unsigned(key.bank+1)<<24)|unsigned(key.entry)|(unsigned(key.variant)<<16));
    return found==textureSlots.end()?-1:found->second;
}
int FieldEffects::playPrepared(std::shared_ptr<const EffectData> data,int base,int target,int variant,int draw,const Images& images) {
    struct Prepared{bool& f;explicit Prepared(bool& v):f(v){f=true;}~Prepared(){f=false;}} prepared(preparedPlay_);
    const int i=play(0,0,base,target,variant,draw,0,std::move(data),images);
    if(i>=0) controllers[i].externallyDriven=true;
    return i;
}
int FieldEffects::playControlled(int bank,int entry) {
    const int i=play(bank,entry,-1,-1,0,0);
    if(i>=0) {controllers[i].autoRelease=0;controllers[i].externallyDriven=true;}
    return i;
}
void FieldEffects::executeControlled(int i,const std::function<void(std::size_t,const EffectKeyState&,EffectView&)>& apply) {
    auto& c=controllers.at(std::size_t(i));if(!c.data) throw Unsupported("Encounter effect controller has no definition");
    EffectView evaluation;evaluation.base=c.base<0?std::nullopt:std::optional<EffectObjectView>(objects.at(c.base));evaluation.target=c.target<0?std::nullopt:std::optional<EffectObjectView>(objects.at(c.target));evaluation.baseStart=c.baseStart;evaluation.targetStart=c.targetStart;evaluation.sine=sine;
    evaluateEffect(*c.data,c.keys,trunc32(c.elapsed),evaluation,[&](std::size_t layer,const EffectKeyState& key){if(apply) apply(layer,key,evaluation);});
    if(c.playing) c.elapsed+=c.speed;
}
void FieldEffects::releaseControlled(int i) {
    if(std::find(active.begin(),active.end(),i)==active.end()) return; // Already finalized by its owner.
    erase(active,i);finalize(i);controllers[i]=EffectController{};controllerPool.release(i);
}
void FieldEffects::finalize(int i) {
    auto& c=controllers[i];
    for(std::size_t li=0;li<c.animations.size();++li) {
        if(c.animations[li]>=0) animationPool.release(c.animations[li]);
        else if(c.nested[li]>=0) {finalize(c.nested[li]);controllerPool.release(c.nested[li]);}
    }
    c.base=c.target=-1;c.duration=0;c.boundObjects.clear();c.animations.clear();c.nested.clear();c.keys.clear();c.data.reset();c.elapsed=0;c.speed=1;c.playing=1;
}
void FieldEffects::remove(int k) {
    auto& r=records.at(k);r.state=0;
    for(const int actor:{r.sourceActor,r.targetActor}) {
        if(actor<0 || actor>=13) continue;
        if(r.controller<0) throw Unsupported("Original NULL dereference: RemoveEffect without controller");
        const auto& c=controllers.at(r.controller);const int obj=actorObject[actor];
        if(obj<0) throw Unsupported("Original NULL dereference: RemoveEffect without object");
        if(std::find(c.boundObjects.begin(),c.boundObjects.end(),obj)==c.boundObjects.end()) objectPool.release(obj);
        else leakedObjects.push_back(obj);
        present[actor]=0;actorObject[actor]=-1;
    }
    if(r.controller>=0) {auto& c=controllers[r.controller];c.autoRelease=1;c.elapsed=float(c.duration+1);}
    r.controller=-1;
}
int FieldEffects::state(int k) const {
    const auto actorState=[&](int actor) {
        if(actor<0 || actor>=13) return 3;
        const int obj=actorObject[actor];
        for(const int i:active) {const auto& c=controllers[i];if(c.base==obj || c.target==obj) return c.elapsed<float(c.duration) ? 2 : 1;}
        return 3;
    };
    const auto& r=records.at(k);int a=actorState(r.sourceActor),b=actorState(r.targetActor);
    return a==1 || b==1 ? 1 : a==2 || b==2 ? 2 : 3;
}
std::optional<int> FieldEffects::observe(int id) const {for(const auto& r:records) if(r.state && !(r.flags&2) && r.observe==id) return r.index;return std::nullopt;}
void FieldEffects::advance(const std::function<void(int,int)>& trigger) {
    for(const auto& r:records) if(r.state) for(unsigned side=0;side<2;++side) {
        int obj=actorObject[side ? r.targetActor : r.sourceActor];if(obj<0) throw Unsupported("Original NULL dereference: MoveEffect without object");
        auto& o=objects[obj];
        if((r.flags&(4U<<side)) && (r.flags&(16U<<side))) {
            const int slot=side?r.targetCharacter:r.sourceCharacter;
            if(!field || slot<0 || slot>=64) throw Unsupported("Effect side follows an unbound field actor");
            using A=FieldActor;
            const auto& a=field->actors.at(std::size_t(slot));
            const auto& shake=field->shake;
            const bool shaken=(shake[2]&2)||(std::uint32_t(shake[13+slot/32])&(1U<<(slot%32)));
            const int x=word(std::uint32_t(a[A::pixelX])+std::uint32_t(a[A::offsetX])+(shaken?std::uint32_t(shake[6]):0U));
            const int y=word(std::uint32_t(a[A::pixelY])+16U+(shaken?std::uint32_t(shake[7]):0U));
            o.x=float(toFieldScreen(a[A::layer],x,0))*view.zoom[0];
            const auto ground=word(std::uint32_t(toFieldScreen(a[A::layer],y,1))+std::uint32_t(a[A::offsetY])-std::uint32_t(a[A::z])-16U);
            o.y=float(ground)*view.zoom[1];
        } else {
            o.x=float(trunc32((float(r.position[side*2])-view.camera[0])*view.zoom[0]));
            o.y=float(trunc32((float(r.position[side*2+1])-view.camera[1])*view.zoom[1]));
        }
    }
    const auto list=active;
    for(const int i:list) {
        auto& c=controllers[i];if(!c.active || c.externallyDriven) continue;
        // MtxEfcData::SetViewParam (libjniproxy_c.c 39384) writes a bound layer into its MtxObjCtrl:
        // drawn position +0x28 (not the anchor +0x1c that CalcAnchorPosition reads), colour, rotation,
        // scale and, for kind 3, visibility, sequence, frame and flip of the object's MtxAnmCtrl.
        // FieldClass::SetEffect takes field objects from the pool, which FreeObjCtrl / FreeObjCtrlWork
        // leave Finalized and Initialized: their MtxAnmCtrl holds no data, so the writes draw nothing
        // and no later layer reads them. The field keeps no copy of them (MEDIUM: decompile).
        for(std::size_t li=0;li<c.boundObjects.size();++li)
            if(c.boundObjects[li]>=0 && !c.data->layers[li].tracks.empty() && (!field || retainLegacyBoundObjectBoundary))
                throw Unsupported(fieldBoundObjectUpdateLegacyBoundary);
        EffectView v;v.base=c.base<0 ? std::nullopt : std::optional<EffectObjectView>(objects[c.base]);v.target=c.target<0 ? std::nullopt : std::optional<EffectObjectView>(objects[c.target]);v.baseStart=c.baseStart;v.targetStart=c.targetStart;v.sine=sine;
        evaluateEffect(*c.data,c.keys,trunc32(c.elapsed),v);
        if(c.playing) c.elapsed+=c.speed;
        if(c.autoRelease && float(c.duration)<=c.elapsed) {erase(active,i);finalize(i);controllerPool.release(i);}
    }
    for(int k=0;k<13;++k) if(records[k].state) {
        auto& r=records[k];const int s=state(k);
        if(r.state==1) {if(s!=1) trigger(16,k);r.state=s;}
        if(s==3) remove(k);
    }
}
}
