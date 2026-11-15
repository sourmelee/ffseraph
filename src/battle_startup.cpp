#include "battle_startup.h"
#include <algorithm>
#include <cmath>
#include <set>

namespace seraph {
namespace {
// AArch64 FCVTZS: NaN becomes zero; finite overflow and infinity saturate.
int originalFloatInt(float v) {
    if(std::isnan(v)) return 0;
    if(double(v)>=INT32_MAX) return INT32_MAX;
    if(double(v)<=INT32_MIN) return INT32_MIN;
    return int(v);
}
}
bool moveBattleActorTo(BattlePlayerModel& m,ConstBattleImageView a,int x,int y,int frames,int endAnimation) {
    auto& p=m.placement;const float fx=float(x);
    const int dx=originalFloatInt(p.current[0]-fx);
    if((!dx && originalFloatInt(p.current[1])==y) || (a.u8(0xb9)&4)) return false;
    if(frames==-1) frames=dx==INT32_MIN?-178956970:std::abs(dx)/12;
    if(frames<1) {
        p.current={fx,float(y),0};
        // A jump does not cancel any pre-existing movement work.
        if(endAnimation<0) return true;
    } else {
        p.from=p.current;p.to={fx,float(y),0};p.elapsed=0;p.duration=frames;
        p.interpolation=endAnimation;p.moving=true;
        if(a.i32(0x14)==0 || a.u8(0x628)) p.flip=dx<0;
        endAnimation=13;
    }
    m.clock.sequence=endAnimation;m.clock.phase=0;return true;
}
void moveBattleActorForEscape(BattlePlayerModel& model,ConstBattleImageView actor,EffectObjectView& object) {
    const auto& placement=model.placement;
    if(moveBattleActorTo(model,actor,680,originalFloatInt(placement.home[1]),-1,-1)) {
        object.x=placement.current[0];object.y=placement.current[1];
    }
}
void execBattleModel(BattlePlayerModel& model,bool enabled,std::uint32_t& executions) {
    if(enabled) {
        for(unsigned axis=0;axis<3;++axis)
            model.presentation.position[axis]=model.placement.current[axis]+model.placement.offset[axis];
        model.presentation.flip=model.placement.flip;model.presentation.valid=true;
        model.presentation.color=model.baseColor;model.presentation.rotation=model.rotation;model.presentation.scale=model.scale;
        auto& p=model.placement;
        if(p.moving) {
            if(p.elapsed<p.duration) {
                const float fraction=float(++p.elapsed)/float(p.duration);
                // Original ARM uses one fused operation, not two rounded steps.
                for(unsigned axis=0;axis<3;++axis)
                    p.current[axis]=std::fma(p.to[axis]-p.from[axis],fraction,p.from[axis]);
            } else {
                p.moving=false;
                if(p.interpolation>=0) {
                    model.clock.sequence=p.interpolation;model.clock.phase=0;p.interpolation=-1;
                }
            }
        }
        model.clock.advance();
    }
    ++executions;
}
void moveBattleActorForward(BattleState& b,unsigned slot,BattlePlayerModel& m,FieldEffects& f,int frames) {
    const auto a=b.actor(slot);const auto h=a.u64(0x648);
    if(!h || h>f.objects.size()) throw Unsupported("Forward MovePos lacks its original actor object");
    const int x=a.i32(0x14)==0?int(a.u32(4)*12+((a.u32(0xbc)&0x8000U)?400:376)):a.i32(0x63c),y=a.i32(0x640);
    auto& p=m.placement;p.home={float(x),float(y),0};
    moveBattleActorTo(m,a,x,y,frames,-1);
    f.objects[h-1].x=p.current[0];f.objects[h-1].y=p.current[1];
}
void moveBattleActorScript(BattleState& b,unsigned slot,BattlePlayerModel& m,FieldEffects& f,unsigned mode,int x,int y,int frames) {
    if(slot>=13||mode>3)return;
    if(mode==1){moveBattleActorHome(b,slot,m,f,false,frames);return;} // MoveBasePos(actor, frames, keep facing)
    if(mode==2){moveBattleActorForward(b,slot,m,f,frames);return;}    // MoveActionPos(actor, frames)
    auto a=b.actor(slot);const auto h=a.u64(0x648);
    if(!h || h>f.objects.size()) throw Unsupported("Script MovePos lacks its original actor object");
    // The object's reference point (+0x1c / +0x20 / +0x24) moves first, as floats; MovePos takes its truncation.
    auto& p=m.placement;
    p.home={mode==0?p.home[0]+float(x):float(x),mode==0?p.home[1]+float(y):float(y),0};
    moveBattleActorTo(m,a,int(p.home[0]),int(p.home[1]),-1,-1);
    f.objects[h-1].x=p.current[0];f.objects[h-1].y=p.current[1];
    if(a.i32(0x14)==1){a.put32(0x63c,std::uint32_t(int(p.home[0])));a.put32(0x640,std::uint32_t(int(p.home[1])));}
}
void setBattlePlayerBasePosition(BattleImageView a,int edition) {
    if(a.i32(0x14)==1)return;
    if(edition==0)a.put32(0x63c,(a.i32(0xa0)?412U:400U)+a.u32(4)*12U);
    else if(edition==1)a.put32(0x63c,(a.i32(0xa0)?460U:440U)+a.u32(4)*8U);
}
void setBattleScriptActorPosition(BattleImageView actor,BattlePlayerModel& model,const FieldEffects& effects,
    unsigned mode,int x,int y,int edition) {
    const auto handle=actor.u64(0x648);
    if(!handle||handle>effects.objects.size()||
        std::find(effects.objectPool.used.begin(),effects.objectPool.used.end(),int(handle-1))==effects.objectPool.used.end())
        throw Unsupported("SET_POS requires the original actor object");
    const auto& object=effects.objects[handle-1];
    switch(mode) {
    case 0:
        actor.put32(0x63c,originalFloatInt(object.x+float(x)));
        actor.put32(0x640,originalFloatInt(object.y+float(y)));
        break;
    case 1:
        setBattlePlayerBasePosition(actor,edition);
        actor.put32(0x63c,actor.u32(0x63c)+std::uint32_t(x));
        actor.put32(0x640,actor.u32(4)*42U+80U+std::uint32_t(y));
        break;
    case 2:
        actor.put32(0x63c,std::uint32_t(x));
        actor.put32(0x640,std::uint32_t(y));
        break;
    }
    model.placement.home={float(actor.i32(0x63c)),float(actor.i32(0x640)),0};
}
bool moveBattleActorHome(BattleState& b,unsigned slot,BattlePlayerModel& m,FieldEffects& f,bool restoreFacing,int frames) {
    auto a=b.actor(slot);const auto h=a.u64(0x648);if(!h || h>f.objects.size()) throw Unsupported("MoveBasePos lacks its original actor object");
    int x=a.i32(0x63c),y=a.i32(0x640);
    if(a.i32(0x14)==0) {
        if(a.u32(0xb4)&0x400) {x=int(a.u32(4)*12+0x178);a.put32(0xbc,a.u32(0xbc)|0x8000);}
        else a.put32(0xbc,a.u32(0xbc)&~0x8000U);
    }
    auto& p=m.placement;p.home={float(x),float(y),0};
    const bool moved=moveBattleActorTo(m,a,x,y,frames,0);
    f.objects[h-1].x=p.current[0];f.objects[h-1].y=p.current[1];
    if(restoreFacing) p.flip=(a.u32(0xbc)&0x8000) || (a.i32(0x14)==1 && (a.u32(0xb4)&0x400))?1:0;
    return moved;
}
void BattleAllocationTags::set(int type) {
    if(count>=previous.size()) throw Unsupported("Original allocation-category stack exceeds sixteen cells");
    previous[count++]=current;current=type;
}
void BattleAllocationTags::restore() {
    if(count>previous.size()) throw Unsupported("Original allocation-category stack is invalid");
    current=count?previous[--count]:0;
}
void execBattleObjects(BattleState& b,FieldEffects& effects,std::array<BattlePlayerModel,13>& models,
    BattleInitWork& player,BattleEnemyWork& enemies,std::vector<int>& order) {
    struct Binding {int object;unsigned actor;bool active,enabled;std::uint32_t* count;};
    std::vector<Binding> bindings;std::set<int> unique;
    // Resolve and preflight the complete original used list before any Exec.
    // Unsupported retries cannot tick earlier objects twice.
    for(int object:effects.objectPool.used) {
        if(object<0 || std::size_t(object)>=effects.objects.size() || !unique.insert(object).second)
            throw Unsupported("InitBtl ObjManager::Exec has invalid/duplicate object ownership");
        std::optional<Binding> binding;
        for(unsigned slot=0;slot<13;++slot) {
            const auto a=b.actor(slot);
            if(!a.u8(0) || a.u64(0x648)!=std::uint64_t(object)+1) continue;
            if(binding) throw Unsupported("InitBtl ObjManager::Exec object has multiple actor bindings");
            if(slot<5) {
                auto& p=player.object(slot);
                if(!p || p->index!=object || p->actorSlot!=int(slot) || !p->present || !p->complete)
                    throw Unsupported("InitBtl ObjManager::Exec lacks a completed player owner");
                binding=Binding{object,slot,p->active,p->updateEnabled,&p->executions};
            } else {
                auto& e=enemies.objects[slot-5];
                if(!e || e->index!=object || e->actorSlot!=int(slot) || !e->present || !e->complete)
                    throw Unsupported("InitBtl ObjManager::Exec lacks a completed enemy owner");
                binding=Binding{object,slot,e->active,e->updateEnabled,&e->executions};
            }
        }
        if(!binding) throw Unsupported("InitBtl ObjManager::Exec has an unconnected scene object");
        const auto& model=models[binding->actor];
        if(binding->active && binding->enabled) {
            if(model.placement.moving) {
                if(model.placement.duration<1 || model.placement.elapsed<0)
                    throw Unsupported("ObjManager::Exec has invalid original movement work");
                for(unsigned axis=0;axis<3;++axis)
                    if(!std::isfinite(model.placement.from[axis]) || !std::isfinite(model.placement.to[axis]))
                        throw Unsupported("ObjManager::Exec has a nonfinite movement endpoint");
            }
            for(unsigned axis=0;axis<3;++axis)
                if(!std::isfinite(model.placement.current[axis]+model.placement.offset[axis]))
                    throw Unsupported("InitBtl ObjManager::Exec has a nonfinite cached position");
            if(!std::isfinite(model.clock.phase) || (model.clock.enabled && !std::isfinite(model.clock.phase+model.clock.rate)))
                throw Unsupported("InitBtl ObjManager::Exec has a nonfinite embedded clock");
        }
        bindings.push_back(*binding);
    }
    for(const auto& binding:bindings) {
        if(!binding.active) continue;
        auto& model=models[binding.actor];
        execBattleModel(model,binding.enabled,*binding.count);
        if(binding.enabled) {
            effects.objects[binding.object].x=model.placement.current[0];
            effects.objects[binding.object].y=model.placement.current[1];
        }
        order.push_back(binding.object);
    }
}
void finishBattleInitTail(BattleInitTailWork& work,BattleState& b,FieldSceneServices& sound,
    BattleAllocationTags& tags,FieldEffects& effects,std::array<BattlePlayerModel,13>& models,
    BattleInitWork& player,BattleEnemyWork& enemies,const std::function<void(const char*)>& record) {
    if(work.completed) return;
    const auto done=[&](const char* name){++work.stage;if(record) record(name);};
    if(work.stage==0) {sound.reserveBgm(b.view().i32(0x7dd0),false);done("InitBtl.ReserveBGM");}
    if(work.stage==1) {
        auto v=b.view();v.put32(0x6e08,0);v.put32(0x6dec,1);v.put64(0x6e00,0);
        v.put32(0x6dfc,(v.u32(0x7de8)&7)==0);done("InitBtl.tailScalars");
    }
    if(work.stage==2) {tags.restore();done("InitBtl.resetMemoryListType");}
    if(work.stage==3) {
        // Embedded object models are not allocations in the standalone list.
        if(!effects.animationPool.used.empty())
            throw Unsupported("InitBtl AnmManager::Exec requires standalone animation ownership");
        done("InitBtl.AnmManager.Exec");
    }
    if(work.stage==4) {
        execBattleObjects(b,effects,models,player,enemies,work.objectOrder);
        done("InitBtl.ObjManager.Exec");
    }
    if(work.stage!=5) throw Unsupported("InitBtl tail has an invalid continuation stage");
    work.result=1;work.completed=true;if(record) record("InitBtl.complete");
}
}
