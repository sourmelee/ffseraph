#include "field_story.h"
#include "help_story_evidence.h"
#include "battle_render.h"
#include "field_story_render.h"
#include <iostream>
#include <set>
#include <iomanip>
using namespace seraph;
void require(bool ok,const char* why){if(!ok) throw std::runtime_error(why);}
int main(int argc,char** argv){try {
    require(argc==2,"Expected retail assets");FieldStoryRuntime s(argv[1]);
    const auto constants=Bytes::load(std::filesystem::path(argv[1])/"field_constant.dat");
    const auto messages=storyMessages(Bytes::load(std::filesystem::path(argv[1])/"msg0.msd"),1);
    const auto measure=[](const std::string& t){return int(t.size())*10;};s.fieldStringWidth=measure;
    s.scene.sentenceLayout=[&](int id,int w){return sentenceLines(fieldNameText(messages.records.at(id).text,s.names),w,measure);};
    s.scene.messageLayout=[&](int bank,int id,int w){require(bank==0,"message bank");const auto& m=messages.records.at(id);return FieldMessageContent{sentenceLines(fieldNameText(m.text,s.names),w,measure),fieldNameText(m.speaker,s.names)};};
    const std::set<unsigned> inputs{533,700,800,1360,2000,2200,3000,3200,3600,3800,4000,4200,4498,4502,4506,4510};
    std::string boundary;bool began=false,returned=false,reloaded=false,healed=false,joined=false,entered=false,blankMotor=false;unsigned sceneRequested=0;
    std::map<int,MemberStatusImage> beforeHeal,beforeJoin;
    FieldAnimationBinding joinAnimation;int joinImage=-1;
    std::optional<MemberStatusImage> member;std::array<FieldActor,64> fieldActors{};
    int look=-1;std::optional<FieldMapReferences> references;
    HelpStoryEvidence help;bool zoomReached=false;
    SceneEffectStoryEvidence sceneEffect;sceneEffect.attach(s,argv[1],8198);
    // 0.1.220 destination anchors: the menu opens 2 frames and the battle ends 14 frames earlier than
    // 0.1.219; every later frame (and the 120-tick confirm cadence) moves by -14. Outcomes unchanged.
    ActorStateStoryEvidence actorState;actorState.attach(s,argv[1],8211,sceneEffect);unsigned inputFrame=0;
    for(unsigned t=0;t<16000;++t) {
        if(s.frame==8198) {
            verifyHelpZoomPacket(argv[1]);
            require(s.mapId==1 && s.mapGeneration==12 && s.work.selection[17]==3072,"Actual zoom entry/default ownership changed");zoomReached=true;
        }
        if(s.frame==7922) {
            require(s.mapId==300 && s.scene.mapChange && s.scene.mapChange->load && *s.scene.mapChange->load==std::array<int,6>{301,0,0,0,1,0},"Map301 must originate from the live pending story request");
        }
        if(s.frame==7856) {
            beforeJoin=s.battlePersistent.members;joinAnimation=s.characterAnimations[0];joinImage=s.actors->at(0)[FieldActor::image];
            require(s.mapId==300 && s.mapGeneration==10 && s.controlMember==0 && s.scene.partyMembers->ids()==std::array<int,8>{0,-1,-1,-1,-1,-1,-1,-1},"Actual party-join starting boundary");
        }
        if(s.frame==5292) {
            beforeHeal=s.battlePersistent.members;
            require(beforeHeal.at(0).view().i32(0x118)==10 && beforeHeal.at(0).view().i32(0x11c)==21,"FullHeal must start from actual battle writeback");
        }
        if(s.frame==5271) {
            began=true;member=s.battlePersistent.members.at(0);
            for(unsigned i=0;i<64;++i) fieldActors[i]=s.actors->at(i);
            look=s.lookActorSlot;references=s.banks.map;
            require(s.battle.view().i32(0x6dfc)==6 && s.battle.actor(0).i32(0x30)==10 && s.battle.actor(5).i32(0x30)==23 && s.battlePersistent.random.used()==144,"Exact live ending prefix");
            require(s.fieldSceneReleased && s.local.empty() && !s.loop->eventCount() && !s.loop->rootCount() && s.map.layers.empty(),"Old map/events released before battle");
        }
        const bool walk=actorState.reached && worldMapInputReady(s);if(walk){require(!s.loop->rootCount(),"Map1 must finish its actual event roots before the direction press");inputFrame=s.frame;std::cout<<"FIELD_INPUT_READY frame="<<inputFrame<<" key=Right\n";break;}
        const bool confirm=!walk && (inputs.count(t)!=0 || (t>5292 && (t+14)%120==0));
        const unsigned key=walk?0x40000U:t==4502?0x400000U:confirm?0x100000U:0U;
        try{s.tick(key,confirm && t!=4502);}catch(const Unsupported& e){boundary=e.what();break;}
        help.observe(s,7963);
        if(s.frame==7924) {
            const auto& player=s.actors->at(0);
            require(s.mapId==301 && player[FieldActor::layer]==0 && player[FieldActor::x]==0 && player[FieldActor::y]==0 && player[FieldActor::elapsed]==1 && !s.retainedBoundary,"Actual blank-map actor motor must complete without skipping the layer query");
            blankMotor=true;std::cout<<"BLANK_MOTOR frame=7923 layer=0 cell=0,0 elapsed=1 chip0_effect=0\n";
        }
        if(s.mapGeneration==11 && !entered) {
            require(s.frame==7923 && s.mapId==301 && s.lastLoad && *s.lastLoad==std::array<int,6>{301,0,0,0,1,0},"Actual Map301 entry frame/request");
            require(!s.loop->rootCount() && s.loop->eventCount()==28 && s.local.size()==2,"Map301 installs real local/common events before boot execution");
            require(s.map.start.width==2 && s.map.start.height==2 && s.map.layers.size()==4 && s.map.images.ids[0]==2 && s.resources.chips()[0] && s.resources.characters()[0].asset && s.characterAnimations[0].data,"Real destination map/chip/control image and animation ownership");
            const auto& player=s.actors->at(0);
            require(player[FieldActor::id]==125 && player[FieldActor::layer]==0 && player[FieldActor::x]==0 && player[FieldActor::y]==0 && player[FieldActor::moveDirection]==1 && s.controlMember==0,"Destination preserves requested direction1 instead of header default0");
            std::vector<std::string> order;for(const auto& row:s.lifecycle) if(row.frame==7922) order.push_back(row.phase);
            const auto release=std::find(order.begin(),order.end(),"ReleaseProcess.begin"),reset=std::find(order.begin(),order.end(),"MapSelectReset"),load=std::find(order.begin(),order.end(),"LoadMap.begin");
            require(release!=order.end() && reset!=order.end() && load!=order.end() && release<reset && reset<load && order.back()=="ModeInit.complete","Real release/init/map-select/load lifecycle order");
            entered=true;std::cout<<"MAP301 load_frame=7922 request=301,0,0,0,1,0 locals=2 events=28 roots=0 chip=2 player=125 direction=1\n";
        }
        if(s.frame==7857) {
            auto expected=beforeJoin;expected.at(6).view().put32(0x134,1);expected.at(7).view().put32(0x134,0);
            for(const auto& [id,image]:expected) require(s.battlePersistent.members.at(id).words==image.words,"Actual joins preserve every unrelated persistent member byte");
            require(s.scene.partyMembers->ids()==std::array<int,8>{0,6,-1,7,-1,-1,-1,-1} && s.controlMember==0,"Diana/Glaive occupy actual requested slots without replacing Sol");
            require(s.characterAnimations[0].data==joinAnimation.data && s.characterAnimations[0].textures==joinAnimation.textures && s.actors->at(0)[FieldActor::image]==joinImage,"Joining behind Sol must preserve his image/animation owners");
            const auto& trace=s.loop->trace();const auto first=std::find_if(trace.begin(),trace.end(),[](const auto& l){return l.event==6 && l.block==112 && l.sourceOffset==5900;});
            require(first!=trace.end() && std::next(first)!=trace.end() && std::next(first)->event==6 && std::next(first)->block==113 && std::next(first)->sourceOffset==5908,"Both original party joins execute in the same root and frame");
            joined=true;std::cout<<"JOINS frame=7856 event=6 blocks=112,113 payloads=5900,5908 party=0,6,-1,7,-1,-1,-1,-1 control=0 members="<<expected.size()<<'\n';
        }
        if(s.frame==5293) {
            auto expected=beforeHeal;auto player=expected.at(0).view();
            player.put32(0x118,71);player.put32(0x11c,21);player.put32(0x120,0);
            for(const auto& [id,image]:expected) require(s.battlePersistent.members.at(id).words==image.words,"Live FullHeal must change only current-party HP/MP/status");
            require(s.scene.partyMembers->ids()==std::array<int,8>{0,-1,-1,-1,-1,-1,-1,-1},"FullHeal preserves actual current lineup");
            const auto at=s.loop->trace();const auto fullHeal=std::find_if(at.begin(),at.end(),[](const auto& l){return l.event==6 && l.block==5 && l.sourceOffset==5146;});
            require(fullHeal!=at.end() && std::next(fullHeal)!=at.end() && std::next(fullHeal)->event==6 && std::next(fullHeal)->block==6 && s.loop->rootCount()>0,"Same rebuilt root continues from FullHeal to original fade");
            healed=true;std::cout<<"FULLHEAL frame=5292 event=6 block=5 payload=5146 HP=10->71 MP=21 status=0 members="<<expected.size()<<'\n';
        }
        const auto v=s.battle.view();if(v.i32(0x6dec)==4) sceneRequested=s.frame;
        if(s.frame==4274) {
            require(s.battleGame.current==4 && s.fieldSceneReleased && s.battleScene.initialized && !s.battleInit.prefixApplied,"Scene change occurs after request-frame field tail, before next BattleMain");
            std::vector<std::string> order;for(const auto& row:s.lifecycle) if(row.frame==4273) order.push_back(row.phase);
            const auto end=std::find(order.begin(),order.end(),"FieldSceneEnd.begin"),init=std::find(order.begin(),order.end(),"BattleSceneInit.actorPrefix");
            require(end!=order.end() && init!=order.end() && end<init && order.back()=="ChangeMainFunc.complete","Same-frame old scene release precedes battle scene init and mode commit");
        }
        if(s.frame==5272) require(v.u32(0xa8)==3 && v.i32(0xbc)==14 && v.i32(0xc0)==15 && (v.u32(0x7df4)&32) && battleScreenColor(s.battle,0xa8)==17U,"Fade starts in same BattleMain frame");
        if(member && !s.battleEnd.completed) require(s.battlePersistent.members.at(0).words==member->words,"Writeback waits for EndBattle");
        if(s.battleSceneEnd.completed && !returned) {
            returned=true;require(s.frame==5289 && sceneRequested==5288 && s.mapGeneration==9,"Same-frame5302 handover");
            require(s.battleGame.current==3 && s.battleGame.previous==4 && s.battleGame.requested==3 && !s.battleGame.requestFlag,"Original game mode commit");
            auto expected=*member;auto e=expected.view();e.put32(0x118,10);e.put32(0x11c,21);e.put8(0xb0,0);e.put32(0x120,0);
            require(s.battlePersistent.members.at(0).words==expected.words,"Exact persistent writeback preserving unrelated member words");
            require(v.u32(0x7dec)==0x200 && !v.u32(0x7de8) && !v.u64(0x6de8) && s.battlePersistent.random.used()==144,"Result/RNG preserved without rewards or forced victory");
            require(!s.battleModels[0].data && !s.battleModels[5].data && s.scene.effects->objectPool.used.empty() && s.scene.effects->active.empty(),"Scene model payloads/managers finalized");
            require(!s.battleScene.widget && !s.battleScene.list && !s.battleScene.autoMode && !s.battleScene.script.references && s.battleScene.script.bytes.data.empty(),"Battle menus/BSC released");
            for(unsigned i=0;i<6;++i) require(!s.battleScene.subLists[i] && !s.battleScene.subWidgets[i] && !s.battleControls.headings[i] && s.battleControls.targetButtons[i].empty(),"Battle subowners released");
            require(v.u64(0x6e38)==1 && v.u64(0x6e40)==2 && v.u64(0x6e70)==5 && s.battle.actor(0).u64(0x648)==32 && s.battle.actor(5).u64(0x648)==31,"Original dangling aliases retained");
            require(s.fieldScene.initialized && s.fieldScene.primitives && s.fieldScene.mainWidget->items.size()==3 && s.battleAllocationTags.current==1 && !s.battleAllocationTags.count,"Actual field UI/primitives and category restored");
            require(s.scene.soundEffectReservation->id==0 && s.scene.secondarySoundEffectReservation->id==0,"Both sound channels stopped");
            for(int i=12;i<512;++i) require(!s.resources.palette.controllers.texture(i).valid,"Battle textures remain disposed until reload");
            require(s.resources.systemNumberImage() && s.resources.palette.controllers.texture(2).valid,"Global system texture survives");
            for(unsigned i=0;i<64;++i) require(s.actors->at(i).words==fieldActors[i].words,"FieldSceneInit preserves actors");
        }
        if(returned && s.mapGeneration==10 && !reloaded) {
            reloaded=true;std::cout<<"RELOAD frame="<<s.frame<<" map="<<s.mapId<<" roots="<<s.loop->rootCount()<<" events="<<s.loop->eventCount()<<'\n';
            require(s.lastLoad && *s.lastLoad==std::array<int,6>{300,-1,0,0,0,1},"Actual pending reload request");
            require(!s.loop->rootCount() && s.loop->eventCount()==33 && s.local.size()==7 && s.scene.nextFrameTriggers.empty(),"Reload rebuilds roots/discards battle-end trigger");
            require(s.banks.variable(0,constants.u8(0x27))==3,"Init kind is reload");
            require(s.lookActorSlot==look && s.banks.map->values[0]==references->values[0] && s.banks.map->values[4]==references->values[4] && s.banks.map->values[5]==references->values[5],"Look actor and map overrides preserved");
            for(unsigned i=0;i<64;++i) {
                auto expected=fieldActors[i];expected[FieldActor::image]=s.actors->at(i)[FieldActor::image];
                require(expected.words==s.actors->at(i).words,"Reload changes images, not actor placement/state");
            }
            require(s.resources.chips()[0] && s.resources.characters()[0].asset && !s.battleOpeningStage && !s.fieldSceneReleased,"Field images genuinely reloaded");
            const auto image=renderFieldStory(s,constants);require(!image.layers.empty(),"Returned field draws actual map owners");
        }
    }
    std::cout<<"BOUNDARY frame="<<s.frame<<" map="<<s.mapId<<" generation="<<s.mapGeneration<<" why="<<boundary<<"\nSTATE game="<<s.battleGame.current<<" HP="<<s.battlePersistent.members.at(0).view().i32(0x118)<<" result="<<s.battle.view().u32(0x7dec)<<" RNG="<<s.battlePersistent.random.used()<<" roots="<<s.loop->rootCount()<<'\n';
    for(const auto& location:s.loop->trace()) std::cout<<"TRACE event="<<location.event<<" block="<<location.block<<" payload="<<location.sourceOffset<<'\n';
    if(s.lastLoad) {std::cout<<"LASTLOAD";for(int n:*s.lastLoad) std::cout<<' '<<n;std::cout<<'\n';}
    for(unsigned i=0;i<s.map.layers.size();++i) {const auto& l=s.map.layers[i];std::cout<<"LAYER "<<i<<" enabled="<<l.enabled<<" wrap="<<l.wrapX<<','<<l.wrapY<<" attributes="<<l.attributes.size()<<" tiles="<<l.tiles.size()<<'\n';}
    for(const auto& a:s.actors->slots()) if(a[FieldActor::id]!=-1) std::cout<<"ACTOR id="<<a[FieldActor::id]<<" slot="<<a[FieldActor::slot]<<" layer="<<a[FieldActor::layer]<<" cell="<<a[FieldActor::x]<<','<<a[FieldActor::y]<<" state="<<a[FieldActor::state]<<" action="<<a[FieldActor::action]<<" elapsed="<<a[FieldActor::elapsed]<<'/'<<a[FieldActor::duration]<<" command="<<a[FieldActor::commandIndex]<<'/'<<a[FieldActor::commandCount]<<" image="<<a[FieldActor::image]<<'\n';
    std::cout<<"MEMBER_CONTINUED frame="<<s.frame<<" map="<<s.mapId<<" generation="<<s.mapGeneration<<" mode="<<s.work.miniMapMode<<" zoom="<<s.work.selection[17]<<","<<s.work.selection[18]<<","<<s.work.selection[19]<<","<<s.work.selection[20]<<","<<s.work.selection[21]<<" why="<<boundary<<std::endl;
    require(zoomReached && s.work.selection[17]==3072 && s.work.selection[18]==3072 && s.work.selection[19]==3072 && !s.work.selection[20] && !s.work.selection[21],"Actual map zoom must execute original state stores");
    require(help.requested && help.opened && help.closed && help.resumed && help.openFrame==7973 && help.closeFrame==8152,"Established route must complete Help and resume its retained root");
    require(inputFrame==s.frame && s.frame==8212 && s.mapId==1 && s.mapGeneration==12 && boundary.empty(),"Exact existing input-ready checkpoint before the separately verified walking input");
    actorState.verify();
    require(s.lastLoad && *s.lastLoad==std::array<int,6>{1,0,66,84,1,0},"Original Map1 story destination request");
    require(s.scene.partyMembers->ids()==std::array<int,8>{0,6,-1,7,-1,-1,-1,-1},"Actual joined party survives destination map lifecycle");
    require(s.battlePersistent.members.at(0).view().i32(0x118)==71 && s.battlePersistent.members.at(0).view().i32(0x11c)==21 && s.battlePersistent.members.at(0).view().u32(0x120)==0 && s.battlePersistent.random.used()==144 && s.battle.view().u32(0x7dec)==0x200,"Post-battle story preserves healed party and original result/RNG");

    std::cout<<"NAMES member6="<<s.names.members.at(6)<<" member7="<<s.names.members.at(7)<<"\nPARTY 0,6,-1,7,-1,-1,-1,-1\n";
    const auto& player=s.actors->at(0);std::cout<<"PLAYER id="<<player[FieldActor::id]<<" cell="<<player[FieldActor::layer]<<','<<player[FieldActor::x]<<','<<player[FieldActor::y]<<" direction="<<player[FieldActor::moveDirection]<<" image="<<player[FieldActor::image]<<" look="<<s.lookActorSlot<<" members="<<s.battlePersistent.members.size()<<'\n';
    for(const auto& row:s.lifecycle) if(row.frame>=5288) std::cout<<"LIFECYCLE "<<row.frame<<' '<<row.phase<<'\n';
    require(began && returned && reloaded && healed && joined && entered && blankMotor,"Actual opening must survive field/battle/field, both joins, Map301 entry and disabled-layer motor");
    if(!boundary.empty()) {
        const auto words=s.battle.words;const auto members=s.battlePersistent.members;const auto lineup=s.scene.partyMembers->ids();const auto count=s.lifecycle.size();const auto frame=s.frame;const auto random=s.battlePersistent.random.used();
        bool stopped=false;try{s.tick();}catch(const Unsupported& e){stopped=e.what()==boundary;}
        require(stopped && words==s.battle.words && count==s.lifecycle.size() && frame==s.frame && random==s.battlePersistent.random.used(),"Retry must preserve the boundary and never replay ownership/RNG work");
        for(const auto& [id,image]:members) require(image.words==s.battlePersistent.members.at(id).words,"Retry changed persistent members");
        require(lineup==s.scene.partyMembers->ids(),"Retry changed joined party");
    }
    std::cout<<"1 actual New Game through field/battle/field corridor, 0 failures\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
