#include "field_story.h"
#include "story_save.h"
#include "battle_spells.h"
#include "battle_render.h"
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
            writeStoryCheckpoint(out/"hp-magic-latest-stop-before-124.ffs",before);auto failed=checkpoint();failed.boundary=e.what();writeStoryCheckpoint(out/"hp-magic-latest-stop-124.ffs",failed);throw;}}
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
    throw std::runtime_error("Requested native target row unavailable");
}
struct Cast {
    int spell=0,target=0,mpBefore=0,mpAfter=0,cost=0,charges=0;
    unsigned frame=0,frames=0;
    bool submitted=false,parent=false,returned=false,palette=false,screen=false;
    std::set<int> actions,targets,effects,paletted;
    std::array<int,13> hpBefore{},hpAfter{},pending{};
};
Cast cast(Session& session,int spell,int target,const std::string& stem,bool resumed=false,bool phases=true){
    auto& s=*session.s;auto a=s.battle.actor(0);const int command=s.battlePersistent.magic.at(spell).view().u8(0x10)==1?6:7;
    Cast r;r.spell=spell;r.target=target;r.submitted=resumed;r.mpBefore=a.i32(0x38);r.cost=battleMagicCost(s.battlePersistent,a,s.battlePersistent.magic.at(spell).view());int previousMP=r.mpBefore;
    for(unsigned slot=0;slot<13;++slot)r.hpBefore[slot]=s.battle.actor(slot).i32(0x30);
    const auto history=s.battleEffects.history.size();std::size_t nextHistory=history;bool effectSaved=false,paletteSaved=false;if(phases)session.save(stem+"-before");
    for(unsigned i=0;i<2500;++i){unsigned key=0;const auto v=s.battle.view();const auto owner=menuActor(s);
        if(!resumed&&i%2==0&&v.u8(0x6e0d)&&v.i32(0x6e30)<=0){
            if(owner==std::optional<unsigned>(0)&&!r.submitted){if(v.u8(0x7c4c))key=targetKey(s,target);
                else if(v.i32(0x6e18)==1)key=commandKey(s,command);
                else if(v.i32(0x6e18)==2){const auto& rows=s.battleControls.rows.at(a.i32(0x478)+1);const auto at=std::find(rows.values.begin(),rows.values.end(),spell);check(at!=rows.values.end(),"Actual learned spell row");check(v.u8(0x79cc+unsigned(at-rows.values.begin())),"Native spell enable");key=toward(rows,spell);}
            }else if(owner&&*owner!=0)key=commandKey(s,3);
        }else if(resumed&&i%2==0&&owner&&*owner!=0)key=commandKey(s,3);
        session.tick(key);++r.frames;
        r.submitted|=a.i32(0x474)==command&&a.i32(0x4d0)==1&&a.i32(0x47c)==spell&&!s.battle.view().u8(0x6e0d);
        r.parent|=r.submitted&&a.u8(0x504)&&a.i32(0x508)==10&&a.i32(0x46c)==spell;
        if(r.parent){const int depth=a.i32(0x608);for(int d=0;d<=depth;++d)r.actions.insert(a.i32(0x508+32*unsigned(d)));
            for(unsigned slot=0;slot<13;++slot){const auto t=s.battle.actor(slot);if(t.i32(0xc8)){r.targets.insert(int(slot));r.pending[slot]=t.i32(0xc8);}
                if(t.u8(0x62a)){r.palette=true;r.paletted.insert(int(slot));}}
            r.screen|=(s.battle.view().u32(0x50)&1U)!=0;
        }
        while(nextHistory<s.battleEffects.history.size()){const auto e=s.battleEffects.history[nextHistory++];if(r.parent&&e[0]==4){r.effects.insert(e[1]);
            if(!effectSaved&&e[1]==s.battlePersistent.magic.at(spell).view().i16(0x46)-1){if(phases)session.save(stem+"-effect");effectSaved=true;}}}
        if(r.palette&&!paletteSaved){if(phases)session.save(stem+"-palette");paletteSaved=true;}
        const int mp=a.i32(0x38);if(mp<previousMP)++r.charges;previousMP=mp;
        r.returned=r.parent&&!a.u8(0x504)&&a.i32(0x608)==-1;
        if(r.returned)break;
        check(s.battleGame.current==4,"Battle must retain the real spell action through return");
    }
    r.frame=s.frame;r.mpAfter=a.i32(0x38);for(unsigned slot=0;slot<13;++slot)r.hpAfter[slot]=s.battle.actor(slot).i32(0x30);
    check(r.submitted&&r.parent&&r.actions.count(2)&&r.actions.count(11)&&r.actions.count(12)&&r.returned,"Actual command/casting/use/effect and complete native return");
    check(r.effects.count(s.battlePersistent.magic.at(spell).view().i16(0x46)-1),"Native spell target effect entry");
    check(r.mpBefore-r.mpAfter==r.cost&&r.charges==1,"Single exact native MP payment");
    if(s.battlePersistent.magic.at(spell).view().u8(0x52))check(r.palette&&!r.paletted.empty(),"Actual target palette owner");
    else check(!r.palette,"Spells without a target palette must not create one");
    for(int slot:r.paletted)check(!s.battle.actor(unsigned(slot)).u8(0x62a),"Target status palette restored at action return");
    check(!(s.battle.view().u32(0x50)&0x3fU),"Native global tint sequence completes");
    session.save(stem+"-return");std::cout<<"CAST "<<spell<<" target="<<target<<" frame="<<r.frame<<" MP="<<r.mpBefore<<"->"<<r.mpAfter<<" palettes="<<r.paletted.size()<<'\n';return r;
}
void reportCast(std::ostream& out,const Cast& r){out<<"{\"spell\":"<<r.spell<<",\"target\":"<<r.target<<",\"return_frame\":"<<r.frame<<",\"elapsed_frames\":"<<r.frames<<",\"mp_before\":"<<r.mpBefore<<",\"mp_after\":"<<r.mpAfter<<",\"native_cost\":"<<r.cost<<",\"mp_payments\":"<<r.charges<<",\"palette\":"<<r.palette<<",\"screen_tint\":"<<r.screen<<",\"paletted_targets\":[";bool comma=false;for(int n:r.paletted){if(comma)out<<',';comma=true;out<<n;}out<<"],\"actors\":[";
    for(unsigned slot=0;slot<13;++slot){if(slot)out<<',';out<<"{\"slot\":"<<slot<<",\"hp_before\":"<<r.hpBefore[slot]<<",\"hp_after\":"<<r.hpAfter[slot]<<",\"pending_delta\":"<<r.pending[slot]<<'}';}out<<"]}";}
}
int main(int argc,char** argv){try{
    std::cout<<std::unitbuf;check(argc==4,"Expected retail assets, archived reports and isolated output");const std::filesystem::path root=argv[1],reports=argv[2],out=argv[3];std::filesystem::create_directories(out);
    const auto old=readStoryCheckpoint(reports/"battle-execution-live-spell-25-stop-123.ffs");const auto before=readStoryCheckpoint(reports/"battle-execution-live-spell-25-before-123.ffs");
    check(old.state==17507676108508280030ULL&&before.state==542552795140279719ULL,"Frozen123 Fire captures");Session fire(old,root,out);
    check(fire.source.boundary.empty()&&storyStateFingerprint(*fire.s)==before.state,"Old failed Fire state verified, then exact successful prefix rebuilt");
    auto wrong=old;wrong.state^=1;bool rejected=false;try{Session invalid(wrong,root,out);}catch(const std::exception&){rejected=true;}check(rejected,"Changed old failed state rejected");
    std::vector<Cast> results;results.push_back(cast(fire,25,5,"hp-magic-fire-124",true));check(results.back().hpAfter[5]<results.back().hpBefore[5],"Resumed Fire damages its real selected enemy");fire.verify();
    const auto prefix=readStoryCheckpoint(reports/"battle-execution-before-actions-123.ffs");Session ice(prefix,root,out);results.push_back(cast(ice,26,-4,"hp-magic-blizzard-all-124"));
    check(results.back().paletted.count(5)&&results.back().paletted.count(6)&&results.back().hpAfter[5]<results.back().hpBefore[5]&&results.back().hpAfter[6]<results.back().hpBefore[6],"Blizzard all damages both actual Goblins");ice.verify();
    Session healing(prefix,root,out);results.push_back(cast(healing,25,-2,"hp-magic-party-fire-124"));const auto injury=results.back();
    check(injury.hpAfter[0]>0&&injury.hpAfter[1]>0&&injury.hpAfter[0]<injury.hpBefore[0]&&injury.hpAfter[1]<injury.hpBefore[1],"UI-selected party Fire creates two real surviving injuries");
    results.push_back(cast(healing,7,-2,"hp-magic-cura-all-124"));const auto& cure=results.back();
    check(cure.hpAfter[0]>cure.hpBefore[0]&&cure.hpAfter[1]>cure.hpBefore[1]&&cure.pending[0]>0&&cure.pending[1]>0,"Cura all restores both actually injured party members");healing.verify();
    unsigned extraReplays=0;for(int spell:{13,19,27,31,32,33,46}){Session extra(prefix,root,out);const auto stem="hp-magic-spell-"+std::to_string(spell)+"-124";
        results.push_back(cast(extra,spell,spell<25?0:5,stem,false,false));extra.verify();extraReplays+=unsigned(extra.saved.size());}
    std::ofstream output(out/"hp-magic-live-124.json");check(bool(output),"Live evidence report");output<<std::boolalpha<<"{\"runtime\":\""<<checkpointRuntime<<"\",\"seed\":"<<prefix.seed<<",\"layout\":"<<prefix.layout<<",\"old_partial_verified\":true,\"tampered_old_state_rejected\":true,\"full_checkpoint_replays\":"<<fire.saved.size()+ice.saved.size()+healing.saved.size()+extraReplays<<",\"casts\":[";
    for(unsigned i=0;i<results.size();++i){if(i)output<<',';reportCast(output,results[i]);}output<<"]}\n";check(bool(output),"Write live evidence");return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
