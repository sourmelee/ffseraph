#include "story_save.h"
#include "help_story_evidence.h"
#include <iostream>
using namespace seraph;
void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(int argc,char** argv){try{
    check(argc==4,"Expected assets, fixture and temporary directory");const std::filesystem::path root=argv[1],path=argv[2],dir=argv[3];
    const auto source=readStoryCheckpoint(path);const auto messages=storyMessages(Bytes::load(root/"msg0.msd"),1);
    auto configure=[&](FieldStoryRuntime& s){const auto width=[](const std::string& t){return int(t.size())*10;};auto* owner=&s;s.fieldStringWidth=width;
        s.scene.sentenceLayout=[owner,&messages,width](int id,int w){return sentenceLines(fieldNameText(messages.records.at(id).text,owner->names),w,width);};
        s.scene.messageLayout=[owner,&messages,width](int bank,int id,int w){check(bank==0,"Message bank");const auto& m=messages.records.at(id);return FieldMessageContent{sentenceLines(fieldNameText(m.text,owner->names),w,width),fieldNameText(m.speaker,owner->names)};};};
    auto restore=[&](const StoryCheckpoint& c){StoryReplay replay(c,c.assets,10,root,configure);while(!replay.step()){}return replay.take();};
    auto s=restore(source);check(storyStateFingerprint(*s)==source.state,"Complete108 checkpoint verification");
    StoryJournal journal=source.journal;check(journal.inputs.back().keys==0x40000 && journal.inputs.back().repeat==32,"Exact archived108 walking suffix");
    journal.inputs.pop_back();journal.ticks-=32;
    // Independently reconstruct the verified checkpoint's input-ready prefix.
    // Finishing its sixth poisoned step still belongs to the retained boundary.
    s=std::make_unique<FieldStoryRuntime>(root,source.seed);configure(*s);
    for(const auto& a:journal.inputs)for(unsigned n=0;n<a.repeat;++n)check(!applyStoryInput(*s,a).service,"Verified prefix service");
    check(s->frame==9115,"Original returned-field prefix");
    auto tick=[&](unsigned keys=0,bool confirm=false){StoryInput a;a.keys=keys;a.confirm=confirm;journal.append(a);check(!applyStoryInput(*s,a).service,"Menu reached a new field service");};
    for(int i=0;i<30 && !s->canOpenFieldMenu();++i)tick();
    if(!s->canOpenFieldMenu())std::cerr<<"mode="<<s->scene.eventMode->current<<'/'<<s->scene.eventMode->next<<" actor="<<s->actors->at(0)[FieldActor::state]<<'/'<<s->actors->at(0)[FieldActor::action]<<'/'<<s->actors->at(0)[FieldActor::elapsed]<<'/'<<s->actors->at(0)[FieldActor::duration]<<" system5="<<s->banks.system5.value_or(0)<<'\n';
    check(s->canOpenFieldMenu(),"Returned-field checkpoint is not menu ready");
    const auto position=s->actors->at(0).words;const auto rng=s->battlePersistent.random.used();const auto fieldRng=s->randomDraws;const auto generation=s->mapGeneration;
    const auto money=s->scene.money->wallets;const auto inventory=s->banks.inventory->counts;
    StoryInput open;open.kind=StoryInput::Kind::fieldMenu;journal.append(open);applyStoryInput(*s,open);
    for(int i=0;i<20 && !s->fieldMenu.active();++i)tick();check(s->fieldMenu.active(),"Field ModeMenu did not open main menu");
    const auto frozen=s->actors->at(0).words;const auto traces=s->loop->trace().size();for(int i=0;i<10;++i)tick();
    check(s->fieldMenu.state.view().i32(4)==1,"Menu opening phase");
    auto capture=[&](const char* name){StoryCheckpoint c;c.assets=source.assets;c.layout=10;c.frame=s->frame;c.map=s->mapId;c.generation=s->mapGeneration;c.state=storyStateFingerprint(*s);c.journal=journal;writeStoryCheckpoint(dir/name,c);};
    capture("field-menu-main.ffs");
    tick(0x100000,true);check(!s->fieldMenu.notice.empty()&&s->fieldMenu.state.view().i32(0x40)==0,"Unavailable Items must remain navigable");tick();
    for(int i=0;i<3;++i){tick(0x80000);tick();}check(s->fieldMenu.state.view().i32(0x20)==5,"Status selection");
    tick(0x100000,true);tick();check(s->fieldMenu.state.view().i32(0x40)==1,"Status must select a party member first");
    tick(0x100000,true);tick();check(s->fieldMenu.state.view().i32(0x10)==6,"Status mode");
    auto show=[&]{const auto before=storyStateFingerprint(*s);const auto p=s->fieldMenu.presentation(s->scene.partyMembers->ids(),s->battlePersistent,s->memberTables,s->scene.money->wallets[0],[&](int id){return s->battleSystemMessage(id);});check(!p.text.empty()&&!p.sprites.rgba.empty(),"Status presentation");check(before==storyStateFingerprint(*s),"Menu drawing changed gameplay");};show();
    capture("field-menu-status.ffs");
    tick(0x40000);tick();check(s->fieldMenu.state.view().i32(0x3ec)==1,"Status equipment page");show();
    tick(0x80000);tick();check(s->fieldMenu.state.view().i32(0x38)==1,"Status next actual member");show();
    capture("field-menu-equipment.ffs");
    tick(0x80000);tick();check(s->fieldMenu.state.view().i32(0x38)==3,"Status must skip the absent party slot");show();
    tick(0x80000);tick();check(s->fieldMenu.state.view().i32(0x38)==0,"Status member wrap");
    check(s->actors->at(0).words==frozen&&s->loop->trace().size()==traces,"Menu must pause field actors and events");
    StoryCheckpoint c;c.assets=source.assets;c.layout=10;c.frame=s->frame;c.map=s->mapId;c.generation=s->mapGeneration;c.state=storyStateFingerprint(*s);c.journal=journal;
    const auto file=dir/"field-menu-roundtrip.ffs";writeStoryCheckpoint(file,c);auto loaded=restore(readStoryCheckpoint(file));check(storyStateFingerprint(*loaded)==c.state,"Active menu disk replay");s=std::move(loaded);
    tick(0x400000);tick();check(s->fieldMenu.state.view().i32(0x10)==0,"Status Back must return to main menu");
    tick(0x400000);for(int i=0;i<25;++i)tick();check(!s->fieldMenu.active()&&s->canOpenFieldMenu(),"Menu close did not resume the field");
    check(s->actors->at(0)[FieldActor::x]==position[FieldActor::x]&&s->actors->at(0)[FieldActor::y]==position[FieldActor::y],"Menu moved player");
    check(s->battlePersistent.random.used()==rng&&s->randomDraws==fieldRng&&s->mapGeneration==generation,"Menu advanced RNG/map");
    check(s->scene.money->wallets==money&&s->banks.inventory->counts==inventory,"Menu changed money/inventory");
    for(int i=0;i<20;++i)tick(0x40000);check(s->actors->at(0)[FieldActor::x]>position[FieldActor::x],"Field walking did not resume");
    std::cout<<"Actual108 checkpoint;original pause and return;Status/member/page navigation;unavailable screen;active-menu disk replay;read-only drawing;unchanged RNG/money/bag;walking resumes\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
