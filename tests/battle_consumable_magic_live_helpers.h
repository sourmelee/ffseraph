#pragma once
#include "field_story.h"
#include "story_save.h"
#include "battle_spells.h"
#include "battle_render.h"
#include "battle_screen.h"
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
    Session(const StoryCheckpoint& c,const std::filesystem::path& assets,const std::filesystem::path& output):root(assets),out(output),source(c){
        StoryReplay load(c,storyAssetFingerprint(root),10,root,[&](auto& r){configure(r,root);});while(!load.step()){}
        source=load.checkpoint();journal=source.journal;s=load.take();
    }
    void tick(unsigned key=0){const auto before=checkpoint();StoryInput input;input.keys=key;input.confirm=key==confirm;journal.append(input);
        try{check(!applyStoryInput(*s,input).service,"Unhandled live service");}catch(const Unsupported& e){
            writeStoryCheckpoint(out/"consumable-magic-latest-stop-before-133.ffs",before);auto failed=checkpoint();failed.boundary=e.what();writeStoryCheckpoint(out/"consumable-magic-latest-stop-133.ffs",failed);throw;}}
    StoryCheckpoint checkpoint()const{StoryCheckpoint c;c.assets=source.assets;c.layout=source.layout;c.seed=source.seed;c.frame=s->frame;c.map=s->mapId;c.generation=s->mapGeneration;c.state=storyStateFingerprint(*s);c.journal=journal;return c;}
    void save(const std::string& name){writeStoryCheckpoint(out/(name+".ffs"),checkpoint());saved.push_back(name);}
    void verify(){for(const auto& name:saved){const auto c=readStoryCheckpoint(out/(name+".ffs"));StoryReplay replay(c,c.assets,c.layout,root,[&](auto& r){configure(r,root);});while(!replay.step()){}auto restored=replay.take();
        check(storyStateFingerprint(*restored)==c.state,"Complete HP spell checkpoint replay");
        for(int id=0;id<512;++id)if(restored->resources.palette.controllers.controller(id).magicRotate){
            auto& palette=restored->resources.palette.controllers;const auto before=storyStateFingerprint(*restored);palette.setMagicTargetRotate(id,0xff0000ffU,3);
            check(storyStateFingerprint(*restored)!=before,"Active palette work enters the new checkpoint fingerprint");break;}
    }}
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
struct ItemCast {
    int item=0,magic=0,target=0,stockBefore=0,stockAfter=0,consumptions=0,mpBefore=0,mpAfter=0;unsigned frame=0;
    bool submitted=false,parent=false,returned=false,palette=false;std::set<int> actions;
    std::array<int,13> hpBefore{},hpAfter{},mpBeforeActor{},mpAfterActor{},pendingHP{},pendingMP{};
};
int stock(const Session& session,int item){const auto& bag=*session.s->banks.inventory;return bag.counts.at(bag.activeBag).at(item);}
ItemCast useItem(Session& session,int id,int target,const std::string& stem,bool resumed=false){auto& s=*session.s;auto a=s.battle.actor(0);const auto item=s.battlePersistent.items.at(id).view();const int magic=item.u16(0x1c);const auto m=s.battlePersistent.magic.at(magic).view();ItemCast r;r.item=id;r.magic=magic;r.target=target;r.stockBefore=stock(session,id);r.mpBefore=a.i32(0x38);int previous=r.stockBefore;
    for(unsigned k=0;k<13;++k){const auto t=s.battle.actor(k);r.hpBefore[k]=t.i32(0x30);r.mpBeforeActor[k]=t.i32(0x38);}
    std::size_t history=s.battleEffects.history.size();bool effect=false,palSaved=false,recovered=false,confirmed=false;session.save(stem+"-before");
    for(unsigned i=0;i<3000;++i){unsigned key=0;const auto v=s.battle.view();const auto owner=menuActor(s);
        if(i%2==0&&v.u8(0x6e0d)&&v.i32(0x6e30)<=0){if(owner==std::optional<unsigned>(0)&&!r.submitted&&!resumed){if(v.u8(0x7c4c))key=targetKey(s,target);else if(v.i32(0x6e18)==1)key=commandKey(s,2);else if(v.i32(0x6e18)==3)key=toward(s.battleControls.rows.at(a.i32(0x478)+1),id);}else if(owner&&*owner!=0)key=commandKey(s,3);}
        confirmed|=key==confirm&&v.u8(0x7c4c)&&owner==std::optional<unsigned>(0);session.tick(key);
        r.submitted|=resumed||(confirmed&&a.i32(0x474)==2&&a.i32(0x4d0)==2&&a.i32(0x47c)==id&&!s.battle.view().u8(0x6e0d));
        r.parent|=r.submitted&&a.u8(0x504)&&a.i32(0x508)==10&&a.i32(0x46c)==magic&&a.i32(0x470)==id;
        if(r.parent){for(int d=0;d<=a.i32(0x608);++d)r.actions.insert(a.i32(0x508+32*unsigned(d)));for(unsigned k=0;k<13;++k){const auto t=s.battle.actor(k);if(t.i32(0xc8))r.pendingHP[k]=t.i32(0xc8);if(t.i32(0xd0))r.pendingMP[k]=t.i32(0xd0);if(t.u8(0x62a))r.palette=true;}
            if(!recovered&&!r.hpBefore[1]&&s.battle.actor(1).i32(0x30)>0){session.save(stem+"-recovered");recovered=true;}}
        while(history<s.battleEffects.history.size()){const auto e=s.battleEffects.history[history++];if(r.parent&&e[0]==4&&e[1]==m.i16(0x46)-1&&!effect){session.save(stem+"-effect");effect=true;}}
        if(r.palette&&!palSaved){session.save(stem+"-palette");palSaved=true;}
        const int now=stock(session,id);if(now<previous)++r.consumptions;previous=now;r.returned=r.parent&&!a.u8(0x504)&&a.i32(0x608)==-1;if(r.returned)break;
        check(s.battleGame.current==4,"Item retains actual battle through native return");
    }
    r.frame=s.frame;r.mpAfter=a.i32(0x38);r.stockAfter=stock(session,id);for(unsigned k=0;k<13;++k){const auto t=s.battle.actor(k);r.hpAfter[k]=t.i32(0x30);r.mpAfterActor[k]=t.i32(0x38);check(!t.u8(0x62a),"Item target palette restored");}
    check(r.submitted&&r.parent&&r.returned&&r.actions.count(2)&&r.actions.count(11)&&r.actions.count(12)&&effect,"Actual item cast/use/effect/return");
    check(r.stockBefore-r.stockAfter==1&&r.consumptions==1,"Exactly one original item consumed");check(r.mpAfter>=r.mpBefore,"Consumable spends no caster MP");check(r.palette,"Original consumable target palette runs");check(!(s.battle.view().u32(0x50)&0x3fU),"Item tint completes");
    session.save(stem+"-return");std::cout<<"ITEM "<<id<<" magic="<<magic<<" target="<<target<<" frame="<<r.frame<<" stock="<<r.stockBefore<<"->"<<r.stockAfter<<" MP="<<r.mpBefore<<"->"<<r.mpAfter<<'\n';return r;
}
void itemReport(std::ostream& out,const ItemCast& c){out<<"{\"item\":"<<c.item<<",\"magic\":"<<c.magic<<",\"target\":"<<c.target<<",\"frame\":"<<c.frame<<",\"stock_before\":"<<c.stockBefore<<",\"stock_after\":"<<c.stockAfter<<",\"consumptions\":"<<c.consumptions<<",\"mp_before\":"<<c.mpBefore<<",\"mp_after\":"<<c.mpAfter<<",\"actors\":[";for(unsigned k=0;k<13;++k){if(k)out<<',';out<<"{\"slot\":"<<k<<",\"hp_before\":"<<c.hpBefore[k]<<",\"hp_after\":"<<c.hpAfter[k]<<",\"mp_before\":"<<c.mpBeforeActor[k]<<",\"mp_after\":"<<c.mpAfterActor[k]<<",\"pending_hp\":"<<c.pendingHP[k]<<",\"pending_mp\":"<<c.pendingMP[k]<<'}';}out<<"]}";}
}
