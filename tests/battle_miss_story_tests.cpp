#include "field_story.h"
#include "help_story_evidence.h"
#include "battle_render.h"
#include "battle_message.h"
#include <algorithm>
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
    // 0.1.220 destination anchors: menus open 2/4/6 frames earlier (same offsets from each opening) and
    // the Counter miss / battle end 8 frames earlier than 0.1.219. HP, RNG, turns and outcomes unchanged.
    const std::set<unsigned> menu{4486,4508,4682,4704,4856,4878};
    Run result;int missController=-1;std::vector<unsigned> commands;bool counterSeen=false,flagCompleted=false,reloaded=false,healed=false;unsigned firstBattle=0;std::size_t history=0;
    HelpStoryEvidence help;bool zoomReached=false;
    SceneEffectStoryEvidence sceneEffect;sceneEffect.attach(s,root,7844);
    ActorStateStoryEvidence actorState;actorState.attach(s,root,7857,sceneEffect);unsigned inputFrame=0;
    for(unsigned t=0;t<12000;++t) {
        if(s.frame==7844) {
            verifyHelpZoomPacket(root);
            require(s.mapId==1 && s.mapGeneration==12 && s.work.selection[17]==3072,"Actual zoom entry/default ownership changed");zoomReached=true;
        }
        bool confirm=opening.count(s.frame)!=0 || (result.returned && s.frame>=5032 && (s.frame+8)%120==0);
        if(menu.count(s.frame)) {
            require(s.battleGame.current==4 && s.battle.view().i32(0x6dfc)==2 && s.battle.view().u8(0x6e0d),"Scheduled input must reach a real open battle menu");
            confirm=true;commands.push_back(s.frame);
        }
        const auto enemyHp=s.battle.actor(5).i32(0x30);const auto message=battleTopMessageText(s.battle);
        if(message && message->find("Counter")!=std::string::npos) counterSeen=true;
        const bool walk=actorState.reached && worldMapInputReady(s);if(walk){require(!s.loop->rootCount(),"Map1 must finish its actual event roots before the direction press");inputFrame=s.frame;confirm=false;std::cout<<"FIELD_INPUT_READY frame="<<inputFrame<<" key=Right\n";break;}
        try{s.tick(walk?0x40000U:confirm?0x100000U:0U,confirm);}catch(const Unsupported& e){result.boundary=e.what();break;}
        help.observe(s,7609);
        if(s.frame==4944) {
            const auto& trace=s.battleScriptRuntime.trace;
            const auto flag=std::find_if(trace.begin(),trace.end(),[](const auto& op){return op.pc==6895 && op.opcode==7;});
            require(flag!=trace.end() && flag->completed && flag->owner==5 && flag->selected==5 && flag->next==6900,"Real pending Counter-route flag must execute before its continuation");
            require(s.battle.view().u8(0x6e7b)==0 && (s.battle.view().u32(0x7dec)&0x100) && s.battle.view().i32(0x6dfc)==6,"Original flag clear and following F0 must reach phase6 with the real result");
            flagCompleted=true;std::cout<<"BYTE_FLAG frame=4943 pc=6895 packet=0705800101 offset=6e7b value=0 phase=6 result="<<s.battle.view().u32(0x7dec)<<'\n';
        }
        if(!firstBattle && s.battleGame.current==4) firstBattle=s.frame;
        for(;history<s.battleEffects.history.size();++history) {
            const auto& effect=s.battleEffects.history[history];if(effect[0]!=0 || effect[1]!=1) continue;
            const auto text=battleTopMessageText(s.battle);const bool counter=text && text->find("Counter")!=std::string::npos;
            std::cout<<"MISS frame="<<s.frame<<" BCframe="<<s.battle.view().u32(0)<<" RNG="<<s.battlePersistent.random.used()<<" counter="<<counter<<" HP="<<s.battle.actor(0).i32(0x30)<<','<<s.battle.actor(5).i32(0x30)<<" turns="<<s.battle.actor(0).i32(0x19c)<<','<<s.battle.actor(5).i32(0x19c)<<'\n';
            if(!counter || result.counterMiss) continue;
            result.counterMiss=true;result.missFrame=s.frame;missController=effect[2];
            require(s.frame==4904 && s.mapId==300 && s.battle.view().u32(0)==619 && s.battlePersistent.random.used()==178 && s.battle.actor(0).i32(0x30)==40 && s.battle.actor(5).i32(0x30)==19 && s.battle.actor(0).i32(0x19c)==2 && s.battle.actor(5).i32(0x19c)==4,"Actual automatic Counter miss provenance changed");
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
        if(s.battleSceneEnd.completed && !result.returned) {
            result.returned=true;
            require(s.frame==4964 && s.battleGame.current==3 && s.battlePersistent.members.at(0).view().i32(0x118)==40 && s.battlePersistent.members.at(0).view().i32(0x11c)==21 && s.battle.view().u32(0x7dec)==0x100 && s.battlePersistent.random.used()==230,"Counter route must save its actual party/result and complete the real field handover");
            require(!s.battleScene.script.references && s.battleScene.script.bytes.data.empty() && s.battleEffects.bindings.empty(),"Counter battle return must release BSC and effect owners");
            require(!s.battleScene.widget && !s.battleScene.list && !s.battleModels[0].data && !s.battleModels[5].data && s.scene.effects->active.empty() && s.scene.effects->objectPool.used.empty(),"Counter battle return must release actual menus, models and effect managers");
            require(s.fieldScene.initialized && s.fieldScene.primitives && s.fieldScene.mainWidget->items.size()==3 && !s.battleGame.requestFlag && s.battleGame.previous==4,"Counter handover must initialize real field owners and commit mode4 to3");
            std::cout<<"FIELD_HANDOVER completed_frame="<<s.frame<<" HP=40 MP=21 result=256 RNG=230\n";
        }
        if(result.returned && s.mapGeneration==10 && !reloaded) {
            reloaded=true;
            require(s.frame==4967 && s.mapId==300 && s.lastLoad && *s.lastLoad==std::array<int,6>{300,-1,0,0,0,1},"Counter path must execute its actual pending Map300 reload");
            require(s.loop->rootCount()==0 && s.loop->eventCount()==33 && s.local.size()==7 && s.scene.nextFrameTriggers.empty(),"Reload must rebuild event roots and discard old battle triggers");
            require(s.resources.chips()[0] && s.resources.characters()[0].asset && !s.battleOpeningStage && !s.fieldSceneReleased && s.battlePersistent.members.at(0).view().i32(0x118)==40,"Reload must create real field images while retaining actual battle HP");
            std::cout<<"RELOAD completed_frame="<<s.frame<<" words=300,-1,0,0,0,1 roots=0 events=33 HP=40\n";
        }
        if(reloaded && !healed && s.battlePersistent.members.at(0).view().i32(0x118)==71) {
            const auto& trace=s.loop->trace();
            require(s.frame==4968 && std::any_of(trace.begin(),trace.end(),[](const auto& op){return op.event==6 && op.block==5 && op.sourceOffset==5146;}),"Only the rebuilt story FullHeal may restore Sol after Counter");
            healed=true;std::cout<<"FULL_HEAL completed_frame="<<s.frame<<" event=6 block=5 payload=5146 HP=71\n";
        }
    }
    require(result.counterMiss && result.released && result.releaseFrame==4933,"Miss must finish all 30 evaluations including its creation frame");
    require(commands==std::vector<unsigned>(menu.begin(),menu.end()) && firstBattle==4274,"Only the original opening and six real menu confirms may drive this corridor");
    require(flagCompleted && result.returned && reloaded && healed,"Live Counter route must execute the flag, return, reload and resume actual story");
    std::cout<<"MEMBER_CONTINUED frame="<<s.frame<<" map="<<s.mapId<<" generation="<<s.mapGeneration<<" mode="<<s.work.miniMapMode<<" zoom="<<s.work.selection[17]<<","<<s.work.selection[18]<<","<<s.work.selection[19]<<","<<s.work.selection[20]<<","<<s.work.selection[21]<<" why="<<result.boundary<<std::endl;
    require(zoomReached && s.work.selection[17]==3072 && s.work.selection[18]==3072 && s.work.selection[19]==3072 && !s.work.selection[20] && !s.work.selection[21],"Actual map zoom must execute original state stores");
    require(help.requested && help.opened && help.closed && help.resumed && help.openFrame==7619 && help.closeFrame==7798,"Counter route must complete real Help ownership and resume its retained root");
    require(inputFrame==s.frame && s.frame==7858 && s.mapId==1 && s.mapGeneration==12 && result.boundary.empty(),"Retain the existing input-ready checkpoint before separately verified walking");
    actorState.verify();
    require(s.lastLoad && *s.lastLoad==std::array<int,6>{1,0,66,84,1,0} && s.scene.partyMembers->ids()==std::array<int,8>{0,6,-1,7,-1,-1,-1,-1},"Counter route must enter Map1 through its actual request with the story party");
    const auto& player=s.actors->at(0);
    require(s.controlMember==0 && player[FieldActor::id]==125 && player[FieldActor::layer]==0 && player[FieldActor::x]==66 && player[FieldActor::y]==84 && player[FieldActor::moveDirection]==1 && s.resources.chips()[0] && s.resources.characters()[5].asset && s.characterAnimations[0].data,"Map1 destination must own real player, chip, image and animation data");
    require(s.battle.view().u32(0x7dec)==0x100 && s.battlePersistent.random.used()==230 && s.battlePersistent.members.at(0).view().i32(0x118)==71 && s.battlePersistent.members.at(0).view().i32(0x11c)==21,"Story must preserve the real Counter result/RNG and story-restored party");
    std::cout<<"STATE phase="<<s.battle.view().i32(0x6dfc)<<" step="<<s.battle.view().i32(0x6e00)<<" HP="<<s.battle.actor(0).i32(0x30)<<','<<s.battle.actor(5).i32(0x30)<<" persistentHP="<<s.battlePersistent.members.at(0).view().i32(0x118)<<" result="<<s.battle.view().u32(0x7dec)<<" map="<<s.mapId<<" generation="<<s.mapGeneration<<'\n';
    for(const auto& op:s.loop->trace()) std::cout<<"FIELD_TRACE event="<<op.event<<" block="<<op.block<<" payload="<<op.sourceOffset<<'\n';
    const auto retainedWords=s.battle.words;const auto retainedFrame=s.frame;const auto retainedRandom=s.battlePersistent.random.used();
    const auto retainedMembers=s.battlePersistent.members;const auto retainedParty=s.scene.partyMembers->ids();const auto retainedLifecycle=s.lifecycle.size();
    if(!result.boundary.empty()) {
        bool stopped=false;try{s.tick();}catch(const Unsupported& e){stopped=e.what()==result.boundary;}
        require(stopped && s.frame==retainedFrame && s.battle.words==retainedWords && s.battlePersistent.random.used()==retainedRandom,"Retry must preserve the new boundary without replaying Counter");
        require(s.scene.partyMembers->ids()==retainedParty && s.lifecycle.size()==retainedLifecycle,"Retry must preserve party and completed lifecycle");
        for(const auto& [id,member]:retainedMembers) require(s.battlePersistent.members.at(id).words==member.words,"Retry changed persistent member words");
    }
    std::cout<<"RUN battle_start="<<firstBattle<<" end="<<s.frame<<" RNG="<<s.battlePersistent.random.used()<<" counter_miss="<<result.counterMiss<<" released="<<result.released<<" returned="<<result.returned<<" why="<<result.boundary<<"\nINPUTS";
    for(auto n:commands) std::cout<<' '<<n;std::cout<<std::endl;return result;
}
}
int main(int argc,char** argv) {try {
    require(argc==2,"Expected retail assets");
    // Every state and random draw comes from New Game. Only ordinary menu
    // confirms vary from the separate first field/battle/field regression.
    run(argv[1]);std::cout<<"1 actual New Game automatic Counter through battle/field/story corridor, 0 failures\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
