#include "field_story.h"
#include "battle_render.h"
#include <iostream>
#include <set>
using namespace seraph;
void require(bool ok,const char* why){if(!ok) throw std::runtime_error(why);}
int main(int argc,char** argv){try {
    if(argc!=2) throw std::runtime_error("Expected retail assets");
    FieldStoryRuntime s(argv[1]);const auto messages=storyMessages(Bytes::load(std::filesystem::path(argv[1])/"msg0.msd"),1);
    s.scene.sentenceLayout=[&](int id,int w){return sentenceLines(fieldNameText(messages.records.at(id).text,s.names),w,[](const auto& t){return int(t.size())*10;});};
    s.scene.messageLayout=[&](int bank,int id,int w){require(bank==0,"message bank");const auto& m=messages.records.at(id);return FieldMessageContent{sentenceLines(fieldNameText(m.text,s.names),w,[](const auto& t){return int(t.size())*10;}),fieldNameText(m.speaker,s.names)};};
    const std::set<unsigned> inputs{533,700,800,1360,2000,2200,3000,3200,3600,3800,4000,4200,4500,4504,4508,4512};
    std::string boundary;bool began=false;unsigned sceneRequested=0;
    std::optional<BattleRenderAssets> assets;std::optional<MemberStatusImage> member;
    std::vector<int> objects;std::size_t scripts=0;
    for(unsigned t=0;t<15000;++t) {
        if(s.frame==5285) {
            began=true;assets=prepareBattleRenderAssets(s);member=s.battlePersistent.members.at(0);
            objects=s.scene.effects->objectPool.used;scripts=s.battleScene.script.bytes.data.size();
            require(s.battle.view().i32(0x6dfc)==6 && s.battle.view().i32(0x6e00)==0 && s.battle.actor(0).i32(0x30)==10 && s.battle.actor(5).i32(0x30)==23 && s.battlePersistent.random.used()==144,"Exact0.1.81 live starting prefix");
        }
        const bool confirm=inputs.count(t)!=0;const unsigned key=t==4504?0x400000U:confirm?0x100000U:0U;
        try{s.tick(key,confirm && t!=4504);}catch(const Unsupported& e){boundary=e.what();break;}
        if(s.frame>=5285) {
            const auto v=s.battle.view();
            std::cout<<"END tick="<<s.frame<<" scene="<<v.i32(0x6de8)<<'/'<<v.i32(0x6dec)<<" phase="<<v.i32(0x6dfc)<<'/'<<v.i32(0x6e00)<<" screen="<<v.u32(0xa8)<<" fade="<<v.i32(0xbc)<<'/'<<v.i32(0xc0)<<" wait="<<v.u32(0x7df4)<<" passes="<<s.battleSchedulerStart.passes<<'\n';
            if(v.i32(0x6dec)==4) sceneRequested=s.frame;
            if(s.frame==5286) require(v.u32(0xa8)==3 && v.i32(0xbc)==14 && v.i32(0xc0)==15 && (v.u32(0x7df4)&32) && battleScreenColor(s.battle,0xa8)==17U,"Original fade begins and executes in the same BattleMain frame");
            if(member) require(s.battlePersistent.members.at(0).words==member->words,"Persistent writeback must wait for EndBattle scene4");
        }
    }
    const auto v=s.battle.view(),a=s.battle.actor(0),m=s.battlePersistent.members.at(0).view();
    std::cout<<"BOUNDARY frame="<<s.frame<<" map="<<s.mapId<<" generation="<<s.mapGeneration<<" why="<<boundary
        <<"\nSTATE game="<<s.battleGame.current<<'/'<<s.battleGame.requested<<" flag="<<unsigned(s.battleGame.requestFlag)<<" scene="<<v.i32(0x6de8)<<'/'<<v.i32(0x6dec)<<" requested_at="<<sceneRequested
        <<" HP="<<a.i32(0x30)<<'/'<<s.battle.actor(5).i32(0x30)<<" persistent="<<m.i32(0x118)<<'/'<<m.i32(0x11c)<<" status="<<m.u32(0x120)<<" RNG="<<s.battlePersistent.random.used()
        <<" main="<<s.battleMain.completedFrames<<" gates="<<s.battleMain.gateCalls<<" scene_count="<<v.u32(0x7dbc)<<" passes="<<s.battleSchedulerStart.passes
        <<" effects="<<s.scene.effects->active.size()<<" bindings="<<s.battleEffects.bindings.size()<<" objects="<<s.scene.effects->objectPool.used.size()<<'\n';
    require(began && s.battleEnd.completed && s.battleEnd.stage==9 && boundary=="Battle ended; retained before ChangeMainFunc / BattleSceneEnd / FieldSceneInit","Original EndBattle must complete before the same-frame mode-change boundary");
    require(s.frame==5302 && sceneRequested==5302 && s.mapId==300 && s.mapGeneration==9,"Exact live ending frame and retained destination state");
    require(s.battleGame.current==4 && s.battleGame.requested==3 && !s.battleGame.requestFlag && !v.u64(0x6de8) && v.u32(0x7dec)==0x200 && !v.u32(0x7de8),"Original ModeChange stores/result preservation; current field mode not fabricated");
    require(m.i32(0x118)==10 && m.i32(0x11c)==21 && m.u32(0x120)==0 && !m.u8(0xb0) && a.i32(0x30)==10 && s.battle.actor(5).i32(0x30)==23 && s.battlePersistent.random.used()==144,"Script end saves actual party HP/MP without victory rewards or recovery");
    auto expected=*member;auto e=expected.view();e.put32(0x118,10);e.put32(0x11c,21);e.put8(0xb0,0);e.put32(0x120,0);
    require(s.battlePersistent.members.at(0).words==expected.words,"Writeback must preserve every unrelated persistent member word");
    require(s.scene.soundReservation && s.scene.soundReservation->id==0 && s.scene.soundReservation->mode==0 && !s.scene.playingBgm && !s.scene.soundReservation->restart.has_value(),"Original ending BGM reservation preserves unknown backend playback state");
    require(s.resources.systemNumberImage() && s.resources.palette.controllers.texture(2).valid,"Global system number texture survives ending");
    for(int i=12;i<512;++i) require(!s.resources.palette.controllers.texture(i).valid && !s.resources.palette.controllers.controller(i).flags,"Battle images/palettes must be disposed");
    require(!s.resources.battleBackground() && !s.resources.battleCharacters()[0] && !s.resources.battleEnemies()[0] && !s.battleEnemies.templates[0].controllers[0].data,"Embedded enemy animation and actual image owners released");
    require(s.battleModels[0].data && s.battleModels[5].data && s.scene.effects->objectPool.used==objects && s.battleScene.widget && s.battleScene.list && s.battleScene.script.references==1 && s.battleScene.script.bytes.data.size()==scripts,"Scene objects/menus/BSC are retained until BattleSceneEnd, not destroyed during EndBattle");
    require(s.battlePersistent.members.size()==21 && s.local.size()==7 && s.loop->eventCount()==33 && s.loop->rootCount()==1 && a.u64(0x648)==32 && s.battle.actor(5).u64(0x648)==31,"Field, party and actor provenance survives battle cleanup");
    std::vector<std::string> order;for(const auto& row:s.lifecycle) if(row.frame==s.frame) order.push_back(row.phase);
    const std::vector<std::string> expectedOrder{"BattleScene.caller","EndBattle.clearStartFlags","EndBattle.EndBottomMessage","EndBattle.writeBackParty","EndBattle.releaseActorAnimations","EndBattle.disposeImages12..511","EndBattle.resetSceneAndReturnMode","EndBattle.reserveBGM","EndBattle.releaseMemoryList5","EndBattle.ModeChange","BattleScene.PaletteSync"};
    require(order==expectedOrder,"Same-frame exact ending/palette order; no draw preparation after image disposal");
    const auto words=s.battle.words;const auto persistent=s.battlePersistent.members.at(0).words;const auto lifecycle=s.lifecycle.size();
    try{s.tick();throw std::runtime_error("Retained ending boundary advanced");}catch(const Unsupported&){}
    const auto image=renderBattleStory(s,*assets,BattleRenderMode::startupInspection);
    require(words==s.battle.words && persistent==s.battlePersistent.members.at(0).words && lifecycle==s.lifecycle.size() && s.battlePersistent.random.used()==144,"Retry/draw must not replay cleanup or mutate retained state");
    require(image.commands.empty() && image.actors.empty() && image.pixels.rgba[0]==0 && image.pixels.rgba[3]==255,"Retained opaque ending must not resurrect released images");
    std::cout<<"1 actual New Game through scripted EndBattle corridor, 0 failures\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
