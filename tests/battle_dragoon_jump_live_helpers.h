#pragma once
#include "field_story.h"
#include "story_save.h"
#include "battle_spells.h"
#include "battle_render.h"
#include "battle_screen.h"
#include "battle_script_physical.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <set>

using namespace seraph;
namespace {
constexpr unsigned confirm=0x100000,up=0x20000,down=0x80000,left=0x10000,right=0x40000;
void check(bool ok,const char* reason){if(!ok)throw std::runtime_error(reason);}
void configure(FieldStoryRuntime& s,const std::filesystem::path& root){
    const auto messages=std::make_shared<StoryMessages>(storyMessages(Bytes::load(root/"msg0.msd"),1));
    const auto width=[](const std::string& text){return int(text.size())*10;};s.fieldStringWidth=width;
    s.scene.sentenceLayout=[&s,messages,width](int id,int w){return sentenceLines(fieldNameText(messages->records.at(id).text,s.names),w,width);};
    s.scene.messageLayout=[&s,messages,width](int bank,int id,int w){check(bank==0,"Original message bank");const auto& m=messages->records.at(id);return FieldMessageContent{sentenceLines(fieldNameText(m.text,s.names),w,width),fieldNameText(m.speaker,s.names)};};
}
struct Session {
    std::filesystem::path root,out;
    StoryCheckpoint source;
    StoryJournal journal;
    std::unique_ptr<FieldStoryRuntime> s;
    std::vector<std::string> saved;
    bool recordSnapshots=true;
    Session(const StoryCheckpoint& c,const std::filesystem::path& assets,const std::filesystem::path& output):root(assets),out(output),source(c){
        StoryReplay load(c,storyAssetFingerprint(root),10,root,[&](auto& r){configure(r,root);});while(!load.step()){}
        source=load.checkpoint();journal=source.journal;s=load.take();
    }
    void tick(unsigned key=0){const auto before=checkpoint();StoryInput input;input.keys=key;input.confirm=key==confirm;journal.append(input);
        try{check(!applyStoryInput(*s,input).service,"Unhandled live service");}catch(const Unsupported& e){
            if(recordSnapshots){writeStoryCheckpoint(out/"dragoon-jump-latest-stop-before-148.ffs",before);auto failed=checkpoint();failed.boundary=e.what();writeStoryCheckpoint(out/"dragoon-jump-latest-stop-148.ffs",failed);}throw;}}
    StoryCheckpoint checkpoint()const{StoryCheckpoint c;c.assets=source.assets;c.layout=source.layout;c.seed=source.seed;c.frame=s->frame;c.map=s->mapId;c.generation=s->mapGeneration;c.state=storyStateFingerprint(*s);c.journal=journal;return c;}
    void save(const std::string& name){if(!recordSnapshots)return;writeStoryCheckpoint(out/(name+".ffs"),checkpoint());saved.push_back(name);}
    unsigned verify(std::set<std::vector<std::uint8_t>>& images){unsigned replayed=0;check(recordSnapshots,"Isolated setup cannot claim saved-input replay");for(const auto& name:saved){const auto c=readStoryCheckpoint(out/(name+".ffs"));if(!images.insert(Bytes::load(out/(name+".ffs")).data).second)continue;++replayed;StoryReplay replay(c,c.assets,c.layout,root,[&](auto& r){configure(r,root);});while(!replay.step()){}auto restored=replay.take();
        check(storyStateFingerprint(*restored)==c.state,"Complete ordinary Jump checkpoint replay");
    }return replayed;}
};
std::optional<unsigned> menuActor(const FieldStoryRuntime& s){const auto a=battleActorSlot(s.battle.view().u64(0x6e20));if(a&&*a>=0&&*a<13)return unsigned(*a);return {};}
unsigned toward(const BattleMenuRows& rows,int desired){const auto at=std::find(rows.values.begin(),rows.values.end(),desired);if(at==rows.values.end())return 0;const int index=int(at-rows.values.begin()),cols=std::max(1,rows.columns);
    if(rows.cursor/cols!=index/cols)return rows.cursor/cols<index/cols?down:up;
    if(rows.cursor%cols!=index%cols)return rows.cursor%cols<index%cols?right:left;return confirm;}
unsigned commandKey(const FieldStoryRuntime& s,int command){const auto v=s.battle.view();if(!v.u8(0x6e0d)||v.i32(0x6e18)!=1||v.i32(0x6e30)>0||!v.u8(0x6f84+unsigned(command)))return 0;return toward(s.battleControls.rows[0],command);}
unsigned targetKey(const FieldStoryRuntime& s,int desired){const auto v=s.battle.view();const auto a=menuActor(s);check(bool(a),"Actual target-menu actor");
    const auto& rows=s.battleControls.rows.at(s.battle.actor(*a).i32(0x478)+3);
    if(std::find(rows.values.begin(),rows.values.end(),desired)!=rows.values.end())return toward(rows,desired);
    const bool friendSide=desired==-2||(desired>=0&&desired<5);const int mode=v.i32(0x7c54);
    if(friendSide&&(mode==4||mode==5))return left;
    if(!friendSide&&mode<2)return right;
    std::cerr<<"TARGET desired="<<desired<<" owner="<<*a<<" mode="<<mode<<" flags="<<v.u32(0x7c50)<<" rows=";for(int id:rows.values)std::cerr<<id<<",";std::cerr<<" enemies=";for(unsigned k=5;k<13;++k)std::cerr<<k<<":"<<s.battle.actor(k).i32(0x30)<<":"<<s.battle.actor(k).u32(0xb4)<<",";std::cerr<<"\n";throw std::runtime_error("Requested native target row unavailable");
}
}
