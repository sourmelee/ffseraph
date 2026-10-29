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
            if(recordSnapshots){writeStoryCheckpoint(out/"scripted-strikes-latest-stop-before-146.ffs",before);auto failed=checkpoint();failed.boundary=e.what();writeStoryCheckpoint(out/"scripted-strikes-latest-stop-146.ffs",failed);}throw;}}
    StoryCheckpoint checkpoint()const{StoryCheckpoint c;c.assets=source.assets;c.layout=source.layout;c.seed=source.seed;c.frame=s->frame;c.map=s->mapId;c.generation=s->mapGeneration;c.state=storyStateFingerprint(*s);c.journal=journal;return c;}
    void save(const std::string& name){if(!recordSnapshots)return;writeStoryCheckpoint(out/(name+".ffs"),checkpoint());saved.push_back(name);}
    unsigned verify(std::set<std::vector<std::uint8_t>>& images){unsigned replayed=0;check(recordSnapshots,"Isolated setup cannot claim saved-input replay");for(const auto& name:saved){const auto c=readStoryCheckpoint(out/(name+".ffs"));if(!images.insert(Bytes::load(out/(name+".ffs")).data).second)continue;++replayed;StoryReplay replay(c,c.assets,c.layout,root,[&](auto& r){configure(r,root);});while(!replay.step()){}auto restored=replay.take();
        check(storyStateFingerprint(*restored)==c.state,"Complete HP spell checkpoint replay");
        if(restored->battleGame.current==4&&battleStrikeScriptFrame(restored->battle,restored->battleScene.script)==161){const auto before=storyStateFingerprint(*restored);++restored->battleModels[0].objectPriority;check(storyStateFingerprint(*restored)!=before,"New actor order enters checkpoint fingerprint");}
        for(int id=0;id<512;++id)if(restored->resources.palette.controllers.controller(id).magicRotate){
            auto& palette=restored->resources.palette.controllers;const auto before=storyStateFingerprint(*restored);palette.setMagicTargetRotate(id,0xff0000ffU,3);
            check(storyStateFingerprint(*restored)!=before,"Active palette work enters the new checkpoint fingerprint");break;}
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
struct ItemCast {
    int item=0,magic=0,target=0,stockBefore=0,stockAfter=0,consumptions=0,mpBefore=0,mpAfter=0;unsigned frame=0;
    bool submitted=false,parent=false,returned=false,palette=false;std::set<int> actions;
    std::array<int,13> hpBefore{},hpAfter{},mpBeforeActor{},mpAfterActor{},pendingHP{},pendingMP{};
    std::array<unsigned,13> statusBefore{},statusAfter{},removed{};
};
int stock(const Session& session,int item){const auto& bag=*session.s->banks.inventory;return bag.counts.at(bag.activeBag).at(item);}
ItemCast useItem(Session& session,int id,int target,const std::string& stem,bool resumed=false){auto& s=*session.s;auto a=s.battle.actor(0);const auto item=s.battlePersistent.items.at(id).view();const int magic=item.u16(0x1c);const auto m=s.battlePersistent.magic.at(magic).view();ItemCast r;r.item=id;r.magic=magic;r.target=target;r.stockBefore=stock(session,id);r.mpBefore=a.i32(0x38);int previous=r.stockBefore;
    for(unsigned k=0;k<13;++k){const auto t=s.battle.actor(k);r.hpBefore[k]=t.i32(0x30);r.mpBeforeActor[k]=t.i32(0x38);r.statusBefore[k]=t.u32(0xb4);}
    std::size_t history=s.battleEffects.history.size();bool effect=false,palSaved=false,recovered=false,confirmed=false;session.save(stem+"-before");
    for(unsigned i=0;i<3000;++i){unsigned key=0;const auto v=s.battle.view();const auto owner=menuActor(s);
        if(i%2==0&&v.u8(0x6e0d)&&v.i32(0x6e30)<=0){if(owner==std::optional<unsigned>(0)&&!r.submitted&&!resumed){if(v.u8(0x7c4c))key=targetKey(s,target);else if(v.i32(0x6e18)==1)key=commandKey(s,2);else if(v.i32(0x6e18)==3)key=toward(s.battleControls.rows.at(a.i32(0x478)+1),id);}else if(owner&&*owner!=0)key=commandKey(s,3);}
        confirmed|=key==confirm&&v.u8(0x7c4c)&&owner==std::optional<unsigned>(0);session.tick(key);
        r.submitted|=resumed||(confirmed&&a.i32(0x474)==2&&a.i32(0x4d0)==2&&a.i32(0x47c)==id&&!s.battle.view().u8(0x6e0d));
        r.parent|=r.submitted&&a.u8(0x504)&&a.i32(0x508)==10&&a.i32(0x46c)==magic&&a.i32(0x470)==id;
        if(r.parent){for(int d=0;d<=a.i32(0x608);++d)r.actions.insert(a.i32(0x508+32*unsigned(d)));for(unsigned k=0;k<13;++k){const auto t=s.battle.actor(k);r.removed[k]|=(t.u32(0xd8)|t.u32(0xdc))&t.u32(0xb4);if(t.i32(0xc8))r.pendingHP[k]=t.i32(0xc8);if(t.i32(0xd0))r.pendingMP[k]=t.i32(0xd0);if(t.u8(0x62a))r.palette=true;}
            if(!recovered&&!r.hpBefore[1]&&s.battle.actor(1).i32(0x30)>0){session.save(stem+"-recovered");recovered=true;}}
        while(history<s.battleEffects.history.size()){const auto e=s.battleEffects.history[history++];if(r.parent&&e[0]==4&&e[1]==m.i16(0x46)-1&&!effect){session.save(stem+"-effect");effect=true;}}
        if(r.palette&&!palSaved){session.save(stem+"-palette");palSaved=true;}
        const int now=stock(session,id);if(now<previous)++r.consumptions;previous=now;r.returned=r.parent&&!a.u8(0x504)&&a.i32(0x608)==-1;if(r.returned)break;
        check(s.battleGame.current==4,"Item retains actual battle through native return");
    }
    r.frame=s.frame;r.mpAfter=a.i32(0x38);r.stockAfter=stock(session,id);for(unsigned k=0;k<13;++k){const auto t=s.battle.actor(k);r.hpAfter[k]=t.i32(0x30);r.mpAfterActor[k]=t.i32(0x38);r.statusAfter[k]=t.u32(0xb4);check(!t.u8(0x62a),"Item target palette restored");}
    check(r.submitted&&r.parent&&r.returned&&r.actions.count(2)&&r.actions.count(11)&&r.actions.count(12)&&effect,"Actual item cast/use/effect/return");
    check(r.stockBefore-r.stockAfter==1&&r.consumptions==1,"Exactly one original item consumed");check(r.mpAfter>=r.mpBefore,"Consumable spends no caster MP");check(r.palette,"Original consumable target palette runs");check(!(s.battle.view().u32(0x50)&0x3fU),"Item tint completes");
    session.save(stem+"-return");std::cout<<"ITEM "<<id<<" magic="<<magic<<" target="<<target<<" frame="<<r.frame<<" stock="<<r.stockBefore<<"->"<<r.stockAfter<<" MP="<<r.mpBefore<<"->"<<r.mpAfter<<'\n';return r;
}
void itemReport(std::ostream& out,const ItemCast& c){out<<"{\"item\":"<<c.item<<",\"magic\":"<<c.magic<<",\"target\":"<<c.target<<",\"frame\":"<<c.frame<<",\"stock_before\":"<<c.stockBefore<<",\"stock_after\":"<<c.stockAfter<<",\"consumptions\":"<<c.consumptions<<",\"mp_before\":"<<c.mpBefore<<",\"mp_after\":"<<c.mpAfter<<",\"actors\":[";for(unsigned k=0;k<13;++k){if(k)out<<',';out<<"{\"slot\":"<<k<<",\"hp_before\":"<<c.hpBefore[k]<<",\"hp_after\":"<<c.hpAfter[k]<<",\"mp_before\":"<<c.mpBeforeActor[k]<<",\"mp_after\":"<<c.mpAfterActor[k]<<",\"pending_hp\":"<<c.pendingHP[k]<<",\"pending_mp\":"<<c.pendingMP[k]<<",\"status_before\":"<<c.statusBefore[k]<<",\"status_after\":"<<c.statusAfter[k]<<",\"actual_removed_before_reflection\":"<<c.removed[k]<<'}';}out<<"]}";}
struct Cast {
    int spell=0,target=0,mpBefore=0,mpAfter=0,cost=0,charges=0,paid=0;
    unsigned frame=0,frames=0;
    bool submitted=false,parent=false,returned=false,palette=false,screen=false;
    unsigned targetEffectPlays=0,blackAlpha=0;
    std::set<int> actions,targets,effects,paletted;
    std::array<int,13> hpBefore{},hpAfter{},pending{},pendingMP{},mpBeforeActor{},mpAfterActor{};
    std::array<unsigned,13> statusBefore{},statusAfter{},added{},cleared{},hitByFlags{};
    std::set<int> reflectedSources,reflectedDestinations;
};
Cast cast(Session& session,int spell,int target,const std::string& stem,bool resumed=false,bool phases=true){
    auto& s=*session.s;auto a=s.battle.actor(0);const int command=s.battlePersistent.magic.at(spell).view().u8(0x10)==16?5:s.battlePersistent.magic.at(spell).view().u8(0x10)==1?6:7;
    const auto record=s.battlePersistent.magic.at(spell).view();const int effectEntry=record.i16(0x46)>0?record.i16(0x46)-1:record.i16((target==-2||(target>=0&&target<5))?0x48:0x4a)-1;
    Cast r;r.spell=spell;r.target=target;r.submitted=resumed;r.mpBefore=a.i32(0x38);r.cost=battleMagicCost(s.battlePersistent,a,s.battlePersistent.magic.at(spell).view());int previousMP=r.mpBefore;
    for(unsigned slot=0;slot<13;++slot){r.mpBeforeActor[slot]=s.battle.actor(slot).i32(0x38);r.hpBefore[slot]=s.battle.actor(slot).i32(0x30);r.statusBefore[slot]=s.battle.actor(slot).u32(0xb4);}
    const auto history=s.battleEffects.history.size();std::size_t nextHistory=history;bool effectSaved=false,paletteSaved=false,fadeSaved=false,targetConfirmed=false,listConfirmed=false;if(phases)session.save(stem+"-before");
    for(unsigned i=0;i<2500;++i){unsigned key=0;const auto v=s.battle.view();const auto owner=menuActor(s);
        if(!resumed&&i%2==0&&v.u8(0x6e0d)&&v.i32(0x6e30)<=0){
            if(owner==std::optional<unsigned>(0)&&!r.submitted){if(v.u8(0x7c4c))key=targetKey(s,target);
                else if(v.i32(0x6e18)==1)key=commandKey(s,command);
                else if(v.i32(0x6e18)==2){const auto& rows=s.battleControls.rows.at(a.i32(0x478)+1);const auto at=std::find(rows.values.begin(),rows.values.end(),spell);check(at!=rows.values.end(),"Actual learned spell row");check(v.u8(0x79cc+unsigned(at-rows.values.begin())),"Native spell enable");key=toward(rows,spell);}
            }else if(owner&&*owner!=0)key=commandKey(s,3);
        }else if(resumed&&i%2==0&&owner&&*owner!=0)key=commandKey(s,3);
        listConfirmed|=key==confirm&&v.i32(0x6e18)==2&&owner==std::optional<unsigned>(0);
        targetConfirmed|=key==confirm&&v.u8(0x7c4c)&&owner==std::optional<unsigned>(0);
        session.tick(key);++r.frames;
        r.submitted|=(targetConfirmed||listConfirmed)&&a.i32(0x474)==command&&a.i32(0x4d0)==1&&a.i32(0x47c)==spell&&!s.battle.view().u8(0x6e0d);
        r.parent|=r.submitted&&a.u8(0x504)&&a.i32(0x508)==10&&a.i32(0x46c)==spell;
        if(r.parent){const int depth=a.i32(0x608);for(int d=0;d<=depth;++d)r.actions.insert(a.i32(0x508+32*unsigned(d)));
            for(unsigned slot=0;slot<13;++slot){const auto t=s.battle.actor(slot);if(t.i32(0xd0))r.pendingMP[slot]=t.i32(0xd0);r.hitByFlags[slot]|=t.u32(0x1a4);r.added[slot]|=t.u32(0xe0)|t.u32(0xe4);r.cleared[slot]|=t.u32(0xd8)|t.u32(0xdc);if(t.i32(0xc8)){r.targets.insert(int(slot));r.pending[slot]=t.i32(0xc8);}
                if(t.u8(0x62a)){r.palette=true;r.paletted.insert(int(slot));}}
            for(unsigned j=0;j<s.battle.view().u32(0x7f08);++j){const auto original=battleActorSlot(s.battle.view().u64(0x7f10+8*j));if(original&&*original>=0&&*original<13&&(s.battle.actor(unsigned(*original)).u32(0xbc)&4U)){
                const auto destination=battleActorSlot(s.battle.view().u64(0x7f80+8*j));check(destination&&*destination>=0&&*destination<13,"Original reflected alternate owner");r.reflectedSources.insert(*original);r.reflectedDestinations.insert(*destination);}}
            r.screen|=(s.battle.view().u32(0x50)&1U)!=0;
            if(const auto rgba=battleScreenColor(s.battle,0x50);rgba&&(*rgba>>8)==0&&(*rgba&255U)){
                r.blackAlpha=std::max(r.blackAlpha,unsigned(*rgba&255U));
                if(phases&&!fadeSaved){session.save(stem+"-fade");fadeSaved=true;}
            }
        }
        while(nextHistory<s.battleEffects.history.size()){const auto e=s.battleEffects.history[nextHistory++];if(r.parent&&e[0]==4){r.effects.insert(e[1]);
            if(e[1]==effectEntry)++r.targetEffectPlays;
            if(!effectSaved&&(e[1]==effectEntry||(!r.reflectedSources.empty()&&e[1]==45))){if(phases)session.save(stem+"-effect");effectSaved=true;}}}
        if(r.palette&&!paletteSaved){if(phases)session.save(stem+"-palette");paletteSaved=true;}
        const int mp=a.i32(0x38);if(mp<previousMP){++r.charges;r.paid+=previousMP-mp;}previousMP=mp;
        r.returned=r.parent&&!a.u8(0x504)&&a.i32(0x608)==-1;
        if(r.returned)break;
        check(s.battleGame.current==4,"Battle must retain the real spell action through return");
    }
    r.frame=s.frame;r.mpAfter=a.i32(0x38);for(unsigned slot=0;slot<13;++slot){r.mpAfterActor[slot]=s.battle.actor(slot).i32(0x38);r.hpAfter[slot]=s.battle.actor(slot).i32(0x30);r.statusAfter[slot]=s.battle.actor(slot).u32(0xb4);}
    check(r.submitted&&r.parent&&r.actions.count(2)&&r.actions.count(11)&&r.actions.count(12)&&r.returned,"Actual command/casting/use/effect and complete native return");
    const bool onlyReflected=!r.reflectedSources.empty()&&!r.targetEffectPlays;
    check(r.effects.count(effectEntry)||(onlyReflected&&r.effects.count(45)),"Native spell target or reflected shield effect entry");
    check(r.paid==r.cost&&r.charges==1,"Single exact native MP payment");
    const bool missedAddition=target>=0&&s.battlePersistent.magic.at(spell).view().u8(0x3e)==1&&!r.added.at(target);
    if(onlyReflected)check(!r.palette,"Fully reflected spell uses native shield effect without target palette");
    else if(s.battlePersistent.magic.at(spell).view().u8(0x52)&&!missedAddition)check(r.palette&&!r.paletted.empty(),"Actual target palette owner");
    else if(missedAddition)check(!r.palette,"Missed basic status must not receive an eligible-target palette");
    else check(!r.palette,"Spells without a target palette must not create one");
    for(int slot:r.paletted)check(!s.battle.actor(unsigned(slot)).u8(0x62a),"Target status palette restored at action return");
    check(!(s.battle.view().u32(0x50)&0x3fU),"Native global tint sequence completes");
    session.save(stem+"-return");std::cout<<"CAST "<<spell<<" target="<<target<<" frame="<<r.frame<<" MP="<<r.mpBefore<<"->"<<r.mpAfter<<" palettes="<<r.paletted.size()<<'\n';return r;
}
void reportCast(std::ostream& out,const Cast& r){out<<"{\"spell\":"<<r.spell<<",\"target\":"<<r.target<<",\"return_frame\":"<<r.frame<<",\"elapsed_frames\":"<<r.frames<<",\"mp_before\":"<<r.mpBefore<<",\"mp_after\":"<<r.mpAfter<<",\"native_cost\":"<<r.cost<<",\"mp_payments\":"<<r.charges<<",\"mp_paid\":"<<r.paid<<",\"palette\":"<<r.palette<<",\"screen_tint\":"<<r.screen<<",\"paletted_targets\":[";bool comma=false;for(int n:r.paletted){if(comma)out<<',';comma=true;out<<n;}out<<"],\"reflected_sources\":[";comma=false;for(int n:r.reflectedSources){if(comma)out<<',';comma=true;out<<n;}out<<"],\"reflected_destinations\":[";comma=false;for(int n:r.reflectedDestinations){if(comma)out<<',';comma=true;out<<n;}out<<"],\"hit_by_flags\":[";for(unsigned i=0;i<13;++i){if(i)out<<',';out<<r.hitByFlags[i];}out<<"],\"actors\":[";
    for(unsigned slot=0;slot<13;++slot){if(slot)out<<',';out<<"{\"slot\":"<<slot<<",\"hp_before\":"<<r.hpBefore[slot]<<",\"hp_after\":"<<r.hpAfter[slot]<<",\"pending_delta\":"<<r.pending[slot]<<",\"mp_before\":"<<r.mpBeforeActor[slot]<<",\"mp_after\":"<<r.mpAfterActor[slot]<<",\"pending_mp\":"<<r.pendingMP[slot]<<",\"status_before\":"<<r.statusBefore[slot]<<",\"status_after\":"<<r.statusAfter[slot]<<",\"queued_add\":"<<r.added[slot]<<",\"queued_clear\":"<<r.cleared[slot]<<'}';}out<<"]}";}
}
