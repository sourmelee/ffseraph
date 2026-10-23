#include "field_story.h"
#include "story_save.h"
#include "battle_render.h"
#include "battle_message.h"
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
    check(argc>=3&&argc<=5,"Expected assets, original encounter checkpoint and optional evidence directory");const std::filesystem::path root=argv[1];const auto assets=storyAssetFingerprint(root);
    const std::filesystem::path output=argc>=4?argv[3]:"";if(!output.empty())std::filesystem::create_directories(output);
    for(int route=argc==5?std::stoi(argv[4]):1;route<=5;++route){const int spell=route==4?1:route==5?3:route;
        const auto source=route==5?std::filesystem::path(argv[2]).parent_path()/"pc_checkpoint_0_1_104_status.ffs":std::filesystem::path(argv[2]);
        auto old=readStoryCheckpoint(source);StoryReplay load(old,assets,10,root,[&](auto& r){configure(r,root);});while(!load.step()){}auto ptr=load.take();auto& s=*ptr;auto j=load.checkpoint().journal;
        auto v=s.battle.view();auto a=s.battle.actor(1);const auto mp=a.i32(0x38);bool selected=false,active=false,returned=false,effects=false,saved=false,menuSaved=false,heal=false,hpMessage=false,weakMessage=false,hpCaptured=false;int poisonTarget=-1;unsigned effectFrame=0;std::size_t history=s.battleEffects.history.size();
        const auto capture=[&](const std::string& label){if(!output.empty())writeStoryCheckpoint(output/(label+".ffs"),checkpoint(s,j,assets));};
        bool poisonBefore=false;for(unsigned i=0;i<5;++i)if(s.battle.actor(i).u32(0xb4)&3U){poisonBefore=true;poisonTarget=int(i);}
        for(int i=0;i<1200&&!returned;++i){unsigned key=0;
            if(s.frame%2==0){if(v.u8(0x7c4c)){
                    const bool own=v.i32(0x6e18)==2&&battleActorSlot(v.u64(0x6e20))==std::optional<int>(1);key=0x100000;
                    if(own){const auto& rows=s.battleControls.rows[3];const int target=route==4?-2:route==5&&poisonTarget>=0?poisonTarget:(spell==1?1:0);const auto at=std::find(rows.values.begin(),rows.values.end(),target);
                        if(spell!=2&&at!=rows.values.end()){const auto wanted=int(at-rows.values.begin());key=rows.cursor<wanted?0x80000:rows.cursor>wanted?0x20000:0x100000;}
                        if(key==0x100000)selected=true;
                    }
                }else if(v.u8(0x6e0d)&&v.i32(0x6e18)==1){const auto owner=battleActorSlot(v.u64(0x6e20));key=commandInput(s,owner&&*owner==1&&!selected?"White Magic":"Attack");}
                else if(v.u8(0x6e0d)&&v.i32(0x6e18)==2){const auto& rows=s.battleControls.rows[1];int at=-1;for(unsigned n=0;n<rows.values.size();++n)if(rows.values[n]==spell)at=int(n);check(at>=0,"Actual spell missing");key=rows.cursor/rows.columns<at/rows.columns?0x80000:rows.cursor/rows.columns>at/rows.columns?0x20000:rows.cursor%rows.columns<at%rows.columns?0x40000:rows.cursor%rows.columns>at%rows.columns?0x10000:0x100000;}
            }
            try{tick(s,j,key);}catch(const std::exception&){std::cerr<<"AT route="<<route<<" spell="<<spell<<" frame="<<s.frame<<" MP="<<a.i32(0x38)<<" action="<<a.i32(0x508)<<" depth="<<a.i32(0x608)<<'\n';throw;}
            active|=a.u8(0x504)&&a.i32(0x508)==10&&a.i32(0x46c)==spell;
            if(!selected)for(unsigned n=0;n<5;++n)if(s.battle.actor(n).u32(0xb4)&3U){poisonBefore=true;poisonTarget=int(n);}
            if(route==1&&!menuSaved&&v.u8(0x6e0d)&&v.i32(0x6e18)==2){capture("menu");replay(s,j,assets,root);menuSaved=true;}
            while(history<s.battleEffects.history.size()){const auto e=s.battleEffects.history[history++];if(e[0]==4&&e[1]==(spell==1?33:spell==2?36:272)){effects=true;effectFrame=s.frame;std::cout<<"SPELL_EFFECT route="<<route<<" frame="<<s.frame<<" bank="<<e[0]<<" entry="<<e[1]<<'\n';}}
            if(active){for(unsigned n=0;n<5;++n)heal|=s.battle.actor(n).i32(0xc8)>0;
                const int depth=a.i32(0x608);if(depth>=0&&a.i32(0x508+32*depth)==14)if(auto text=battleTopMessageText(s.battle)){hpMessage|=text->find('/')!=std::string::npos;weakMessage|=a.i32(0x510+32*depth)==1&&text->find('/')==std::string::npos;}
            }
            if(effectFrame&&s.frame==effectFrame+8){const auto before=storyStateFingerprint(s);const auto rendered=renderBattleStory(s,prepareBattleRenderAssets(s),BattleRenderMode::setupInspection);check(rendered.pixels.width==640&&storyStateFingerprint(s)==before,"Spell drawing must be read-only");
                capture("route-"+std::to_string(route)+"-effect");if(route==1||route==2){replay(s,j,assets,root);saved=true;}}
            if(route==2&&hpMessage&&!hpCaptured){capture("libra-hp");hpCaptured=true;}
            returned=active&&!a.u8(0x504);
        }
        const int cost=spell==1?4:spell==2?1:3;std::cout<<"SPELL route="<<route<<" id="<<spell<<" frame="<<s.frame<<" return="<<returned<<" MP="<<mp<<"->"<<a.i32(0x38)<<" healingQueued="<<heal<<" poisonInitially="<<poisonBefore<<" LibraHP="<<hpMessage<<" LibraWeakness="<<weakMessage<<'\n';
        check(selected&&active&&returned&&effects&&a.i32(0x38)==mp-cost,"Spell must charge MP once, execute its real effect and return to battle");
        if(spell==1)check(heal,"Actual Cure must queue healing");if(spell==2)check(hpMessage&&weakMessage,"Libra must show HP and weakness messages");
        if(route==1||route==2)check(saved,"Active spell effect save replay");
        if(route==5){check(poisonBefore,"Actual poison provenance");bool poisonAfter=false;for(unsigned i=0;i<5;++i)poisonAfter|=(s.battle.actor(i).u32(0xb4)&3U)!=0;check(!poisonAfter,"Real Poisona must clear the actual poison");}
        capture("route-"+std::to_string(route)+"-return");
    }
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
