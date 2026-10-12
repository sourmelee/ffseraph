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
    std::string boundary;bool menu=false,target=false,cancelled=false,submitted=false;
    for(unsigned t=0;t<15000;++t) {
        const bool confirm=inputs.count(t)!=0;
        // Select Attack, cancel target, then select and confirm the real enemy.
        const unsigned key=t==4504?0x400000U:confirm?0x100000U:0U;
        try{s.tick(key,confirm && t!=4504);}catch(const Unsupported& e){boundary=e.what();break;}
        if(s.frame==4531) {
            const auto a=s.battle.actor(0),m=s.battlePersistent.members.at(0).view();
            require(!a.u32(0xb4) && !s.battle.view().u32(0x7dec) && m.u8(0xbc)==1 && m.i8(0x30)==0 && s.battleFusions.recipes.size()==50,"Live Fusion gate must use original Sol/member/boot ownership");
        }
        if(s.frame==4532) require(s.battle.actor(0).i32(0x510)==2 && s.battlePersistent.random.used()==61 && s.battleModels[0].placement.current[0]==388,"Original49 unlearned Fusion rolls precede forward movement");
        if(s.frame==4533) require(s.battleModels[0].placement.current[0]==376 && s.battleModels[0].placement.moving,"Forward endpoint still waits for following object tick");
        if(s.frame==4534) require(!s.battleModels[0].placement.moving && s.battle.actor(0).i32(0x510)==2,"Object completion precedes action continuation");
        if(s.frame==4536) require(s.battle.actor(0).i32(0x510)==100 && s.battle.actor(0).i32(0x608)==1 && s.battle.actor(0).i32(0x528)==1,"Original parent owns nested physical attack");
        if(s.frame==4537) require(s.battle.actor(5).i32(0xc8)==-14 && s.battle.actor(5).i32(0x30)==43 && s.battlePersistent.random.used()==64,"Player swing writes pending damage before effect/apply phase");
        if(s.frame==4564) {
            require(s.battle.actor(0).i32(0x30)==55 && s.battle.actor(5).i32(0x30)==29 && s.battle.actor(0).i32(0x608)==-1 && !s.battle.actor(0).u8(0x504) && s.battleModels[0].placement.current[0]==400,"Selected Attack must apply14 and complete its parent/home lifecycle");
            std::cout<<"PLAYER ATTACK complete4564 HP55/29 RNG64, original actors retained\n";
        }
        if(s.frame==4485) {
            menu=true;const auto& l=*s.battleScene.subLists[0];
            require(l.buttons.size()==4 && l.buttons[0]->text=="Attack" && l.buttons[1]->text=="Item" && l.buttons[2]->text=="Defend" && l.buttons[3]->text=="Change","Actual localized retail commands");
            require(s.battleControls.rows[0].heading==s.names.members.at(0) && !l.buttons[0]->active,"Source creates rows before the next enable refresh");
        }
        if(s.frame==4501) {
            target=true;const auto v=s.battle.view();
            std::cout<<"TARGET flags="<<v.u32(0x7c50)<<" mode="<<v.i32(0x7c54)<<" rows="<<s.battleControls.rows[3].values.size()<<" label="<<s.battleScene.subLists[3]->buttons.at(0)->text<<'\n';
            require(v.u8(0x7c4c) && v.i32(0x6e28)==1 && s.battleControls.rows[3].values==std::vector<int>{5},"Attack must choose the real enemy48 slot");
        }
        if(s.frame==4505) {cancelled=true;require(!s.battle.view().u8(0x7c4c) && s.battle.view().u8(0x6e0d) && !s.battle.actor(0).i32(0x474),"Target cancellation must return to command menu without submission");}
        if(s.frame==4513) {
            submitted=true;const auto a=s.battle.actor(0);const auto v=s.battle.view();
            std::cout<<"SUBMIT charge="<<a.i32(0x410)<<'/'<<a.i32(0x414)<<" result="<<a.u32(0xbc)<<" queue="<<v.i32(0x8058)<<'/'<<v.i32(0x805c)<<'\n';
            require(!v.u8(0x6e0d) && !v.u8(0x7c4c) && a.i32(0x474)==1 && a.i32(0x478)==1 && a.i32(0x490)==4 && a.u64(0x4a0)==battleActorHandle(5),"Confirmed Attack did not enter original command work");
            for(const auto& l:s.battleScene.subLists) require(l->buttons.empty(),"EndBattleMenu leaked command/target rows");
        }
    }
    const auto v=s.battle.view();const auto a=s.battle.actor(0);
    std::cout<<"BOUNDARY frame="<<s.frame<<" map="<<s.mapId<<" generation="<<s.mapGeneration<<" why="<<boundary<<"\nSTATE hp="<<a.i32(0x30)<<'/'<<s.battle.actor(5).i32(0x30)<<" RNG="<<s.battlePersistent.random.used()<<" action="<<a.i32(0x508)<<" step="<<a.i32(0x510)<<" depth="<<a.i32(0x608)<<" pending="<<v.i32(0x8134)<<" main="<<s.battleMain.completedFrames<<" gates="<<s.battleMain.gateCalls<<" scene="<<v.u32(0x7dbc)<<" passes="<<s.battleSchedulerStart.passes<<" pc="<<s.battleScriptRuntime.cursor<<" instructions="<<s.battleScriptRuntime.instructions<<" pops="<<s.battleScriptRuntime.completedFrames<<'\n';
    require(menu && target && cancelled && submitted,"Live player input corridor");
    require(s.frame==5285 && s.mapId==300 && s.mapGeneration==9 && boundary=="BattleScene retained before BattleScaduleEnd: formation 150 from Map 300","Exact original battle-end scheduler boundary");
    require(v.i32(0x6dfc)==6 && v.u32(0x7dec)==512 && a.i32(0x30)==10 && s.battle.actor(5).i32(0x30)==23 && s.battlePersistent.random.used()==144,"Script-driven ending must preserve natural HP/control/RNG");
    require(!v.i32(0x8134) && a.i32(0x608)==-1 && !a.u8(0x504) && !s.battle.actor(5).u8(0x504),"Actions complete before phase6");
    require(s.battleMain.completedFrames==1000 && s.battleMain.gateCalls==1001 && v.u32(0x7dbc)==1011 && s.battleSchedulerStart.passes==713 && s.battleScriptRuntime.cursor==108121 && s.battleScriptRuntime.instructions==6111 && s.battleScriptRuntime.completedFrames==615,"Exact ending scheduler/script evidence");
    require(s.battlePersistent.members.size()==21 && s.local.size()==7 && s.loop->eventCount()==33 && s.loop->rootCount()==1 && a.u64(0x648)==32 && s.battle.actor(5).u64(0x648)==31 && s.resources.palette.controllers.texture(14).valid && s.resources.palette.controllers.texture(19).valid,"Real party/field/event/image owners survive selected attack");
    const auto words=s.battle.words;const auto rng=s.battlePersistent.random.used();const auto lifecycle=s.lifecycle.size();
    try{s.tick();throw std::runtime_error("Retained battle-end boundary advanced");}catch(const Unsupported&){}
    require(words==s.battle.words && rng==s.battlePersistent.random.used() && lifecycle==s.lifecycle.size(),"Retained retry replayed action or completion");
    renderBattleStory(s,prepareBattleRenderAssets(s),BattleRenderMode::startupInspection);
    require(words==s.battle.words && rng==s.battlePersistent.random.used(),"Rendering changed gameplay");
    bool ended=false;
    for(const auto& t:s.battleScriptRuntime.trace) if(t.pc==108119 && t.opcode==0xf0 && t.completed) {
        ended=true;std::cout<<"SCRIPT END pc="<<t.pc<<" opcode="<<t.opcode<<" next="<<t.next<<" owner="<<t.owner<<'\n';
    }
    require(ended,"Actual formation monitor must request phase6 through retail f0");
    std::cout<<"1 actual New Game player Attack to scripted battle-end corridor, 0 failures\n";
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
