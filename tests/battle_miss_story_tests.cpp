#include "field_story.h"
#include "battle_render.h"
#include "battle_message.h"
#include <iostream>
#include <set>
using namespace seraph;
namespace {
void require(bool ok,const char* why) {if(!ok) throw std::runtime_error(why);}
struct Run {bool counterMiss=false,released=false,returned=false;unsigned missFrame=0,releaseFrame=0;std::string boundary;};
Run run(const std::filesystem::path& root) {
    FieldStoryRuntime s(root);const auto messages=storyMessages(Bytes::load(root/"msg0.msd"),1);
    const auto measure=[](const std::string& t){return int(t.size())*10;};s.fieldStringWidth=measure;
    s.scene.sentenceLayout=[&](int id,int w){return sentenceLines(fieldNameText(messages.records.at(id).text,s.names),w,measure);};
    s.scene.messageLayout=[&](int bank,int id,int w){require(bank==0,"Actual story message bank");const auto& m=messages.records.at(id);return FieldMessageContent{sentenceLines(fieldNameText(m.text,s.names),w,measure),fieldNameText(m.speaker,s.names)};};
    const std::set<unsigned> opening{533,700,800,1360,2000,2200,3000,3200,3600,3800,4000,4200};
    const std::set<unsigned> menu{4488,4510,4686,4708,4862,4884};
    Run result;int missController=-1;std::vector<unsigned> commands;bool counterSeen=false;unsigned firstBattle=0;std::size_t history=0;
    for(unsigned t=0;t<5100;++t) {
        bool confirm=opening.count(s.frame)!=0;
        if(menu.count(s.frame)) {
            require(s.battleGame.current==4 && s.battle.view().i32(0x6dfc)==2 && s.battle.view().u8(0x6e0d),"Scheduled input must reach a real open battle menu");
            confirm=true;commands.push_back(s.frame);
        }
        const auto enemyHp=s.battle.actor(5).i32(0x30);const auto message=battleTopMessageText(s.battle);
        if(message && message->find("Counter")!=std::string::npos) counterSeen=true;
        try{s.tick(confirm?0x100000U:0U,confirm);}catch(const Unsupported& e){result.boundary=e.what();break;}
        if(!firstBattle && s.battleGame.current==4) firstBattle=s.frame;
        for(;history<s.battleEffects.history.size();++history) {
            const auto& effect=s.battleEffects.history[history];if(effect[0]!=0 || effect[1]!=1) continue;
            const auto text=battleTopMessageText(s.battle);const bool counter=text && text->find("Counter")!=std::string::npos;
            std::cout<<"MISS frame="<<s.frame<<" BCframe="<<s.battle.view().u32(0)<<" RNG="<<s.battlePersistent.random.used()<<" counter="<<counter<<" HP="<<s.battle.actor(0).i32(0x30)<<','<<s.battle.actor(5).i32(0x30)<<" turns="<<s.battle.actor(0).i32(0x19c)<<','<<s.battle.actor(5).i32(0x19c)<<'\n';
            if(!counter || result.counterMiss) continue;
            result.counterMiss=true;result.missFrame=s.frame;missController=effect[2];
            require(s.frame==4912 && s.mapId==300 && s.battle.view().u32(0)==627 && s.battlePersistent.random.used()==178 && s.battle.actor(0).i32(0x30)==40 && s.battle.actor(5).i32(0x30)==19 && s.battle.actor(0).i32(0x19c)==2 && s.battle.actor(5).i32(0x19c)==4,"Actual automatic Counter miss provenance changed");
            const auto& binding=s.battleEffects.bindings.at(missController);const auto& controller=s.scene.effects->controllers.at(missController);
            require(counterSeen && controller.duration==30 && controller.notCheckPlaying && controller.base==int(s.battle.actor(5).u64(0x648)-1),"Counter miss lost original enemy target/controller ownership");
            require(s.battle.actor(5).i32(0x30)==enemyHp && binding.ownedReferences.empty() && s.resources.systemNumberImage() && s.resources.palette.controllers.texture(2).valid,"Counter miss applied damage or lost borrowed global texture2");
            bool rectangle=false;for(unsigned i=0;i<binding.numberRects.size();++i) if(binding.numberRects[i].visible) {
                const auto& rect=binding.numberRects[i];require(rect.x==8 && rect.y==192 && rect.width==56 && rect.height==16 && !binding.textures[i].empty() && binding.textures[i][0]==2,"Counter miss must display original English atlas rectangle");rectangle=true;
            }
            require(rectangle,"Counter miss has no visible text rectangle");
            const auto words=s.battle.words;const auto random=s.battlePersistent.random.used();renderBattleStory(s,prepareBattleRenderAssets(s),BattleRenderMode::startupInspection);
            require(words==s.battle.words && random==s.battlePersistent.random.used(),"Counter miss rendering changed combat state");
        }
        if(result.counterMiss && !result.released && !s.battleEffects.bindings.count(missController)) {
            result.released=true;result.releaseFrame=s.frame;
            require(s.resources.systemNumberImage() && s.resources.palette.controllers.texture(2).valid,"Miss completion disposed borrowed global texture2");
            std::cout<<"MISS_RELEASE frame="<<s.frame<<" elapsed_frames="<<s.frame-result.missFrame<<'\n';
        }
        if(s.battleSceneEnd.completed) {result.returned=true;break;}
    }
    require(result.counterMiss && result.released && result.releaseFrame==4941,"Miss must finish all 30 evaluations including its creation frame");
    require(commands==std::vector<unsigned>(menu.begin(),menu.end()) && firstBattle==4274,"Only the original opening and six real menu confirms may drive this corridor");
    require(s.frame==4951 && s.mapId==300 && s.battleGame.current==4 && s.battlePersistent.random.used()==230 && !result.returned && result.boundary=="BattleScene retained Native BattleScriptExec retained pc=6895 opcode=7 owner=5 selected=5: BSC flag bank 5 key -32767: formation 150 from Map 300","Combat must continue past the miss to the exact next unsupported script operand");
    const auto& script=s.battleScriptRuntime;const auto& pending=script.trace.back();
    require(script.active && script.cursor==6895 && script.machine->pc()==6895 && script.state.ownerSlot==5 && script.state.selectedSlot==5 && pending.pc==6895 && pending.opcode==7 && !pending.completed,"Original BSC cursor and pending command must survive the new boundary");
    const auto& bytes=s.battleScene.script.bytes.data;
    require(std::vector<std::uint8_t>(bytes.begin()+6895,bytes.begin()+6900)==std::vector<std::uint8_t>{7,5,0x80,1,1} && s.battle.view().u8(0x6e7b)==1 && (s.battle.view().u32(0x7dec)&0x100),"Actual FLAG packet remains unexecuted after the preceding victory-bit mutation");
    const auto retainedWords=s.battle.words;const auto retainedFrame=s.frame;const auto retainedRandom=s.battlePersistent.random.used();
    bool stopped=false;try{s.tick();}catch(const Unsupported& e){stopped=e.what()==result.boundary;}
    require(stopped && s.frame==retainedFrame && s.battle.words==retainedWords && s.battlePersistent.random.used()==retainedRandom,"Retry must preserve the new boundary without replaying Counter");
    std::cout<<"RUN battle_start="<<firstBattle<<" end="<<s.frame<<" RNG="<<s.battlePersistent.random.used()<<" counter_miss="<<result.counterMiss<<" released="<<result.released<<" returned="<<result.returned<<" why="<<result.boundary<<"\nINPUTS";
    for(auto n:commands) std::cout<<' '<<n;std::cout<<std::endl;return result;
}
}
int main(int argc,char** argv) {try {
    require(argc==2,"Expected retail assets");
    // Every state and random draw comes from New Game. Only ordinary menu
    // confirms vary from the separate first field/battle/field regression.
    run(argv[1]);std::cout<<"1 actual New Game automatic Counter miss completion corridor, 0 failures\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
