#include "battle_main.h"
#include "battle_message.h"
#include <algorithm>
#include <cmath>
#include <set>

namespace seraph {
namespace {
void note(const std::function<void(const char*)>& record,const char* phase) {
    if(record) record(phase);
}
int menuInt(float value) {
    if(!std::isfinite(value) || double(value)<-2147483648.0 || double(value)>=2147483648.0)
        throw Unsupported("Battle menu scroll requires a finite original integer conversion");
    return int(value);
}
struct ListStep {std::array<float,2> scroll,velocity;};
ListStep neutralListStep(const BattleMenuList& list) {
    ListStep next{list.scroll,list.velocity};
    if(list.focused) next.velocity={}; // Original Leave clears velocity before Update.
    if((list.dragging || list.hovered) && !list.focused) return next;
    for(unsigned axis=0;axis<2;++axis) {
        const float minimum=std::min(0.0f,-std::max(list.contentSize[axis]-float(list.rect[axis+2]),0.0f));
        next.scroll[axis]=float(std::min(0,std::max(menuInt(minimum),menuInt(next.scroll[axis]+next.velocity[axis]))));
        const float velocity=next.velocity[axis];
        if(velocity>0) next.velocity[axis]=float(std::max(0,menuInt(velocity-0.8f)));
        else if(velocity<0) next.velocity[axis]=float(std::min(0,menuInt(velocity+0.8f)));
    }
    return next;
}
bool hasInput(const BattleMainInput& input) {
    return input.down || input.move || input.up || input.tap;
}
}
bool battleMainObjectsMoving(const BattleState& b,const FieldEffects& effects,
    const std::array<BattlePlayerModel,13>& models,const BattleInitWork& player,const BattleEnemyWork& enemies) {
    std::set<int> seen;
    for(int object:effects.objectPool.used) {
        if(object<0 || std::size_t(object)>=effects.objects.size() || !seen.insert(object).second)
            throw Unsupported("IsObjMoving has invalid/duplicate manager ownership");
        std::optional<unsigned> actor;bool active=false;
        for(unsigned slot=0;slot<13;++slot) {
            const auto a=b.actor(slot);if(!a.u8(0) || a.u64(0x648)!=std::uint64_t(object)+1) continue;
            if(actor) throw Unsupported("IsObjMoving object has multiple actor bindings");
            actor=slot;
            if(slot<5) {
                const auto& owner=player.object(slot);
                if(!owner || owner->index!=object || owner->actorSlot!=int(slot) || !owner->present || !owner->complete)
                    throw Unsupported("IsObjMoving requires the completed native player owner");
                active=owner->active;
            } else {
                const auto& owner=enemies.objects[slot-5];
                if(!owner || owner->index!=object || owner->actorSlot!=int(slot) || !owner->present || !owner->complete)
                    throw Unsupported("IsObjMoving requires the completed native enemy owner");
                active=owner->active;
            }
        }
        if(!actor) throw Unsupported("IsObjMoving requires a connected native scene object");
        // Source49495 visits the used list. Byte19, not autoRelease18 or update
        // enable1a, gates the object's moving byte178.
        if(active && models[*actor].placement.moving) return true;
    }
    return false;
}
bool battleMainEffectsPlaying(const FieldEffects& effects) {
    // IsPlaying scans active manager nodes, not duration. Exec owns completion.
    for(int i:effects.active) {
        const auto& c=effects.controllers.at(i);
        if(c.active && !c.releaseProtected && !c.notCheckPlaying) return true;
    }
    return false;
}
void updateBattleMainNeutralControls(BattleState& b,BattleSceneWork& scene,FieldBattleGame& game,
    const BattleMainInput& input,const std::function<void(const char*)>& record,
    const std::function<void(std::uint32_t)>& writeGameWord1c) {
    if(hasInput(input)) throw Unsupported("BattleMain widget touch/key dispatch is not implemented");
    // MenuWidget::Update dispatches touch state only. The desktop confirm key
    // belongs to IsBtlWait and the active command widget, not this system list.
    if(!scene.initialized || !scene.widget || !scene.list || !scene.autoMode ||
        !scene.widget->initialized || !scene.list->initialized || scene.list->buttons.size()!=4 ||
        !scene.list->buttons[1] || scene.widget->items!=std::vector<std::uint64_t>{BattleSceneWork::listHandle,BattleSceneWork::autoModeHandle})
        throw Unsupported("BattleMain requires the original initialized control owners");
    auto v=b.view();
    if(v.i32(0x6de8)<=1) throw Unsupported("BattleMain controls require the original main-scene dispatch");
    if(v.u64(0x6e38)!=BattleSceneWork::widgetHandle || v.u64(0x6e40)!=BattleSceneWork::listHandle ||
        v.u64(0x6e48)!=BattleSceneWork::autoModeHandle)
        throw Unsupported("BattleMain control handles differ from their native owners");
    auto& autoButton=*scene.list->buttons[1];
    const bool automatic=autoButton.selected!=input.toggleAuto;
    if(automatic && !writeGameWord1c)
        throw Unsupported("BattleMain Auto requires the original GameClass word1c store");
    const auto listStep=scene.list->enabled?neutralListStep(*scene.list):ListStep{scene.list->scroll,scene.list->velocity};
    v.put64(0xd4,0);v.put64(0xdc,0);note(record,"BattleMain.overlayReset");
    v.put16(0x6e78,0);v.put8(0x6e7a,0);note(record,"BattleMain.touchReset");
    auto& widget=*scene.widget;widget.resultType=widget.resultItem=widget.resultParam=0;widget.active=false;
    // Reverse neutral input scan performs no result-producing touch callback.
    // A focused list does receive its original Leave cleanup, then forward
    // Update clamps scroll and decays velocity. JobsMenuButton::Update is empty.
    if(scene.list->enabled) {
        if(scene.list->focused) scene.list->dragging=scene.list->hovered=scene.list->focused=false;
        scene.list->scroll=listStep.scroll;scene.list->velocity=listStep.velocity;
    }
    note(record,"BattleMain.MenuWidget.Update");
    autoButton.selected=automatic;
    b.setAutoOn(automatic);
    if(automatic) writeGameWord1c(2);
    scene.autoMode->active=scene.autoMode->visible=automatic;
    note(record,"BattleMain.autoMode");
    // ReserveSoft uses a4/a8; Auto writes1c. The preceding BattleScene caller's
    // soft reservation and all field handover state survive this controls pass.
    (void)game;
}
bool battleEscapeAllowed(const BattleState& b,unsigned count) {
    if(count>battlePartySlotCount)throw Unsupported("Run party partition exceeds the original five player slots");
    if(b.view().u8(0x7de8)&0x10U)return false;
    for(unsigned slot=0;slot<count;++slot) {
        const auto a=b.actor(slot);
        if(a.u8(0)&&!(a.u32(0xb4)&0x1ec0U)&&!(a.u32(0xb8)&0x20402U))return true;
    }
    return false;
}
bool checkBattleMainEscape(BattleState& b,BattleSceneWork* scene,const BattleMainGateServices& s) {
    auto v=b.view();if(v.i32(0x6dfc)!=2)return false;
    if(!scene || !scene->initialized || !scene->list || !scene->list->initialized ||
        scene->list->buttons.size()!=4 || !scene->list->buttons[3] ||
        v.u64(0x6e40)!=BattleSceneWork::listHandle)
        throw Unsupported("BattleMain phase2 CheckEscape requires the original ESCAPE control owner");
    if(s.activePartyCount>battlePartySlotCount)throw Unsupported("Run party partition exceeds the original five player slots");
    auto& button=*scene->list->buttons[3];
    const auto flags=v.u32(0x7dec);
    const auto poses=[&]{
        for(unsigned slot=0;slot<s.activePartyCount;++slot){
            const auto a=b.actor(slot);
            if(a.u8(0)&&!a.u8(0x504)&&!(a.u8(0xb4)&0xc0U))s.waitAnimation(slot);
        }
    };
    if(!button.selected||v.u8(0x7d78)){
        if(!(flags&1U))return false;
        if(flags&2U)v.put8(0x7c6c,0);
        v.put32(0x7dec,flags&~3U);button.selected=false;poses();return true;
    }
    if(!(flags&1U)){
        v.put32(0x7e84,0);v.put32(0x7dec,flags|1U);poses();return false;
    }
    if(v.u8(0x7db0)||v.u8(0x7db2)||v.i32(0x8130)>=(v.i32(0x8bc0)>0?1:0))return false;
    for(unsigned n=0;n<13;++n){
        const int slot=v.i32(0x8138+4*n);
        if(slot>=0&&b.actor(unsigned(slot)).u8(0x504))return false;
    }
    if(!battleEscapeAllowed(b,s.activePartyCount)){
        if(!v.u8(0x7c6c)&&!(flags&2U)){
            if(!s.systemMessage)throw Unsupported("Run requires the original system message provider");
            startBattleTopMessage(b,s.systemMessage(0xff),-1);
            v.put32(0x7dec,flags|2U);
        }
        return false;
    }
    if(v.i32(0x7e80)>0||(v.u8(0x7df0)&4U)||
        (s.configActive==0&&(v.u8(0x7c4c)||(v.u8(0x6e0d)&&v.i32(0x6e18)>1))))return false;
    v.put32(0x7e84,v.u32(0x7e84)+1U);
    if(v.i32(0x7e84)>=v.i32(0x7e88)){
        v.put32(0x6dfc,5);v.put32(0x6e00,0);v.put64(0x6e04,0);
    }
    return false;
}
void checkBattleMainCommandMenuIdle(const BattleState& b) {
    const auto v=b.view();if(!v.u8(0x6e0c) || v.i32(0x6dfc)!=2) return;
    if(v.u8(0x6e0d)) throw Unsupported("BattleMain requires BattleMenuExec for the active command menu");
    if(v.i32(0x7fe8)!=v.i32(0x7fec))
        throw Unsupported("BattleMain requires native command queue/StartBattleMenu execution");
}
bool pollBattleMainWait(BattleState& b,const BattleMainInput& input,const BattleMainGateServices& services) {
    auto v=b.view();bool held=false;
    if((v.u32(0x7df4)&4U) && !services.objectsMoving)
        throw Unsupported("IsBtlWait requires the native object-manager movement query");
    if((v.u32(0x7df4)&8U) && !services.effectsPlaying)
        throw Unsupported("IsBtlWait requires the native effect-manager playing query");
    if((v.u32(0x7df4)&1U) && v.u8(0x38)) {
        const bool touched=input.up || ((v.u8(0x3f)&1U) && (input.move || input.confirm));
        const int counter=v.i32(0x40);
        if(touched && counter<1) {
            if(!services.reserveSE) throw Unsupported("IsBtlWait result dismissal requires original sound reservation");
            services.reserveSE(1);v.put8(0x38,0);v.put32(0x7df4,v.u32(0x7df4)&~1U);
        } else {held=true;v.put32(0x40,v.u32(0x40)-1U);}
    }
    if(v.u32(0x7df4)&2U) {
        if(v.i32(0x7df8)<1) v.put32(0x7df4,v.u32(0x7df4)&~2U);
        else {held=true;v.put32(0x7df8,v.u32(0x7df8)-1U);}
    }
    if(v.u32(0x7df4)&4U) {
        if(services.objectsMoving()) held=true;
        else v.put32(0x7df4,v.u32(0x7df4)&~4U);
    }
    if(v.u32(0x7df4)&8U) {
        if(services.effectsPlaying()) held=true;
        else v.put32(0x7df4,v.u32(0x7df4)&~8U);
    }
    for(const auto& flag:std::array<std::array<unsigned,2>,2>{{{0x10,0x50},{0x20,0xa8}}})
        if(v.u32(0x7df4)&flag[0]) {
            if(v.u8(flag[1])&0x11U) held=true;
            else v.put32(0x7df4,v.u32(0x7df4)&~flag[0]);
        }
    if(v.u32(0x7df4)&0x100U) {
        if(!v.u8(0x7c6c) || v.i32(0x7d70)==-1) v.put32(0x7df4,v.u32(0x7df4)&~0x100U);
        else held=true;
    }
    if(v.u32(0x7df4)&0x200U) {
        if(!v.u8(0x7d78) || v.u8(0x7d79)) v.put32(0x7df4,v.u32(0x7df4)&~0x200U);
        else held=true;
    }
    if(v.u32(0x7df4)&0x400U) {
        if(!v.u8(0x20)) v.put32(0x7df4,v.u32(0x7df4)&~0x400U);
        else held=true;
    }
    return held;
}
bool stepBattleMainGate(BattleState& b,BattleSceneWork& scene,FieldBattleGame& game,
    const BattleMainInput& input,const BattleMainGateServices& services) {
    updateBattleMainNeutralControls(b,scene,game,input,services.record,services.writeGameWord1c);
    note(services.record,"BattleMain.CheckEscape");
    if(scene.list->buttons[3])scene.list->buttons[3]->selected=input.runHeld;
    if(checkBattleMainEscape(b,&scene,services)) return true;
    note(services.record,"BattleMain.IsBtlWait");
    return pollBattleMainWait(b,input,services);
}
}
