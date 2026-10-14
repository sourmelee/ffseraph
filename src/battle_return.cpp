#include "battle_return.h"

namespace seraph {
namespace {
void finalizeSubWidget(BattleSceneWork& scene,BattleControls& controls,unsigned index) {
    auto& widget=scene.subWidgets[index];
    if(!widget) throw Unsupported("BattleSceneEnd missing subwidget owner");
    // Remove only after successful release, retaining the precise unsupported
    // item without replaying earlier finalizers.
    while(!widget->items.empty()) {
        const auto item=widget->items.front();
        if(item==100+index) releaseBattleControlList(controls,scene,index);
        else if(item==200+index && controls.headings[index]) controls.headings[index].reset();
        else if(index==0 && item>=300 && item<302 && controls.actorSwitch[item-300]) controls.actorSwitch[item-300].reset();
        else if(item>=400+index*16 && item<416+index*16) {
            const auto ordinal=std::size_t(item-400-index*16);
            if(ordinal>=controls.targetButtons[index].size() || !controls.targetButtons[index][ordinal])
                throw Unsupported("BattleSceneEnd target button has no owner");
            controls.targetButtons[index][ordinal].reset();
        } else throw Unsupported("BattleSceneEnd has an unknown attached menu item");
        widget->items.erase(widget->items.begin());
    }
    controls.targetButtons[index].clear();*widget={};
}
}
void endBattleScene(BattleSceneEndWork& work,BattleState& b,BattleSceneWork& scene,
    BattleControls& controls,const BattleSceneEndServices& services) {
    if(work.completed) return;
    auto v=b.view();const auto done=[&](const char* phase){++work.stage;if(services.record) services.record(phase);};
    if(work.stage==0) {
        if(!services.endBottomMessage) throw Unsupported("BattleSceneEnd requires bottom-message release");
        services.endBottomMessage();done("BattleSceneEnd.EndBottomMessage");
    }
    if(work.stage==1) {
        if(!services.releaseEffects) throw Unsupported("BattleSceneEnd requires actual effect/object finalizers");
        services.releaseEffects();done("BattleSceneEnd.ReleaseEffectWork");
    }
    if(work.stage==2) {scene.script.release();done("BattleSceneEnd.ReleaseScriptBuffer");}
    if(work.stage==3) {v.put64(0x8bb8,0);done("BattleSceneEnd.clearPartyOverride");}
    if(work.stage==4) {
        if(!scene.list || scene.list->buttons.size()<2 || !scene.list->buttons[1])
            throw Unsupported("BattleSceneEnd requires original Auto selection owner");
        v.put8(0x6e35,scene.list->buttons[1]->selected);done("BattleSceneEnd.saveAutoSelection");
    }
    if(work.stage==5) {
        if(!scene.widget) throw Unsupported("BattleSceneEnd missing main widget");
        while(!scene.widget->items.empty()) {
            const auto item=scene.widget->items.front();
            if(item==BattleSceneWork::listHandle && scene.list) scene.list.reset();
            else if(item==BattleSceneWork::autoModeHandle && scene.autoMode) scene.autoMode.reset();
            else throw Unsupported("BattleSceneEnd has an unknown main widget item");
            scene.widget->items.erase(scene.widget->items.begin());
        }
        scene.widget.reset();done("BattleSceneEnd.FinalizeMainWidget");
    }
    while(work.stage>=6 && work.stage<12) {finalizeSubWidget(scene,controls,work.stage-6);done("BattleSceneEnd.FinalizeSubWidget");}
    if(work.stage==12) {
        for(unsigned i=6;i>0;--i) scene.subWidgets[i-1].reset();
        done("BattleSceneEnd.DeleteSubWidgets");
    }
    while(work.stage>=13 && work.stage<19) {releaseBattleControlList(controls,scene,work.stage-13);done("BattleSceneEnd.ReleaseSubList");}
    if(work.stage==19) {
        for(unsigned i=6;i>0;--i) scene.subLists[i-1].reset();
        done("BattleSceneEnd.DeleteSubLists");
    }
    if(work.stage!=20) throw Unsupported("BattleSceneEnd continuation outside original lifecycle");
    scene.initialized=false;work.completed=true;
}
}
