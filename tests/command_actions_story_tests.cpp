#include "field_story.h"
#include "story_save.h"
#include "battle_render.h"
#include <iostream>
#include <set>
using namespace seraph;
namespace {
void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
void configure(FieldStoryRuntime& s,const std::filesystem::path& root){
    const auto messages=std::make_shared<StoryMessages>(storyMessages(Bytes::load(root/"msg0.msd"),1));
    const auto width=[](const std::string& t){return int(t.size())*10;};s.fieldStringWidth=width;
    s.scene.sentenceLayout=[&s,messages,width](int id,int w){return sentenceLines(fieldNameText(messages->records.at(id).text,s.names),w,width);};
    s.scene.messageLayout=[&s,messages,width](int bank,int id,int w){check(bank==0,"Original message bank");const auto& m=messages->records.at(id);return FieldMessageContent{sentenceLines(fieldNameText(m.text,s.names),w,width),fieldNameText(m.speaker,s.names)};};
}
void tick(FieldStoryRuntime& s,StoryJournal& j,unsigned key=0){StoryInput input;input.keys=key;input.confirm=key==0x100000;j.append(input);check(!applyStoryInput(s,input).service,"Unhandled service");}
StoryCheckpoint checkpoint(const FieldStoryRuntime& s,const StoryJournal& j,std::uint64_t assets){StoryCheckpoint c;c.assets=assets;c.layout=10;c.state=storyStateFingerprint(s);c.frame=s.frame;c.map=s.mapId;c.generation=s.mapGeneration;c.journal=j;return c;}
void replay(const FieldStoryRuntime& s,const StoryJournal& j,std::uint64_t assets,const std::filesystem::path& root){
    auto c=checkpoint(s,j,assets);StoryReplay restore(c,assets,10,root,[&](auto& r){configure(r,root);});while(!restore.step()){}auto copy=restore.take();
    check(storyStateFingerprint(*copy)==c.state,"Active command save must reconstruct all live owners");
}
unsigned commandInput(const FieldStoryRuntime& s,const std::string& desired){
    const auto v=s.battle.view();if(v.u8(0x7c4c))return s.frame%2==0?0x100000:0;
    if(!v.u8(0x6e0d)||v.i32(0x6e18)!=1||s.frame%2)return 0;
    const auto& rows=s.battleControls.rows[0];if(rows.values.empty())return 0;
    int target=-1;for(unsigned i=0;i<rows.values.size();++i)if(s.battleControls.commands.at(rows.values[i])[0]==desired)target=int(i);
    check(target>=0,"Requested original command missing");
    if(rows.cursor!=target)return rows.cursor<target?0x80000:0x20000;
    const int id=rows.values.at(target);return v.u8(0x6f84+unsigned(id))?0x100000:0;
}
}
int main(int argc,char** argv){try{
    check(argc==3,"Expected retail assets and actual early encounter checkpoint");const std::filesystem::path root=argv[1];const auto assets=storyAssetFingerprint(root);
    FieldStoryRuntime change(root);configure(change,root);StoryJournal changeJournal;
    const std::set<unsigned> opening{533,700,800,1360,2000,2200,3000,3200,3600,3800,4000,4200};
    unsigned toggles=0,settled=0;bool wasMoving=false;int row=0;std::uint64_t gauge=0;bool savedMovement=false;
    while(change.frame<5300&&(settled<2||change.battle.actor(0).u8(0x504))){
        const auto v=change.battle.view();const unsigned key=opening.count(change.frame)?0x100000:change.frame>=4487&&toggles<2?commandInput(change,"Change"):0;
        tick(change,changeJournal,key);const auto a=change.battle.actor(0);const auto& m=change.battleModels[0];
        if(change.frame<4487)continue;
        if(a.i32(0xa0)!=row){row=a.i32(0xa0);++toggles;check(row==int(toggles%2)&&a.i32(0x63c)==(row?412:400)&&m.placement.duration==3&&m.placement.moving,"Change must toggle row/base and start native three-frame movement");
            std::cout<<"CHANGE_WORK action="<<a.i32(0x508)<<" depth="<<a.i32(0x608)<<" pending="<<change.battle.view().u32(0x7df4)<<'\n';
            check(a.i32(0x508)==10&&a.i32(0x608)==0&&(change.battle.view().u32(0x7df4)&4U),"Nested Change must pop to its real parent command and retain movement wait");
            std::cout<<"CHANGE frame="<<change.frame<<" row="<<row<<" home="<<m.placement.home[0]<<" x="<<m.placement.current[0]<<'\n';
            if(!savedMovement){replay(change,changeJournal,assets,root);savedMovement=true;}}
        if(wasMoving&&!m.placement.moving&&toggles>settled){++settled;check(m.placement.current==m.placement.home,"Change must finish at the actual new home");gauge=std::uint64_t(a.i32(0x410));}
        wasMoving=m.placement.moving;
    }
    check(toggles==2&&settled==2&&savedMovement,"Real Change menu must complete front/back/front");
    for(unsigned i=0;i<12;++i)tick(change,changeJournal);
    check(!(change.battle.view().u32(0x7df4)&4U)&&!change.battle.actor(0).u8(0x504)&&std::uint64_t(change.battle.actor(0).i32(0x410))>=gauge,"Change must release wait and resume battle timing");
    const auto old=readStoryCheckpoint(argv[2]);StoryReplay load(old,assets,10,root,[&](auto& r){configure(r,root);});while(!load.step()){}auto focus=load.take();StoryJournal journal=load.checkpoint().journal;
    unsigned last=0,finished=0;bool savedFocus=false,returned=false;std::size_t history=focus->battleEffects.history.size(),traceCursor=focus->battleScriptRuntime.trace.size();
    for(unsigned i=0;i<600&&!returned;++i){
        auto& s=*focus;const auto handle=battleActorSlot(s.battle.view().u64(0x6e20));const std::string desired=handle&&*handle==3?"Focus":"Defend";
        tick(s,journal,commandInput(s,desired));const auto a=s.battle.actor(3);const unsigned stacks=a.u32(0x1fc);
        if(stacks!=last){std::cout<<"FOCUS frame="<<s.frame<<" stacks="<<stacks<<" power="<<a.i32(0x200)<<" action="<<a.i32(0x508)<<'\n';
            if(stacks){check(stacks<=3&&a.i32(0x200)==125+25*int(stacks)&&(a.u32(0xb8)&0x80000U),"Original Focus count/power/flag");last=stacks;}
            else throw std::runtime_error("Focus cleared before a subsequent physical attack");}
        while(history<s.battleEffects.history.size()){const auto e=s.battleEffects.history[history++];if(e[0]==4&&e[1]==82){std::cout<<"FOCUS_EFFECT frame="<<s.frame<<" controller="<<e[2]<<'\n';}}
        while(traceCursor<s.battleScriptRuntime.trace.size()){const auto& trace=s.battleScriptRuntime.trace[traceCursor++];
            if(trace.completed&&trace.owner==3&&trace.opcode==255&&trace.pc>=144777&&trace.pc<144990){++finished;check(stacks&&s.resources.palette.controllers.controller(17).eventMode==0,"Focus must restore the actual Glaive palette before returning");std::cout<<"FOCUS_RETURN frame="<<s.frame<<" number="<<finished<<" stacks="<<stacks<<'\n';}}
        if(stacks&&!savedFocus&&(s.battle.view().u32(0x7df4)&8U)){replay(s,journal,assets,root);savedFocus=true;const auto state=storyStateFingerprint(s);renderBattleStory(s,prepareBattleRenderAssets(s),BattleRenderMode::startupInspection);check(storyStateFingerprint(s)==state,"Focus effect rendering must preserve all gameplay");}
        if(finished&&!a.u8(0x504)){returned=true;check(a.i32(0x608)==-1&&a.i32(0x1fc)==1&&a.i32(0x200)==150&&s.battleEffects.bindings.empty()&&!(s.battle.view().u32(0x7df4)&8U),"Focus must finish its parent action and release effect wait/owners");std::cout<<"FOCUS_BATTLE_RETURN frame="<<s.frame<<" ATB="<<a.i32(0x408)<<'\n';}
    }
    check(finished==1&&last==1&&returned&&savedFocus,"Real Focus must finish through normal battle control");
    std::cout<<"2 real Change actions and actual Focus effect/script/parent return; active movement/effect saves verified\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
