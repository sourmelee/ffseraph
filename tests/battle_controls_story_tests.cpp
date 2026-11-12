#include "field_story.h"
#include "battle_render.h"
#include "battle_hud.h"
#include "story_save.h"
#include <algorithm>
#include <iostream>
#include <set>
using namespace seraph;
void require(bool ok,const char* why){if(!ok) throw std::runtime_error(why);}
int main(int argc,char** argv){try {
    if(argc!=2) throw std::runtime_error("Expected retail assets");
    FieldStoryRuntime s(argv[1]);const auto messages=storyMessages(Bytes::load(std::filesystem::path(argv[1])/"msg0.msd"),1);
    s.scene.sentenceLayout=[&](int id,int w){return sentenceLines(fieldNameText(messages.records.at(id).text,s.names),w,[](const auto& t){return int(t.size())*10;});};
    s.scene.messageLayout=[&](int bank,int id,int w){require(bank==0,"message bank");const auto& m=messages.records.at(id);return FieldMessageContent{sentenceLines(fieldNameText(m.text,s.names),w,[](const auto& t){return int(t.size())*10;}),fieldNameText(m.speaker,s.names)};};
    const std::set<unsigned> inputs{533,700,800,1360,2000,2200,3000,3200,3600,3800,4000,4200,4498,4502,4506,4510};
    const auto hudAssets=prepareBattleHudAssets(argv[1]);unsigned hudViews=0;
    std::string boundary;bool menu=false,target=false,cancelled=false,submitted=false;
    for(unsigned t=0;t<4527;++t) {
        const bool confirm=inputs.count(t)!=0;
        // Select Attack, cancel target, then select and confirm the real enemy.
        const unsigned key=t==4502?0x400000U:confirm?0x100000U:0U;
        try{s.tick(key,confirm && t!=4502);}catch(const Unsupported& e){boundary=e.what();break;}
        if(s.frame==4483 || s.frame==4499 || s.frame==4503 || s.frame==4511){
            const auto before=storyStateFingerprint(s);const bool targets=s.battle.view().u8(0x7c4c)!=0;
            const auto hud=battlePartyHud(s.battle,5,hudAssets.animation,targets,[&](int id){return s.names.members.at(id);},[&](int id){return s.battleSystemMessage(id);});
            require(!hud.empty() && hud.front().rect==std::array<int,4>{targets?0:168,275,targets?640:472,109},"Live normal/target HUD must use original bottom layout");
            require(std::any_of(hud.begin(),hud.end(),[&](const auto& d){return d.kind==BattleHudKind::text && d.text==std::to_string(s.battle.actor(0).i32(0x30));}),"HUD must read actual in-battle HP");
            const auto enemies=battleEnemyHud(s.battle,[&](int id){return s.battleControls.enemies.at(id);});require(enemies.size()>1,"Live encounter enemy label");
            require(storyStateFingerprint(s)==before,"HUD must not change any runtime owner, RNG or input state");++hudViews;
        }
        if(s.frame==4483) {
            menu=true;const auto& l=*s.battleScene.subLists[0];
            require(l.buttons.size()==4 && l.buttons[0]->text=="Attack" && l.buttons[1]->text=="Item" && l.buttons[2]->text=="Defend" && l.buttons[3]->text=="Change","Actual localized retail commands");
            require(s.battleControls.rows[0].heading==s.names.members.at(0) && !l.buttons[0]->active,"Source creates rows before the next enable refresh");
        }
        if(s.frame==4499) {
            target=true;const auto v=s.battle.view();
            std::cout<<"TARGET flags="<<v.u32(0x7c50)<<" mode="<<v.i32(0x7c54)<<" rows="<<s.battleControls.rows[3].values.size()<<" label="<<s.battleScene.subLists[3]->buttons.at(0)->text<<'\n';
            require(v.u8(0x7c4c) && v.i32(0x6e28)==1 && s.battleControls.rows[3].values==std::vector<int>{5},"Attack must choose the real enemy48 slot");
        }
        if(s.frame==4503) {cancelled=true;require(!s.battle.view().u8(0x7c4c) && s.battle.view().u8(0x6e0d) && !s.battle.actor(0).i32(0x474),"Target cancellation must return to command menu without submission");}
        if(s.frame==4511) {
            submitted=true;const auto a=s.battle.actor(0);const auto v=s.battle.view();
            std::cout<<"SUBMIT charge="<<a.i32(0x410)<<'/'<<a.i32(0x414)<<" result="<<a.u32(0xbc)<<" queue="<<v.i32(0x8058)<<'/'<<v.i32(0x805c)<<'\n';
            require(!v.u8(0x6e0d) && !v.u8(0x7c4c) && a.i32(0x474)==1 && a.i32(0x478)==1 && a.i32(0x490)==4 && a.u64(0x4a0)==battleActorHandle(5),"Confirmed Attack did not enter original command work");
            for(const auto& l:s.battleScene.subLists) require(l->buttons.empty(),"EndBattleMenu leaked command/target rows");
        }
    }
    const auto v=s.battle.view();const auto a=s.battle.actor(0);
    std::cout<<"BOUNDARY frame="<<s.frame<<" map="<<s.mapId<<" generation="<<s.mapGeneration<<" why="<<boundary<<"\nSTATE hp="<<a.i32(0x30)<<'/'<<s.battle.actor(5).i32(0x30)<<" RNG="<<s.battlePersistent.random.used()<<" menu="<<unsigned(v.u8(0x6e0d))<<" playerAction="<<a.i32(0x508)<<" step="<<a.i32(0x510)<<" depth="<<a.i32(0x608)<<" pending="<<v.i32(0x8134)<<" main="<<s.battleMain.completedFrames<<" gates="<<s.battleMain.gateCalls<<" scene="<<v.u32(0x7dbc)<<" passes="<<s.battleSchedulerStart.passes<<" pc="<<s.battleScriptRuntime.cursor<<" instructions="<<s.battleScriptRuntime.instructions<<" pops="<<s.battleScriptRuntime.completedFrames<<'\n';
    require(menu && target && cancelled && submitted && hudViews==4,"Real opening did not traverse command/cancel/target/submit/HUD");
    // 0.1.220 destination anchors: the enemy's hit knockback no longer slides Sol, so the menu opens
    // 2 frames and Sol's action starts 4 frames earlier (was 4481 / 4531). HP, RNG and script unchanged.
    require(s.frame==4527 && s.mapId==300 && s.mapGeneration==9 && boundary.empty(),"Completed prefix before player action entry");
    require(a.i32(0x508)==10 && !a.i32(0x510) && !a.i32(0x608) && a.u8(0x504)==1 && v.i32(0x8134)==1 && v.i32(0x8138)==0,"Original scheduler must start Sol's queued command");
    require(a.i32(0x418)==1 && a.i32(0x420)==1 && a.i32(0x434)==4 && a.u64(0x448)==battleActorHandle(5),"Scheduler copied the confirmed pass into actual action work");
    require(a.i32(0x30)==55 && s.battle.actor(5).i32(0x30)==43 && s.battlePersistent.random.used()==12,"Enemy continued naturally during player's menu interval");
    require(s.battleMain.completedFrames==242 && s.battleMain.gateCalls==242 && v.u32(0x7dbc)==252 && s.battleSchedulerStart.passes==130 && s.battleScriptRuntime.cursor==108121 && s.battleScriptRuntime.instructions==1057 && s.battleScriptRuntime.completedFrames==107,"Exact live frame/scheduler/script evidence");
    require(s.battlePersistent.members.size()==21 && s.local.empty() && s.loop->eventCount()==0 && s.loop->rootCount()==0 && s.battle.actor(0).u64(0x648)==32 && s.battle.actor(5).u64(0x648)==31 && s.resources.palette.controllers.texture(14).valid && s.resources.palette.controllers.texture(19).valid,"Party and battle owners survive; old field event roots were released at scene exit");
    const auto words=s.battle.words;const auto rng=s.battlePersistent.random.used();
    renderBattleStory(s,prepareBattleRenderAssets(s),BattleRenderMode::startupInspection);
    require(words==s.battle.words && rng==s.battlePersistent.random.used(),"Drawing changed selected action");
    std::cout<<"1 real New Game command/target/cancel/charge corridor, 0 failures\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
