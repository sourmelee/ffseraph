#include "field_story.h"
#include "battle_render.h"
#include <iostream>
#include <set>
using namespace seraph;
void require(bool ok,const char* text) {if(!ok) throw std::runtime_error(text);}
int main(int argc,char** argv) {try {
    if(argc!=2) throw std::runtime_error("Expected retail assets");
    FieldStoryRuntime s(argv[1]);const auto root=std::filesystem::path(argv[1]);const auto messages=storyMessages(Bytes::load(root/"msg0.msd"),1);
    s.scene.sentenceLayout=[&](int id,int w){return sentenceLines(fieldNameText(messages.records.at(id).text,s.names),w,[](const auto& t){return int(t.size())*10;});};
    s.scene.messageLayout=[&](int bank,int id,int w){require(bank==0,"message bank");const auto& m=messages.records.at(id);return FieldMessageContent{sentenceLines(fieldNameText(m.text,s.names),w,[](const auto& t){return int(t.size())*10;}),fieldNameText(m.speaker,s.names)};};
    const std::set<unsigned> inputs{533,700,800,1360,2000,2200,3000,3200,3600,3800,4000,4200};std::string boundary;unsigned numberFrames=0;
    for(unsigned t=0;t<4483;++t) {
        try {const bool key=inputs.count(t)!=0;s.tick(key?0x100000:0,key);}
        catch(const Unsupported& e) {boundary=e.what();std::cout<<"BOUNDARY "<<s.frame<<" "<<boundary<<'\n';break;}
        if(s.frame>=4369) {
            const auto a=s.battle.actor(0),e=s.battle.actor(5);const auto v=s.battle.view();
            std::cout<<"FRAME "<<s.frame<<" hp="<<a.i32(0x30)<<" pending="<<a.i32(0xc8)<<" committed="<<a.i32(0xcc)<<" fx="<<s.scene.effects->active.size()<<" pose="<<s.battleModels[0].clock.sequence<<" actions="<<a.i32(0x508)<<'/'<<e.i32(0x508)<<" steps="<<a.i32(0x510)<<'/'<<e.i32(0x510)<<" wait="<<v.u32(0x7df4)<<'/'<<v.i32(0x7df8)<<" pc="<<s.battleScriptRuntime.cursor<<'\n';
            const auto words=s.battle.words;const auto rng=s.battlePersistent.random.used();
            renderBattleStory(s,prepareBattleRenderAssets(s),BattleRenderMode::startupInspection);
            require(words==s.battle.words && rng==s.battlePersistent.random.used(),"Damage drawing mutated gameplay");
            for(const auto& [id,binding]:s.battleEffects.bindings) if(!binding.numberRects.empty()) {
                ++numberFrames;require(binding.numberRects[1].visible && binding.numberRects[1].x==128 && binding.numberRects[1].y==0,"Original digit8 glyph crop");
                require(binding.ownedReferences.empty() && s.resources.palette.controllers.texture(2).valid,"Number must borrow global texture2");
            }
        }
    }
    std::cout<<"FINAL frame="<<s.frame<<" main="<<s.battleMain.completedFrames<<" gates="<<s.battleMain.gateCalls<<" counter="<<s.battle.view().u32(0x7dbc)<<" passes="<<s.battleSchedulerStart.passes<<" stage="<<s.battleSchedulerStart.stage<<" pending="<<s.battle.view().u32(0x8134)<<" script="<<s.battleScriptRuntime.cursor<<'/'<<s.battleScriptRuntime.instructions<<" pops="<<s.battleScriptRuntime.completedFrames<<" numbers="<<numberFrames<<" RNG="<<s.battlePersistent.random.used()<<'\n';
    for(unsigned slot:{0U,5U}) {const auto a=s.battle.actor(slot);std::cout<<"ACTOR "<<slot<<" hp="<<a.i32(0x30)<<" result="<<a.u32(0xbc)<<" hit="<<a.u32(0x1a4)<<" action="<<a.i32(0x508)<<" step="<<a.i32(0x510)<<" depth="<<a.i32(0x608)<<" acting="<<unsigned(a.u8(0x504))<<" phase="<<s.battleModels[slot].clock.phase<<" flip="<<s.battleModels[slot].placement.flip<<" pos="<<s.battleModels[slot].placement.current[0]<<','<<s.battleModels[slot].placement.current[1]<<'\n';}
    // 0.1.220 destination anchors: the menu opens 2 frames earlier (was 4485 / 200 / 200 / 111); HP, RNG, script unchanged.
    require(s.frame==4483 && s.mapId==300 && s.mapGeneration==9 && boundary.empty(),"Exact completed live player menu preparation prefix");
    require(s.battle.actor(0).i32(0x30)==63 && s.battle.actor(5).i32(0x30)==43 && !s.battle.view().u32(0x8134) && !s.battle.actor(0).u8(0x504) && !s.battle.actor(5).u8(0x504),"Damage applied and both original action stacks must finish");
    require(s.battlePersistent.random.used()==6 && s.battleEffects.played==4 && s.battleEffects.released==4 && numberFrames==29 && s.scene.effects->active.empty() && s.scene.effects->animationPool.used.empty() && s.resources.palette.controllers.texture(2).valid,"Actual damage effect must finish and return all five temporary animations");
    require(s.battleScriptRuntime.cursor==108121 && s.battleScriptRuntime.instructions==961 && s.battleScriptRuntime.completedFrames==97 && s.battle.view().i32(0x81c0)==-1,"Actual formation monitor continued through readiness");
    const auto v=s.battle.view();
    require(v.u8(0x6e0d)==1 && v.i32(0x6e18)==1 && v.u64(0x6e20)==battleActorHandle(0) && v.i32(0x6e30)==2 && v.i32(0x6e10)==4,"Real queue actor must open original menu and finish four startup calls");
    require(v.i32(0x7fe8)==1 && v.i32(0x7fec)==1 && !v.u64(0x7ff0) && !s.battle.actor(0).u32(0x1a4) && !(s.battle.actor(0).u32(0xbc)&0x800000U),"Counter cleanup then one original menu pop");
    std::cout<<"MENU commands="<<v.i32(0x6e80)<<" gauge="<<s.battle.actor(0).i32(0x408)<<'/'<<s.battle.actor(0).i32(0x40c)<<" actorScript="<<s.battle.actor(0).i32(0x18)<<" passiveCounter="<<s.battlePersistent.members.at(0).view().i32(0x13c)<<'\n';
    for(int i=0;i<v.i32(0x6e80);++i) {const auto id=v.i32(0x6e84+4*i);std::cout<<"COMMAND "<<id<<" enabled="<<unsigned(v.u8(0x6f84+id))<<'\n';}
    unsigned counters=0,queues=0,starts=0;for(const auto& r:s.lifecycle) {if(r.phase=="BattleScaduleMain.CheckCounter") ++counters;if(r.phase=="BattleMain.GetMenuQueue") ++queues;if(r.phase=="BattleMain.StartBattleMenu") ++starts;}
    require(counters>1 && queues==1 && starts==1 && s.battleMain.completedFrames==198 && s.battleMain.gateCalls==198 && s.battleSchedulerStart.passes==110 && !s.battleMain.schedulerPending,"Original Main/scheduler/menu ordering");
    std::cout<<"OWNERS members="<<s.battlePersistent.members.size()<<" local="<<s.local.size()<<" events="<<s.loop->eventCount()<<" roots="<<s.loop->rootCount()<<" handles="<<s.battle.actor(0).u64(0x648)<<'/'<<s.battle.actor(5).u64(0x648)<<'\n';
    require(s.battleGame.current==4 && s.battle.view().i32(0x7dc4)==150 && s.battlePersistent.members.size()==21 && s.loop->eventCount()==0 && s.battle.actor(0).u64(0x648)==32 && s.battle.actor(5).u64(0x648)==31,"Actual field party and actor provenance survived");
    const auto retained=s.battle.words;const auto count=s.battleEffects.executed;const auto lifecycle=s.lifecycle.size();
    renderBattleStory(s,prepareBattleRenderAssets(s),BattleRenderMode::startupInspection);
    require(s.battle.words==retained && s.battleEffects.executed==count && s.lifecycle.size()==lifecycle,"Menu prefix drawing changed gameplay");
    std::cout<<"1 real New Game counter/readiness/menu corridor, 0 failures\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
