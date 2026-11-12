#include "field_story.h"
#include "story_save.h"
#include "help_story_evidence.h"
#include "battle_render.h"
#include "battle_victory.h"
#include "field_story_render.h"
#include <iostream>
#include <set>
using namespace seraph;
namespace {
void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
void configure(FieldStoryRuntime& s,const std::filesystem::path& root) {
    const auto messages=std::make_shared<StoryMessages>(storyMessages(Bytes::load(root/"msg0.msd"),1));
    const auto width=[](const std::string& t){return int(t.size())*10;};s.fieldStringWidth=width;
    s.scene.sentenceLayout=[&s,messages,width](int id,int w){return sentenceLines(fieldNameText(messages->records.at(id).text,s.names),w,width);};
    s.scene.messageLayout=[&s,messages,width](int bank,int id,int w){check(bank==0,"Actual message bank");const auto& m=messages->records.at(id);return FieldMessageContent{sentenceLines(fieldNameText(m.text,s.names),w,width),fieldNameText(m.speaker,s.names)};};
}
}
int main(int argc,char** argv){try{
    check(argc==11,"Expected original assets and archived0.1.99-107 encounter checkpoints");const std::filesystem::path root=argv[1];
    const auto assets=storyAssetFingerprint(root);
    const auto old=readStoryCheckpoint(argv[2]);check(old.runtime=="0.1.99" && old.frame==8028 && old.boundary=="Field reference target 18 requires an unimplemented service at event 262 block 68 offset 4469","Archived original query boundary");
    StoryReplay upgrade(old,assets,10,root,[&](auto& s){configure(s,root);});while(!upgrade.step()){}
    check(upgrade.checkpoint().boundary.empty() && upgrade.checkpoint().journal.ticks+1==old.journal.ticks,"Exact old failed tick must be verified then removed");
    auto resumed=upgrade.take();check(resumed->frame==8028 && resumed->mapId==1 && !resumed->retainedBoundary,"Archived encounter prefix must resume cleanly");
    check(!resumed->tick(old.journal.inputs.back().keys,old.journal.inputs.back().confirm).service && resumed->frame==8029 && resumed->battle.at(0x7dc4)==4,"Archived stop must execute its actual encounter continuation");
    std::cout<<"Legacy0.1.99 exact failed tick verified; rebuilt prefix resumes actual formation4\n";
    const auto attackStop=readStoryCheckpoint(argv[3]);
    check(attackStop.runtime=="0.1.100"&&attackStop.frame==8149&&attackStop.boundary=="BattleScene retained Native battle action requires static enemy attack palette: formation 4 from Map 1","Archived original static attack boundary");
    StoryReplay attackUpgrade(attackStop,assets,10,root,[&](auto& s){configure(s,root);});while(!attackUpgrade.step()){}
    check(attackUpgrade.checkpoint().boundary.empty()&&attackUpgrade.checkpoint().journal.ticks+1==attackStop.journal.ticks,"Exact old attack failed tick must be verified before prefix rebuild");
    auto attackResumed=attackUpgrade.take();check(attackResumed->frame==8149&&!attackResumed->retainedBoundary,"Archived attack prefix must resume cleanly");
    const auto& last=attackStop.journal.inputs.back();check(!attackResumed->tick(last.keys,last.confirm).service&&attackResumed->frame==8150,"Archived attack must execute its actual continuation");
    bool resumedFlash=false;for(int id=19;id<35;++id)resumedFlash|=attackResumed->resources.palette.controllers.controller(id).eventMode==2;
    check(resumedFlash,"Archived attack did not start the native static flash");
    std::cout<<"Legacy0.1.100 exact failed tick verified; rebuilt prefix resumes real static attack flash\n";
    const auto deathStop=readStoryCheckpoint(argv[4]);check(deathStop.runtime=="0.1.101"&&deathStop.frame==8258&&deathStop.boundary=="BattleScene retained ReflectionDamage requires DeadBtlCharacter: formation 4 from Map 1","Archived original death boundary");
    StoryReplay deathUpgrade(deathStop,assets,10,root,[&](auto& candidate){configure(candidate,root);});while(!deathUpgrade.step()){}
    check(deathUpgrade.checkpoint().boundary.empty()&&deathUpgrade.checkpoint().journal.ticks+1==deathStop.journal.ticks,"Old death failed tick must be verified before prefix rebuild");
    auto deathResumed=deathUpgrade.take();check(deathResumed->frame==8258&&!deathResumed->retainedBoundary,"Archived death prefix must resume cleanly");
    const auto& deathInput=deathStop.journal.inputs.back();check(!deathResumed->tick(deathInput.keys,deathInput.confirm).service&&deathResumed->frame==8259&&deathResumed->battle.view().i32(0x7e00)==3,"Archived death must execute original cleanup exactly once");
    std::cout<<"Legacy0.1.101 exact failed tick verified; rebuilt prefix resumes original death/drop owners\n";
    const auto disappearStop=readStoryCheckpoint(argv[5]);check(disappearStop.runtime=="0.1.102"&&disappearStop.frame==8259,"Archived original disappearance boundary");
    StoryReplay disappearUpgrade(disappearStop,assets,10,root,[&](auto& candidate){configure(candidate,root);});while(!disappearUpgrade.step()){}
    check(disappearUpgrade.checkpoint().boundary.empty()&&disappearUpgrade.checkpoint().journal.ticks+1==disappearStop.journal.ticks,"Old disappearance failed tick must verify before rebuilding its prefix");
    auto disappearResumed=disappearUpgrade.take();const auto& disappearInput=disappearStop.journal.inputs.back();
    check(disappearResumed->frame==8259&&!disappearResumed->retainedBoundary&&!disappearResumed->tick(disappearInput.keys,disappearInput.confirm).service&&disappearResumed->frame==8260&&disappearResumed->scene.effects->particlesCreated>0,"Old disappearance must resume its actual strips once");
    std::cout<<"Legacy0.1.102 exact failed tick verified; rebuilt prefix resumes native disappearance strips\n";
    const auto targetStop=readStoryCheckpoint(argv[6]);check(targetStop.runtime=="0.1.103"&&targetStop.frame==8287,"Archived original target fallback boundary");
    StoryReplay targetUpgrade(targetStop,assets,10,root,[&](auto& candidate){configure(candidate,root);});while(!targetUpgrade.step()){}
    check(targetUpgrade.checkpoint().boundary.empty()&&targetUpgrade.checkpoint().journal.ticks+1==targetStop.journal.ticks,"Old fallback failed tick must verify before rebuilding its prefix");
    auto targetResumed=targetUpgrade.take();const auto& targetInput=targetStop.journal.inputs.back();
    check(targetResumed->frame==8287&&!targetResumed->retainedBoundary&&!targetResumed->tick(targetInput.keys,targetInput.confirm).service&&targetResumed->frame==8288,"Old target fallback must resume its original action once");
    const auto replacement=battleActorSlot(targetResumed->battle.view().u64(0x7f10));
    check(replacement&&*replacement>=5&&!(targetResumed->battle.actor(*replacement).u32(0xb4)&0xc0U),"Queued attack must replace the defeated enemy with its original live target");
    std::cout<<"Legacy0.1.103 exact failed tick verified; rebuilt prefix resumes original enemy target fallback\n";
    const auto statusStop=readStoryCheckpoint(argv[7]);check(statusStop.runtime=="0.1.104"&&statusStop.frame==8523,"Archived original poison application boundary");
    StoryReplay statusUpgrade(statusStop,assets,10,root,[&](auto& candidate){configure(candidate,root);});while(!statusUpgrade.step()){}
    check(statusUpgrade.checkpoint().boundary.empty()&&statusUpgrade.checkpoint().journal.ticks+1==statusStop.journal.ticks,"Old status failed tick must verify before rebuilding its successful prefix");
    auto statusResumed=statusUpgrade.take();const auto& statusInput=statusStop.journal.inputs.back();
    check(statusResumed->frame==8523&&!statusResumed->retainedBoundary&&statusResumed->battle.actor(1).i32(0x30)==31,"Successful old prefix must precede the already-committed four HP damage");
    check(!statusResumed->tick(statusInput.keys,statusInput.confirm).service&&statusResumed->frame==8524&&statusResumed->battle.actor(1).i32(0x30)==27&&
        (statusResumed->battle.actor(1).u32(0xb4)&3U)==1&&statusResumed->battle.actor(1).i32(0x1d8)>0&&!statusResumed->battle.actor(1).u32(0xe4),"Old status tick must apply four HP damage and Poison exactly once");
    std::cout<<"Legacy0.1.104 exact partial-damage tick verified; rebuilt prefix applies Diana HP31->27 and Poison once\n";
    const auto victoryStop=readStoryCheckpoint(argv[8]);check(victoryStop.runtime=="0.1.105"&&victoryStop.frame==9051&&victoryStop.boundary=="BattleScene retained CheckBattleEnd retained before EndBattleMenu victory/defeat ownership: formation 4 from Map 1","Archived original victory-entry boundary");
    StoryReplay victoryUpgrade(victoryStop,assets,10,root,[&](auto& candidate){configure(candidate,root);});while(!victoryUpgrade.step()){}
    check(victoryUpgrade.checkpoint().boundary.empty()&&victoryUpgrade.checkpoint().journal.ticks+1==victoryStop.journal.ticks,"Old victory failed tick must verify before rebuilding its successful prefix");
    auto victoryResumed=victoryUpgrade.take();const auto& victoryInput=victoryStop.journal.inputs.back();
    check(victoryResumed->frame==9051&&!victoryResumed->retainedBoundary&&victoryResumed->battle.view().i32(0x6dfc)==2,"Verified victory prefix must precede its original phase transition");
    check(!victoryResumed->tick(victoryInput.keys,victoryInput.confirm).service&&victoryResumed->frame==9052&&victoryResumed->battle.view().i32(0x6dfc)==3&&!victoryResumed->battle.view().i32(0x6e00)&&
        victoryResumed->battle.actor(1).i32(0x30)==25&&victoryResumed->battle.actor(1).u32(0xb4)==1&&victoryResumed->battle.actor(1).i32(0x1d8)==1272,"Old victory tick must enter the original win phase once while preserving Diana's HP and Poison");
    std::cout<<"Legacy0.1.105 exact victory tick verified; rebuilt prefix enters native victory once\n";
    const auto rewardStop=readStoryCheckpoint(argv[9]);check(rewardStop.runtime=="0.1.106"&&rewardStop.frame==9063,"Archived original reward-preparation boundary");
    StoryReplay rewardUpgrade(rewardStop,assets,10,root,[&](auto& candidate){configure(candidate,root);});while(!rewardUpgrade.step()){}
    check(rewardUpgrade.checkpoint().boundary.empty()&&rewardUpgrade.checkpoint().journal.ticks+1==rewardStop.journal.ticks,"Old reward failed tick must verify before successful-prefix reconstruction");
    auto rewardResumed=rewardUpgrade.take();const auto& rewardInput=rewardStop.journal.inputs.back();
    check(rewardResumed->frame==9063&&!rewardResumed->retainedBoundary&&rewardResumed->battle.view().i32(0x6e00)==1&&rewardResumed->scene.money->wallets==std::array<int,2>{300,0},"Successful old prefix must precede the first gil grant");
    check(!rewardResumed->tick(rewardInput.keys,rewardInput.confirm).service&&rewardResumed->frame==9064&&rewardResumed->battle.view().i32(0x6e00)==2&&rewardResumed->scene.money->wallets==std::array<int,2>{308,0}&&
        rewardResumed->battle.view().i32(0x7e04)==12&&!rewardResumed->battle.view().i32(0x7e0c),"Old reward tick must reserve12 EXP per survivor, grant8 gil once and retain native AP eligibility");
    for(unsigned slot:{0U,1U,3U})check(rewardResumed->battleModels[slot].clock.sequence==14,"Old reward tick must start real victory animations");
    std::cout<<"Legacy0.1.106 exact reward tick verified; reconstructed prefix grants8 gil once and prepares12 EXP/zero AP\n";
    const auto expStop=readStoryCheckpoint(argv[10]);check(expStop.runtime=="0.1.107"&&expStop.frame==9064,"Archived EXP boundary");
    StoryReplay expUpgrade(expStop,assets,10,root,[&](auto& candidate){configure(candidate,root);});while(!expUpgrade.step()){}
    check(expUpgrade.checkpoint().boundary.empty()&&expUpgrade.checkpoint().journal.ticks+1==expStop.journal.ticks,"Exact107 failed tick must verify before rebuilding");
    auto expResumed=expUpgrade.take();const auto& expInput=expStop.journal.inputs.back();
    check(expResumed->frame==9064&&!expResumed->tick(expInput.keys,expInput.confirm).service&&expResumed->frame==9065&&expResumed->battle.view().i32(0x6e00)==3&&expResumed->scene.money->wallets[0]==308,"Old107 tick must enter native EXP routing without duplicate gil");
    std::cout<<"Legacy0.1.107 complete failed tick verified; rebuilt prefix resumes EXP distribution\n";
    FieldStoryRuntime s(root);configure(s,root);StoryJournal journal;
    check(s.battlePersistent.learnedJobs==2 && fieldReference(s.banks,5,0,5,1)==1 && fieldReference(s.banks,5,0,5,0)==0 && fieldReference(s.banks,5,0,5,20)==0,"Learned-job query must read the initialized persistent owner");
    unsigned battleRasters=0,variantRasters=0,dianaMotions=0;std::size_t effectHistory=0;
    auto tick=[&](unsigned keys=0,bool confirm=false){StoryInput a;a.keys=keys;a.confirm=confirm;journal.append(a);const auto out=applyStoryInput(s,a);
        if(s.battleGame.current==4 && s.frame>=8064 && s.battleInitTail.completed){
            bool variant=false;for(const auto& [id,binding]:s.battleEffects.bindings)variant|=s.scene.effects->controllers[id].variant>=0;
            const bool checkPurity=variant||s.frame==8730||battleRasters==0;const auto state=checkPurity?storyStateFingerprint(s):0;
            const auto image=renderBattleStory(s,prepareBattleRenderAssets(s),BattleRenderMode::startupInspection);if(checkPurity)check(storyStateFingerprint(s)==state,"Variant/Diana drawing changed gameplay");++battleRasters;variantRasters+=variant;
            const auto results=battleVictoryPresentation(s.battle,5,[&](int id){return s.battleSystemMessage(id);},[&](unsigned slot){return s.battleResultMemberText(slot);});
            if(results)check(results->windows[0]==std::array<int,4>{0,40,372,72}&&results->text.size()==16,"Actual result windows/gapped party rows");
        }
        while(effectHistory<s.battleEffects.history.size()){const auto& e=s.battleEffects.history[effectHistory++];if(e[0]==2 && e[1]==4 && s.battle.actor(1).u64(0x180)==std::uint64_t(e[2]+1)){++dianaMotions;check(s.battle.actor(1).i32(0x17c)==70,"Diana actual equipped weapon");}}
        return out;};
    const std::set<unsigned> opening{533,700,800,1360,2000,2200,3000,3200,3600,3800,4000,4200},menu{4488,4510,4686,4708,4862,4884};
    while(s.frame<7866){const auto f=s.frame;const bool confirm=opening.count(f)||menu.count(f)||(s.battleSceneEnd.completed&&f>=5040&&f%120==0);check(!tick(confirm?0x100000U:0U,confirm).service,"Unhandled opening service");}
    check(worldMapInputReady(s),"Actual world-map handoff");
    const auto membersBefore=s.battlePersistent.members;const auto bagBefore=s.banks.inventory->counts;const auto moneyBefore=s.scene.money->wallets;
    std::string boundary;unsigned steps=0,flashRasters=0,particleRasters=0,poisonTicks=0,victoryChecks=0,victoryEntries=0,rewardPreparations=0;bool menuVisited=false,rendered=false;
    try{for(unsigned i=0;i<2400 && s.battleGame.current!=4;++i){
        const unsigned dirs[]{0x40000,0x20000,0x10000,0x80000};
        check(!tick(dirs[(i/120)%4]).service,"Unhandled walking service");steps+=s.playerControl.moveEnded;
    }}catch(const Unsupported& e){boundary=e.what();}
    if(boundary.empty() && s.battleGame.current==4) {
        std::cout<<"RANDOM_ENTER frame="<<s.frame<<" formation="<<s.battle.at(0x7dc4)<<" enemies="<<s.battle.at(0x6cec)<<" field_rng="<<s.randomDraws<<'\n';
        try{for(unsigned i=0;i<6000 && s.battleGame.current==4;++i){
            if(s.battleInitTail.completed && !rendered){const auto image=renderBattleStory(s,prepareBattleRenderAssets(s),BattleRenderMode::startupInspection);
                std::cout<<"RANDOM_RASTER actors="<<image.actors.size()<<" slots=";for(auto slot:image.actors)std::cout<<slot<<',';
                std::cout<<" native=";for(unsigned slot=0;slot<13;++slot)if(s.battle.actor(slot).u8(0))std::cout<<slot<<':'<<s.battle.actor(slot).i32(0x10)<<',';std::cout<<'\n';
                check(image.actors==std::vector<unsigned>{5,6,7,8,0,1,3} && !s.battle.actor(2).u8(0),"Actual gapped three-party/four-monster raster owners");rendered=true;}
            // Live battle (0.1.220 destination anchors): victory and everything after it come 12 frames
            // earlier than 0.1.219 (9052); the archived 0.1.100-0.1.107 checkpoints above replay unchanged.
            if(s.battle.view().u8(0x6e0d) && s.battle.view().i32(0x6e18)==1)menuVisited=true;
            const bool confirm=s.battleGame.current==4 && ((s.battle.view().u8(0x6e0d) && s.battle.view().i32(0x6e30)<=0) || s.battle.view().u8(0x38)) && i%2==0;
            const auto life=s.lifecycle.size();std::array<int,13> hpBefore;for(unsigned slot=0;slot<13;++slot)hpBefore[slot]=s.battle.actor(slot).i32(0x30);
            check(!tick(confirm?0x100000U:0U,confirm).service,"Unhandled random battle service");
            for(auto n=life;n<s.lifecycle.size();++n) {
                if(s.lifecycle[n].phase=="BattleScaduleMain.CheckBattleEnd.ended") {
                    ++victoryChecks;check(s.frame==9040&&s.battle.view().i32(0x6dfc)==3&&!s.battle.view().u8(0x6e0c)&&!s.battle.view().u8(0x6e0d),"Victory must close the actual command menu and enter phase3");
                    for(const auto& l:s.battleScene.subLists)check(l->buttons.empty(),"Victory retained command-list strings");
                    for(unsigned slot=0;slot<5;++slot)check(!s.battle.actor(slot).u8(0x834)&&!s.battle.actor(slot).u8(0x505),"Victory must hide every original party status display");
                }
                if(s.lifecycle[n].phase=="BattleScadule.BattleScaduleWin"&&s.battle.view().i32(0x6e00)==1) {
                    ++victoryEntries;check(s.frame==9041&&s.scene.soundReservation&&s.scene.soundReservation->id==0x25&&!s.scene.soundReservation->restart.has_value()&&s.battle.view().i32(0x6e00)==1&&(s.battle.view().u32(0x7df4)&6U)==6U&&s.battle.view().i32(0x7df8)==10,"Original victory fanfare and movement/countdown waits");
                    StoryCheckpoint entry;entry.assets=assets;entry.layout=10;entry.state=storyStateFingerprint(s);entry.frame=s.frame;entry.map=s.mapId;entry.generation=s.mapGeneration;entry.journal=journal;
                    StoryReplay replay(entry,assets,10,root,[&](auto& candidate){configure(candidate,root);});while(!replay.step()){}auto restored=replay.take();
                    check(restored->battle.words==s.battle.words&&restored->scene.soundReservation&&restored->scene.soundReservation->id==0x25,"Victory wait checkpoint must reconstruct the actual fanfare reservation");
                    for(unsigned slot:{0U,1U,3U})check(restored->battleModels[slot].placement.current==s.battleModels[slot].placement.current&&restored->battleModels[slot].placement.home==s.battleModels[slot].placement.home,"Victory wait checkpoint must reconstruct original home movement");
                }
                if(s.lifecycle[n].phase=="BattleScaduleWin.prepareRewards") {
                    ++rewardPreparations;check(s.frame==9052&&s.battle.view().i32(0x6e00)==2&&s.scene.money->wallets==std::array<int,2>{308,0},"Original reward preparation must grant8 gil at phase1 exactly once");
                    StoryCheckpoint prepared;prepared.assets=assets;prepared.layout=10;prepared.state=storyStateFingerprint(s);prepared.frame=s.frame;prepared.map=s.mapId;prepared.generation=s.mapGeneration;prepared.journal=journal;
                    StoryReplay replay(prepared,assets,10,root,[&](auto& candidate){configure(candidate,root);});while(!replay.step()){}auto restored=replay.take();
                    check(restored->battle.words==s.battle.words&&restored->scene.money->wallets==s.scene.money->wallets,"Post-gil checkpoint must reconstruct the transaction once");
                    for(unsigned slot:{0U,1U,3U})check(restored->battleModels[slot].clock.sequence==14&&restored->battleModels[slot].clock.phase==s.battleModels[slot].clock.phase,"Post-gil checkpoint must reconstruct victory pose clocks");
                }
            }
            for(auto n=life;n<s.lifecycle.size();++n)if(s.lifecycle[n].phase=="BattleScaduleMain.statusReturn"){
                ++poisonTicks;bool pending=false;for(unsigned slot=0;slot<13;++slot){check(s.battle.actor(slot).i32(0x30)==hpBefore[slot],"Poison interval applied HP before native damage ownership");pending|=(s.battle.actor(slot).u32(0xb4)&3U)&&s.battle.actor(slot).i32(0xc8)<0;}
                check(pending&&s.battle.view().u16(0x7db0)==1,"Poison scheduler return must queue actual damage");
                if(poisonTicks==1){StoryCheckpoint queued;queued.assets=assets;queued.layout=10;queued.state=storyStateFingerprint(s);queued.frame=s.frame;queued.map=s.mapId;queued.generation=s.mapGeneration;queued.journal=journal;
                    StoryReplay replay(queued,assets,10,root,[&](auto& candidate){configure(candidate,root);});while(!replay.step()){}auto restored=replay.take();check(restored->battle.words==s.battle.words&&restored->battleSchedulerMain.stage==s.battleSchedulerMain.stage,"Queued poison damage checkpoint must preserve pending HP and scheduler ownership");}
            }
            if(!s.scene.effects->particlePool.used.empty()){const auto state=storyStateFingerprint(s);const auto image=renderBattleStory(s,prepareBattleRenderAssets(s),BattleRenderMode::startupInspection);
                check(storyStateFingerprint(s)==state,"Particle raster advanced gameplay");++particleRasters;
                if(particleRasters==1){StoryCheckpoint active;active.assets=assets;active.layout=10;active.state=state;active.frame=s.frame;active.map=s.mapId;active.generation=s.mapGeneration;active.journal=journal;
                    StoryReplay replay(active,assets,10,root,[&](auto& candidate){configure(candidate,root);});while(!replay.step()){}auto restored=replay.take();
                    check(restored->scene.effects->particlePool.used==s.scene.effects->particlePool.used,"Active disappearance allocation replay");
                    for(int id:s.scene.effects->particlePool.used)check(restored->scene.effects->particles[id].image.words==s.scene.effects->particles[id].image.words,"Active disappearance complete particle replay");
                    check(renderBattleStory(*restored,prepareBattleRenderAssets(*restored),BattleRenderMode::startupInspection).pixels.rgba==image.pixels.rgba,"Active disappearance raster replay");
                }
            }
            bool flash=false;for(int id=19;id<35;++id)flash|=s.resources.palette.controllers.controller(id).eventMode==2;
            if(flash){const auto state=storyStateFingerprint(s);const auto image=renderBattleStory(s,prepareBattleRenderAssets(s),BattleRenderMode::startupInspection);
                std::vector<unsigned> visible;for(unsigned slot:{5U,6U,7U,8U,0U,1U,3U})if(s.battleModels[slot].visible)visible.push_back(slot);
                check(image.actors==visible&&storyStateFingerprint(s)==state,"Live attack flash raster lost actor ownership or advanced gameplay");++flashRasters;}
        }}catch(const Unsupported& e){boundary=e.what();}
    }
    const auto returnedReady=[&]{const auto& m=*s.scene.eventMode;const auto& a=s.actors->at(0);return s.mapGeneration==13 && m.current==0x20000 && m.next==0x20000 && !s.loop->synchronousActive() && !s.scene.fade.state && !s.scene.message.active() && a[FieldActor::state]==3 && a[FieldActor::elapsed]>=a[FieldActor::duration];};
    if(boundary.empty())try{for(unsigned i=0;i<300&&!returnedReady();++i)check(!tick().service,"Unhandled returned field service");}catch(const Unsupported& e){boundary=e.what();}
    const auto& a=s.actors->at(0);
    std::cout<<"RANDOM_WALK frame="<<s.frame<<" map="<<s.mapId<<" generation="<<s.mapGeneration<<" cell="<<a[FieldActor::x]<<','<<a[FieldActor::y]<<" steps="<<steps<<" RNG="<<s.randomDraws<<" game="<<s.battleGame.current<<" formation="<<s.battle.at(0x7dc4)<<" boundary="<<boundary<<'\n';
    std::cout<<"RANDOM_COVERAGE rendered="<<rendered<<" command_menu="<<menuVisited<<" flash_rasters="<<flashRasters<<" particle_rasters="<<particleRasters<<" poison_ticks="<<poisonTicks<<'\n';
    check(rendered&&menuVisited&&flashRasters>=6&&battleRasters>1000&&variantRasters>0&&dianaMotions==1&&s.frame==9103&&s.randomDraws==930&&boundary.empty()&&returnedReady(),"Diana animation, results and ordinary field return must finish");
    check(victoryChecks==1&&victoryEntries==1&&rewardPreparations==1&&s.battleEnd.completed&&s.battleSceneEnd.completed&&s.fieldScene.initialized&&!s.fieldSceneReleased&&s.battleGame.current==3,"Original battle and field lifecycle must finish once");
    check(s.battle.actor(0).i32(0x30)==53&&s.battle.actor(1).i32(0x30)==25&&s.battle.actor(3).i32(0x30)==61&&s.battle.actor(1).u32(0xb4)==1,"Return must preserve actual HP and Diana Poison");
    check(s.battleEffects.bindings.empty()&&s.scene.effects->objectPool.used.empty()&&s.scene.effects->controllerPool.used.empty(),"Battle effect/model owners must be released");
    check(s.actors->at(10)[FieldActor::anime]==1&&s.characterAnimations[10].data->sequences.size()==1,"Retained hidden actor must keep native invalid animation without aborting field reload");
    const auto fieldState=storyStateFingerprint(s);const auto fieldImage=renderFieldStory(s,Bytes::load(root/"field_constant.dat"));check(storyStateFingerprint(s)==fieldState&&!fieldImage.pixels.rgba.empty(),"Returned field raster must be read-only");
    std::cout<<"RANDOM_RETURN frame="<<s.frame<<" battle_rasters="<<battleRasters<<" variant_rasters="<<variantRasters<<" Diana_weapon70_motions="<<dianaMotions<<" ready="<<returnedReady()<<'\n';
    check(particleRasters==76&&s.scene.effects->particlesCreated>0&&s.scene.effects->particlesCreated==s.scene.effects->particlesReleased&&s.scene.effects->particlePool.used.empty(),"Native strips must retire before combat resumes");
    std::cout<<"RANDOM_PARTICLES created="<<s.scene.effects->particlesCreated<<" executed="<<s.scene.effects->particlesExecuted<<" released="<<s.scene.effects->particlesReleased<<'\n';
    unsigned ko=0;for(unsigned slot=5;slot<13;++slot){const auto enemy=s.battle.actor(slot);if(enemy.u8(0)&&(enemy.u8(0xb4)&128U)){++ko;check(!enemy.i32(0x30)&&!enemy.i32(0x508)&&!enemy.u8(0x504)&&!s.battleModels[slot].data&&s.battleModels[slot].textures.empty(),"Original KO, released model and completed disappearance action");}}
    const auto v=s.battle.view(),monster=s.battlePersistent.monsters.at(2).view();
    std::cout<<"RANDOM_DEATH ko="<<ko<<" enemies="<<v.i32(0x7e00)<<" exp="<<v.i32(0x7e04)<<" gil="<<v.i32(0x7e08)<<" ap="<<v.i32(0x7e0c)<<" drops="<<v.i32(0x7e2c)<<'\n';
    check(ko==4&&v.i32(0x7e00)==0&&v.i32(0x7e04)==4*monster.i32(0x10)/3&&v.i32(0x7e08)==4*monster.i32(0x14)&&!v.i32(0x7e0c),"Victory preparation must split native EXP between3 survivors and zero ineligible AP");
    for(const auto& [id,m]:membersBefore){auto expected=m;auto v=expected.view();if(id==0||id==6||id==7)v.put32(0x38,v.u32(0x38)+12);if(id==0)v.put32(0x118,53);if(id==7)v.put32(0x118,61);if(id==6){v.put32(0x118,25);v.put32(0x120,1);}check(expected.words==s.battlePersistent.members.at(id).words,"Only native EXP and battle HP/status writeback may change members");}
    check(bagBefore==s.banks.inventory->counts&&moneyBefore==std::array<int,2>{300,0}&&s.scene.money->wallets==std::array<int,2>{308,0},"Reward grant must preserve bag and add8 gil once");
    StoryCheckpoint current;current.assets=assets;current.layout=10;current.state=storyStateFingerprint(s);current.frame=s.frame;current.map=s.mapId;current.generation=s.mapGeneration;current.boundary=boundary;current.journal=journal;
    StoryReplay replay(current,assets,10,root,[&](auto& candidate){configure(candidate,root);});while(!replay.step()){}
    auto restored=replay.take();check(storyStateFingerprint(*restored)==current.state&&restored->battle.words==s.battle.words&&restored->scene.money->wallets==std::array<int,2>{308,0},"Returned-field checkpoint must replay exactly without granting money or EXP twice");
    const auto beforeX=a[FieldActor::pixelX],beforeY=a[FieldActor::pixelY];for(unsigned i=0;i<32;++i)check(!tick(0x40000U).service,"Returned player movement must remain supported");
    check(!s.retainedBoundary&&s.battleGame.current==3&&(a[FieldActor::pixelX]!=beforeX||a[FieldActor::pixelY]!=beforeY),"Player must move again after results");
    std::cout<<"RANDOM_WALK_RESUMED frame="<<s.frame<<" cell="<<a[FieldActor::x]<<','<<a[FieldActor::y]<<'\n';
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
