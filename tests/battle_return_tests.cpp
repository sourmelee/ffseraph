#include "battle_return.h"
#include "field_actors.h"
#include "field_runtime.h"
#include <iostream>

using namespace seraph;
namespace {
void require(bool ok,const char* why) {if(!ok) throw std::runtime_error(why);}
template<class F> void unsupported(F call) {
    try {call();}catch(const Unsupported&){return;}
    throw std::runtime_error("Expected retained unsupported ownership");
}
void owners(BattleSceneWork& scene,BattleControls& controls,bool selected=true) {
    scene.initialized=true;scene.widget=std::make_unique<BattleMenuWidget>();
    scene.widget->items={BattleSceneWork::listHandle,BattleSceneWork::autoModeHandle};
    scene.list=std::make_unique<BattleMenuList>();
    for(int i=0;i<4;++i) scene.list->buttons.push_back(std::make_unique<BattleMenuButton>());
    scene.list->buttons[1]->selected=selected;scene.autoMode=std::make_unique<BattleMenuButton>();
    scene.script.references=1;scene.script.bytes.data={11,22,33};
    for(unsigned i=0;i<6;++i) {
        scene.subWidgets[i]=std::make_unique<BattleMenuWidget>();scene.subLists[i]=std::make_unique<BattleMenuList>();
        scene.subLists[i]->id=20+int(i);scene.subLists[i]->visible=false;scene.subLists[i]->enabled=false;
        scene.subLists[i]->buttons.push_back(std::make_unique<BattleMenuButton>());
        scene.subLists[i]->buttons.back()->text="owned list text";controls.rows[i].values={1,2,3};
        controls.headings[i]=std::make_unique<BattleMenuButton>();
        controls.targetButtons[i].push_back(std::make_unique<BattleMenuButton>());
        scene.subWidgets[i]->items={100+i,200+i,400+i*16};
    }
    for(unsigned i=0;i<2;++i) {controls.actorSwitch[i]=std::make_unique<BattleMenuButton>();scene.subWidgets[0]->items.push_back(300+i);}
    controls.commands={{{"Attack","Select a target"}}};controls.enemies={"Goblin"};controls.language=4;
}
void exactOwnershipOrder() {
    BattleState battle;battle.words.fill(0xa5a5a5a5U);auto v=battle.view();
    for(unsigned offset:{0x6e38U,0x6e40U,0x6e48U,0x6e50U,0x6e58U,0x6e60U,0x6e70U}) v.put64(offset,0x12340000ULL+offset);
    const auto before=v.bytes();BattleSceneWork scene;BattleControls controls;owners(scene,controls);
    std::array<BattleMenuList*,6> borrowed{};for(unsigned i=0;i<6;++i) borrowed[i]=scene.subLists[i].get();
    BattleSceneEndWork work;std::vector<std::string> phases;unsigned bottomCalls=0,effectCalls=0,subFinalizers=0,listReleases=0;
    const BattleSceneEndServices services{
        [&]{++bottomCalls;require(scene.script.references==1 && scene.widget && v.u64(0x8bb8)!=0,"Bottom message did not release before battle scene owners");},
        [&]{++effectCalls;require(bottomCalls==1 && scene.script.references==1 && scene.widget,"Effects did not release before script/menu owners");},
        [&](const char* phase){
            phases.emplace_back(phase);
            if(phases.back()=="BattleSceneEnd.ReleaseScriptBuffer") require(scene.script.references==0 && scene.script.bytes.data.empty() && v.u64(0x8bb8)!=0,"Script reference release order changed");
            if(phases.back()=="BattleSceneEnd.saveAutoSelection") require(v.u8(0x6e35)==1 && scene.list && scene.widget,"Auto selection was observed after destroying its owner");
            if(phases.back()=="BattleSceneEnd.FinalizeMainWidget") require(!scene.widget && !scene.list && !scene.autoMode && scene.subWidgets[0],"Main widget did not own its two items or released subwidgets early");
            if(phases.back()=="BattleSceneEnd.FinalizeSubWidget") {
                const unsigned i=subFinalizers++;
                require(scene.subWidgets[i] && scene.subWidgets[i]->items.empty() && scene.subLists[i].get()==borrowed[i],"Borrowed sublist was deleted during widget finalization");
                require(scene.subLists[i]->buttons.empty() && controls.rows[i].values.empty() && !controls.headings[i] && controls.targetButtons[i].empty(),"Subwidget did not release attached payloads");
                if(i<5) require(!scene.subWidgets[i+1]->items.empty(),"Subwidgets did not finalize in ascending index order");
            }
            if(phases.back()=="BattleSceneEnd.DeleteSubWidgets") {
                require(subFinalizers==6,"Subwidget array deleted before all six finalizers");
                for(unsigned i=0;i<6;++i) {
                    require(!scene.subWidgets[i] && scene.subLists[i].get()==borrowed[i],"Sublist array died with borrowed widgets");
                    // A probe payload proves the later explicit Release calls
                    // execute even though Finalize already released the lists.
                    scene.subLists[i]->buttons.push_back(std::make_unique<BattleMenuButton>());controls.rows[i].values={99};
                }
            }
            if(phases.back()=="BattleSceneEnd.ReleaseSubList") {
                const unsigned i=listReleases++;
                require(scene.subLists[i].get()==borrowed[i] && scene.subLists[i]->buttons.empty() && controls.rows[i].values.empty(),"Explicit second borrowed-list Release was skipped");
                require(scene.subLists[i]->id==20+int(i) && !scene.subLists[i]->visible && !scene.subLists[i]->enabled,"List Release reset preserved base MenuItem fields");
                if(i<5) require(scene.subLists[i+1]->buttons.size()==1,"Explicit sublist releases did not run in ascending order");
            }
        }
    };
    endBattleScene(work,battle,scene,controls,services);
    std::vector<std::string> expected{"BattleSceneEnd.EndBottomMessage","BattleSceneEnd.ReleaseEffectWork","BattleSceneEnd.ReleaseScriptBuffer","BattleSceneEnd.clearPartyOverride","BattleSceneEnd.saveAutoSelection","BattleSceneEnd.FinalizeMainWidget"};
    for(int i=0;i<6;++i) expected.push_back("BattleSceneEnd.FinalizeSubWidget");
    expected.push_back("BattleSceneEnd.DeleteSubWidgets");for(int i=0;i<6;++i) expected.push_back("BattleSceneEnd.ReleaseSubList");expected.push_back("BattleSceneEnd.DeleteSubLists");
    require(phases==expected && work.completed && work.stage==20 && !scene.initialized && bottomCalls==1 && effectCalls==1 && subFinalizers==6 && listReleases==6,"BattleSceneEnd source phases differ");
    for(unsigned i=0;i<6;++i) require(!scene.subWidgets[i] && !scene.subLists[i],"Scene menu array retained its native owners");
    require(!controls.actorSwitch[0] && !controls.actorSwitch[1] && controls.commands[0][0]=="Attack" && controls.enemies[0]=="Goblin" && controls.language==4,"Scene finalization lost global labels or retained actor buttons");
    const auto after=v.bytes();
    for(unsigned i=0;i<before.data.size();++i) if(i!=0x6e35 && (i<0x8bb8 || i>=0x8bc0))
        require(before.u8(i)==after.u8(i),"Scene teardown changed BC aliases, result, actors or unrelated work");
    require(v.u64(0x8bb8)==0 && v.u8(0x6e35)==1,"BattleSceneEnd scalar writes differ");
    const auto phaseCount=phases.size();endBattleScene(work,battle,scene,controls,{});
    require(phases.size()==phaseCount && battle.view().bytes().data==after.data,"Completed scene finalization replayed mutations");
}
void autoOffAndSharedScriptReference() {
    BattleState battle;battle.view().put8(0x6e35,1);BattleSceneWork scene;BattleControls controls;owners(scene,controls,false);
    scene.script.references=2;BattleSceneEndWork work;endBattleScene(work,battle,scene,controls,{[]{},[]{},{}});
    require(!battle.view().u8(0x6e35) && scene.script.references==1 && scene.script.bytes.data==std::vector<std::uint8_t>({11,22,33}),"Auto=false was not persisted or shared BSC storage was prematurely freed");
}
void openEquipmentDoesNotBlockSceneEnd() {
    BattleState battle;auto v=battle.view();BattleSceneWork scene;BattleControls controls;owners(scene,controls);
    v.put64(0x6e50,BattleSceneWork::subListsHandle);v.put64(0x6e70,BattleSceneWork::subWidgetsHandle);
    v.put32(0x6fc8,2);v.put32(0x6fcc,0);v.put32(0x6fd0,UINT32_MAX);
    prepareBattleEquipmentList(controls,scene,battle,"Remove","Back");
    require(scene.subWidgets[5]->items==std::vector<std::uint64_t>{105,205} && v.u64(0x6e68)==500,
        "Equipment opens with one attached list, one Back button and a borrowed image reference");
    BattleSceneEndWork work;endBattleScene(work,battle,scene,controls,{[]{},[]{},{}});
    require(work.completed && !scene.subWidgets[5] && !scene.subLists[5] && !controls.headings[5],
        "BattleSceneEnd releases the open equipment menu");
}
void retainedUnknownItems() {
    for(bool main:{false,true}) {
        BattleState battle;BattleSceneWork scene;BattleControls controls;owners(scene,controls);BattleSceneEndWork work;
        auto& items=main?scene.widget->items:scene.subWidgets[0]->items;items.insert(items.begin()+1,9999);
        unsigned bottom=0,effects=0;const BattleSceneEndServices services{[&]{++bottom;},[&]{++effects;},{}};
        unsupported([&]{endBattleScene(work,battle,scene,controls,services);});
        require(!work.completed && work.stage==(main?5U:6U) && items.front()==9999 && bottom==1 && effects==1 && scene.script.references==0,"Unknown attached menu item did not retain its exact teardown stage");
        if(main) require(!scene.list && scene.autoMode && scene.widget,"Main-item boundary lost the following owner or recreated the released list");
        else require(scene.subLists[0] && scene.subLists[0]->buttons.empty() && controls.headings[0] && scene.subWidgets[1]->items.size()==3,"Subwidget boundary lost retained owners or deleted its borrowed list");
        const auto remaining=items;unsupported([&]{endBattleScene(work,battle,scene,controls,services);});
        require(items==remaining && bottom==1 && effects==1,"Retained teardown boundary replayed prior work");
        items.erase(items.begin()); // Explicitly remove this test-only foreign owner.
        endBattleScene(work,battle,scene,controls,services);
        require(work.completed && bottom==1 && effects==1,"Valid continuation replayed completed scene phases");
    }
}
void reloadBankScope() {
    FieldBanks banks(4);const std::array<int,6> flagCounts{128,512,96,512,32,32};
    for(int page=0;page<6;++page) {
        banks.setVariable(5,2,page);
        for(int bank=0;bank<6;++bank) for(int i=0;i<flagCounts[bank];++i) banks.setFlag(bank,i,((i+bank+page)%3)!=0);
        for(int i=0;i<80;++i) banks.setVariable(1,i,page*1000+i+1);
        for(int i=0;i<8;++i) banks.setVariable(4,i,page*100+i+1);
    }
    for(int i=0;i<128;++i) banks.setVariable(0,i,900+i);
    for(int i=0;i<24;++i) banks.setVariable(3,i,700+i);
    for(int i=0;i<32;++i) banks.setVariable(2,i,-100-i);
    banks.messageBank=7;banks.story=8;banks.language=5;banks.system5=31;banks.system6=1;banks.system7=43;
    banks.map=FieldMapReferences{};banks.map->values.fill(91);banks.controlMotion=FieldControlMotion{128,3,12,true};
    banks.inventory=std::make_shared<FieldItemInventory>();banks.inventory->counts[1][9]=123;
    banks.setVariable(5,2,-1);auto before=banks;banks.resetForReload();banks.resetForReload();
    require(banks.page()==-1 && banks.messageBank==before.messageBank && banks.story==before.story && banks.language==before.language && banks.system5==before.system5 && banks.system6==before.system6 && banks.system7==before.system7,"Reload reset page selector or special metadata");
    require(banks.map->values==before.map->values && banks.controlMotion->eventId==128 && banks.controlMotion->elapsed==3 && banks.controlMotion->duration==12 && banks.controlMotion->endedThisPass && banks.inventory==before.inventory && banks.inventory->counts[1][9]==123,"Reload replaced shared map, control or inventory owners");
    for(int i=0;i<512;++i) require(banks.variable(2,i)==(i<32?0:before.variable(2,i)),"Reload did not clear exactly work words0..31");
    for(int i=0;i<128;++i) require(banks.variable(0,i)==before.variable(0,i),"Reload changed a global variable");
    for(int i=0;i<24;++i) require(banks.variable(3,i)==before.variable(3,i),"Reload incorrectly performed MapSelect's bank3 clear");
    for(int page=0;page<6;++page) {
        banks.setVariable(5,2,page);before.setVariable(5,2,page);
        for(int bank=0;bank<6;++bank) for(int i=0;i<flagCounts[bank];++i) require(banks.flag(bank,i)==before.flag(bank,i),"Reload changed a persistent/global/map flag");
        for(int i=0;i<80;++i) require(banks.variable(1,i)==before.variable(1,i) && banks.variable(1,i)==banks.variable(2,32+80*page+i),"Reload lost persistent page/work aliases");
        for(int i=0;i<8;++i) require(banks.variable(4,i)==before.variable(4,i),"Reload changed page-local variables");
    }
    banks.setVariable(5,2,255);require(banks.page()==4,"Reload changed the base page");
}
void fieldImageDisposalAndReload() {
    struct Load {std::string prefix;int image,palette;};std::vector<Load> loads;
    FieldResources resources([&](const std::string& prefix,int image,int palette){loads.push_back({prefix,image,palette});FieldImage f;f.pixels={1,1,{1,2,3,255}};return f;});
    resources.loadSystemNumberImage();resources.setChipImage(0,12,3);resources.setChipImage(1,15,2);
    resources.setCharacterImage(3,7,1);resources.loadResourceImage(19,4);
    resources.palette.controllers.loadImage(43,true,2);resources.palette.controllers.loadImage(300,true,7);
    resources.palette.controllers.setChange(300,2,{10,20,30,40},15,3,true);
    const auto unrelated=resources.palette.controllers.controller(300);
    resources.disposeFieldSceneImages();
    require(resources.systemNumberImage() && resources.palette.controllers.texture(2).valid && resources.palette.controllers.texture(300).valid && resources.palette.controllers.texture(300).references==7,"FieldImageDispose released unrelated texture owners");
    require(resources.palette.controllers.controller(300).flags==unrelated.flags && resources.palette.controllers.controller(300).duration==unrelated.duration && resources.palette.controllers.controller(300).target.multiply==unrelated.target.multiply,"FieldImageDispose reset unrelated palette state");
    require(resources.palette.targets.mapChips==std::array<int,2>{-1,-1} && !resources.chips()[0] && !resources.chips()[1] && !resources.palette.controllers.texture(43).valid && !resources.palette.controllers.texture(108).valid && !resources.palette.controllers.texture(109).valid,"FieldImageDispose retained chip cache keys or payloads");
    require(resources.palette.targets.actors[3].imageInfo==-1 && resources.characters()[0].image==-1 && resources.resourceImages()[0].owners==0 && !resources.resourceImages()[0].asset,"FieldImageDispose retained field image ownership");
    const auto count=loads.size();resources.setChipImage(0,12,3);require(loads.size()==count+1 && resources.chips()[0] && resources.palette.controllers.texture(108).valid,"Same-key chip reload was incorrectly skipped after scene disposal");
    Bytes constants;constants.data.resize(0x100);unsigned commands=0;FieldActors actors(constants,resources,{[&](FieldActor&,int){++commands;},{}});
    auto& actor=actors.at(3);for(unsigned i=0;i<actor.words.size();++i) actor.words[i]=900+int(i);
    actor[FieldActor::id]=7;actor[FieldActor::image]=-1;actors.commands(3).fill(65);
    auto before=actor.words;const auto commandBefore=actors.commands(3);
    resources.palette.targets.actors[3]={7,-1,true};
    FieldEvent event{};event.header[1]=7;event.header[7]=0;event.header[43]=0;event.header[44]=33;event.header[45]=4;
    event.header[2]=1;event.header[3]=2;event.header[46]=3;event.header[54]=2;event.header[56]=1;
    actors.reloadImage(event);before[FieldActor::image]=actor[FieldActor::image];
    require(actor.words==before && actors.commands(3)==commandBefore && commands==0,"ReloadImage respawned an actor, changed position/direction/action or ran initialization commands");
    require(actor[FieldActor::image]>=0 && resources.characters()[std::size_t(actor[FieldActor::image])].image==33 && resources.characters()[std::size_t(actor[FieldActor::image])].palette==4 && resources.palette.targets.actors[3].eventId==7 && resources.palette.targets.actors[3].active,"ReloadImage did not restore actual resource ownership for the retained actor");
    const auto loaded=loads.size();actors.reloadImage(event);require(loads.size()==loaded && actor.words==before,"Repeated reload image duplicated ownership");
    event.header[1]=8;unsupported([&]{actors.reloadImage(event);});event.header[1]=7;event.header[7]=1;unsupported([&]{actors.reloadImage(event);});
    require(loads.size()==loaded && actor.words==before && commands==0,"Invalid reload actor fabricated a replacement");
}
}
int main() {
    try {exactOwnershipOrder();autoOffAndSharedScriptReference();openEquipmentDoesNotBlockSceneEnd();retainedUnknownItems();reloadBankScope();fieldImageDisposalAndReload();
        std::cout<<"6 grouped battle return/reload ownership contracts, 0 failures; source-derived, not whole ARM execution\n";return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
