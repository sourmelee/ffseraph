#include "battle_startup.h"
#include <cmath>
#include <set>

namespace seraph {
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
                auto& p=player.playerBeforeModel;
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
            if(model.placement.moving)
                throw Unsupported("InitBtl ObjManager::Exec requires original object movement");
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
        if(binding.enabled) {
            for(unsigned axis=0;axis<3;++axis)
                model.presentation.position[axis]=model.placement.current[axis]+model.placement.offset[axis];
            model.presentation.flip=model.placement.flip;model.presentation.valid=true;
            model.presentation.color=model.baseColor;
            // Cache before movement, as MtxObjCtrl::Exec does. The reached
            // stationary branch performs no movement; moving is retained above.
            model.clock.advance();
        }
        ++*binding.count;order.push_back(binding.object);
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
