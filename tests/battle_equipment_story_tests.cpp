#include "field_story.h"
#include "story_save.h"
#include "battle_render.h"
#include "battle_equipment.h"
#include <iostream>
#include <set>
using namespace seraph;
namespace {
void check(bool b,const char* why){if(!b)throw std::runtime_error(why);}
void configure(FieldStoryRuntime& s,const std::filesystem::path& root){
    const auto messages=std::make_shared<StoryMessages>(storyMessages(Bytes::load(root/"msg0.msd"),1));
    const auto width=[](const std::string& t){return int(t.size())*10;};s.fieldStringWidth=width;
    s.scene.sentenceLayout=[&s,messages,width](int id,int w){return sentenceLines(fieldNameText(messages->records.at(id).text,s.names),w,width);};
    s.scene.messageLayout=[&s,messages,width](int,int id,int w){const auto& m=messages->records.at(id);return FieldMessageContent{sentenceLines(fieldNameText(m.text,s.names),w,width),fieldNameText(m.speaker,s.names)};};
}
void tick(FieldStoryRuntime& s,StoryJournal& j,unsigned key=0){StoryInput input;input.keys=key;input.confirm=key==0x100000;j.append(input);check(!applyStoryInput(s,input).service,"Unhandled service");}
void press(FieldStoryRuntime& s,StoryJournal& j,unsigned key){tick(s,j,key);tick(s,j);}
void replay(const FieldStoryRuntime& s,const StoryJournal& j,std::uint64_t assets,const std::filesystem::path& root){
    StoryCheckpoint c;c.assets=assets;c.layout=10;c.state=storyStateFingerprint(s);c.frame=s.frame;c.map=s.mapId;c.generation=s.mapGeneration;c.journal=j;
    StoryReplay restore(c,assets,10,root,[&](auto& r){configure(r,root);});while(!restore.step()){}auto copy=restore.take();
    check(storyStateFingerprint(*copy)==c.state,"Equipment save must reconstruct complete gameplay owners");
    check(copy->battleControls.rows[5].values==s.battleControls.rows[5].values&&copy->battleControls.rows[5].cursor==s.battleControls.rows[5].cursor,"Equipment save must rebuild list and keyboard focus");
}
}
int main(int argc,char** argv){try{
    check(argc==2,"Expected retail assets");const std::filesystem::path root=argv[1];const auto assets=storyAssetFingerprint(root);FieldStoryRuntime s(root);configure(s,root);StoryJournal j;
    const std::set<unsigned> opening{533,700,800,1360,2000,2200,3000,3200,3600,3800,4000,4200};
    while(s.frame<4490){tick(s,j,opening.count(s.frame)?0x100000:0);const auto v=s.battle.view();if(v.u8(0x6e0d)&&v.i32(0x6e18)==1&&v.i32(0x6e30)<=0)break;}
    auto v=s.battle.view();check(v.i32(0x6e18)==1,"Real battle command menu");const auto original=s.battlePersistent.members.at(0);const auto originalBag=*s.banks.inventory;const auto random=s.battlePersistent.random.used();
    const int sword=original.view().i16(0x4e);check(sword>0&&!original.view().i16(0x50),"Real Sol hand provenance");
    press(s,j,0x80000);press(s,j,0x100000);check(v.i32(0x6e18)==3,"Open actual Item list");press(s,j,0x20000);press(s,j,0x100000);
    check(v.i32(0x6e18)==4&&s.battleControls.rows[5].values==std::vector<int>({-1,0}),"Equipment must offer native Remove at odd index in empty original bag");
    // Choose Remove: actual original equipment, no test inventory injected.
    press(s,j,0x40000);press(s,j,0x100000);auto a=s.battle.actor(0);auto m=s.battlePersistent.members.at(0).view();
    check(!m.i16(0x4e)&&!a.i32(0x164)&&s.banks.inventory->counts[0][sword]==1,"Remove must transfer the real weapon to its bag");
    check(a.i32(0x4c)==m.i32(0x20c)&&a.i32(0x16c)==0&&a.i32(0x160)==1,"Remove must refresh derived stats and bare-hand action parameters");
    check(a.i32(0x4c)!=original.view().i32(0x20c),"Removing the original sword must change attack");
    replay(s,j,assets,root);
    // Header navigation to the empty left hand and back; cancellation keeps
    // the already committed removal, without taking a turn or drawing RNG.
    press(s,j,0x20000);press(s,j,0x40000);check(v.i32(0x6e18)==5&&s.battleControls.rows[5].cursor==-1,"Select actual left hand");
    press(s,j,0x400000);check(v.i32(0x6e18)==3&&!m.i16(0x4e),"Equipment Back keeps committed changes and returns to Items");
    press(s,j,0x20000);press(s,j,0x100000);check(v.i32(0x6e18)==4,"Reopen equipment using original handedness");
    check(s.battleControls.rows[5].values[0]==sword,"Bag list must expose the removed original sword");press(s,j,0x100000);
    check(m.i16(0x4e)==sword&&a.i32(0x164)==sword&&a.i32(0x16c)==s.battlePersistent.items.at(sword).view().u8(0x10),"Re-equip must restore actual weapon and hand category");
    check(s.banks.inventory->counts==originalBag.counts&&s.banks.inventory->slots==originalBag.slots,"Round trip must restore complete original bag");
    for(unsigned at=0x1f0;at<0x264;++at)check(m.u8(at)==original.view().u8(at),"Round trip must restore complete equipment-derived numbers");
    check(s.battlePersistent.random.used()==random,"Equipment menu must not consume RNG");replay(s,j,assets,root);
    // Move that same real sword to the other hand, then exercise its action.
    // This checks a changed hand/model consumer rather than only restoring the
    // startup actor image. No item or quantity is manufactured for the route.
    press(s,j,0x40000);press(s,j,0x100000);check(!m.i16(0x4e),"Remove before changing wielding hand");
    press(s,j,0x20000);press(s,j,0x40000);press(s,j,0x80000);press(s,j,0x100000);
    check(v.i32(0x6e18)==5&&!m.i16(0x4e)&&m.i16(0x50)==sword&&!a.i32(0x164)&&a.i32(0x168)==sword&&a.i32(0x160)==2,"Left-hand commit must refresh the actual weapon mask");
    replay(s,j,assets,root);
    const auto before=storyStateFingerprint(s);renderBattleStory(s,prepareBattleRenderAssets(s),BattleRenderMode::startupInspection);check(storyStateFingerprint(s)==before,"Equipment rendering must be read-only");
    press(s,j,0x400000);press(s,j,0x400000);check(v.i32(0x6e18)==1,"Equipment/Items Back must return to the real command menu");
    press(s,j,0x20000);press(s,j,0x100000);if(v.u8(0x7c4c)){for(int i=0;i<4;++i)tick(s,j);press(s,j,0x100000);}
    std::cout<<"SUBMIT frame="<<s.frame<<" command="<<a.i32(0x474)<<" play="<<a.i32(0x4d0)<<" status="<<a.u32(0xb4)<<" types="<<a.i32(0x16c)<<','<<a.i32(0x170)<<" target="<<a.u64(0x4a0)<<" mask="<<a.i32(0x160)<<'\n';
    bool active=false,returned=false,weaponUsed=false;for(int i=0;i<600&&!returned;++i){tick(s,j);
        // A hit reaction can run while the submitted command is still charging.
        // Observe the actual parent command, then its weapon and final return.
        active|=a.u8(0x504)&&a.i32(0x508)==10;weaponUsed|=active&&a.i32(0x17c)==sword;returned=active&&!a.u8(0x504);}
    std::cout<<"ATTACK frame="<<s.frame<<" active="<<active<<" returned="<<returned<<" weaponSeen="<<weaponUsed<<" hand="<<a.i32(0x174)<<" chosen="<<a.i32(0x178)<<" item="<<a.i32(0x17c)<<" mask="<<a.i32(0x160)<<" status="<<a.u32(0xb4)<<" types="<<a.i32(0x16c)<<','<<a.i32(0x170)<<" menu="<<v.i32(0x6e18)<<" action="<<a.i32(0x508)<<" depth="<<a.i32(0x608)<<'\n';
    check(active&&returned&&weaponUsed&&!s.retainedBoundary,"Real left-hand weapon attack must complete after equipment and return to battle");
    std::cout<<"Real Sol sword="<<sword<<" Remove/re-equip, right-to-left wielding, Items/command cancel, three active equipment save replays and left-hand attack return at "<<s.frame<<"; no injected inventory\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
