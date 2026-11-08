#include "battle_scene.h"
#include "battle_actors.h"
#include <algorithm>
#include <iostream>
#include <random>
#include <fstream>

using namespace seraph;
namespace {
void require(bool ok,const char* why) {if(!ok) throw std::runtime_error(why);}
FieldResources resources() {
    return FieldResources([](const auto&,int,int){FieldImage i;i.pixels={1,1,{10,20,30,255}};return i;});
}
FieldEffects effects() {
    return FieldEffects([](int,int)->std::shared_ptr<const EffectData>{return {};},[](int,int){return std::vector<std::array<int,2>>{};});
}
void textureRange() {
    auto r=resources();auto& p=r.palette.controllers;
    for(int i:{0,34,35,44,108,110,111,511}) {p.loadImage(i,true,7);p.setChange(i,1,{32,64,96,128},30,2,false);}
    r.setCharacterImage(0,5,2);r.setChipImage(0,1,0);require(r.loadResourceImage(7,2)==0,"Test resource allocation");
    p.setChange(44,1,{32,64,96,128},30,2,false);
    const auto before=p.controller(44);const auto oldImage=r.palette.targets.actors[0].imageInfo;
    r.initBattleTextureWork(35,512);
    require(r.referenceRange()==std::array<int,2>{35,511},"Texture bounds must clamp the inclusive upper limit");
    require(p.texture(34).valid && p.texture(34).references==7 && p.controller(34).duration==30,"Reserved textures below35 changed");
    for(int i:{35,44,108,110,111,511}) require(!p.texture(i).valid && !p.texture(i).references,"Battle texture was not released");
    require(p.controller(44).flags==before.flags && p.controller(44).duration==before.duration && p.controller(44).target.multiply==before.target.multiply,"Texture release reset unrelated PaletteCtrl");
    require(p.texture(44).color.multiply==std::array<float,4>{1,1,1,1},"MtxTexture color release defaults");
    require(r.characters()[0].owners==1 && r.characters()[0].image==5 && !r.characters()[0].asset && r.palette.targets.actors[0].imageInfo==oldImage,"Field registry metadata was discarded with texture ownership");
    require(!r.chips()[0] && r.palette.targets.mapChips[0]==1 && r.resourceImages()[0].owners==1 && !r.resourceImages()[0].asset,"Field chip/resource metadata release differs");
    p.loadImage(511,true,3);r.initBattleTextureWork(600,512);
    require(p.texture(511).valid && r.referenceRange()==std::array<int,2>{600,511},"Empty manager range released a texture");
    r.initBattleTextureWork(-7,0);require(!p.texture(0).valid && p.texture(34).valid,"Lower bound/one-slot inclusive release differs");
}
void managerOwnership() {
    auto e=effects();const auto object=e.objectPool.allocate(),controller=e.controllerPool.allocate();
    require(object==31 && controller==255 && e.animationPool.allocate()==1023 && e.particlePool.allocate()==511,"Original reverse free-list allocation order");
    auto definition=std::make_shared<EffectData>();std::weak_ptr<const EffectData> lifetime=definition;
    e.controllers[controller].data=definition;e.controllers[controller].boundObjects={object};definition.reset();
    e.active={controller};e.textureReferences.push_back({2,3,0});
    e.records[2].state=9;e.records[2].controller=controller;e.present[2]=1;e.actorObject[2]=object;
    e.initBattleManagers();
    require(lifetime.expired() && e.active.empty() && e.textureReferences.empty(),"Native effect payload ownership leaked");
    require(e.records[2].state==9 && e.records[2].controller==controller && e.present[2]==1 && e.actorObject[2]==object,"InitEffectWork improperly reset field actor/record work");
    require(e.objectPool.free.size()==32 && e.controllerPool.free.size()==256 && e.animationPool.free.size()==1024 && e.particlePool.free.size()==512,"Original manager capacities changed");
    require(e.objectPool.used.empty() && e.controllerPool.used.empty() && e.animationPool.used.empty() && e.particlePool.used.empty(),"Allocator used list survived reset");
    require(e.objectPool.allocate()==31 && e.controllerPool.allocate()==255 && e.animationPool.allocate()==1023 && e.particlePool.allocate()==511,"Reset allocator order changed");
}
void persistentCommands() {
    BattlePersistentState g;
    for(int i=0;i<21;++i) {
        auto v=g.members[i].view();for(unsigned at=0;at<v.size();++at) v.put8(at,0x6d);
        for(unsigned cell=0;cell<4;++cell) v.put16(0x4ac+cell*2,std::array<unsigned,4>{0,1,4,0xffff}[cell]);
    }
    const auto before=g.members.at(0).words;const auto* owner=&g.members.at(0);
    initBattleSceneMemberWork(g);
    require(&g.members.at(0)==owner,"Persistent member owner replaced");
    for(const auto& [id,m]:g.members) {
        (void)id;const auto v=m.view();require(v.u16(0x494)==0xffff && v.u32(0x49c)==UINT32_MAX,"Memory-off command sentinels not reset");
        require(v.u16(0x4b4)==0x6d6d && v.u16(0x4b6)==0xffff && v.u16(0x4b8)==0xffff && v.u16(0x4ba)==0xffff,"Typed target sentinel condition differs");
        require(v.u16(0x4bc)==0x6d6d && v.u16(0x4be)==0x6d6d && !v.u16(0x4c0) && v.u16(0x4c2)==0x6d6d,"Only type4 clears remembered command payload");
        for(unsigned at=0;at<0x494;++at) require(v.u8(at)==0x6d,"Scene entry mutated stats/identity/equipment");
    }
    g.members.at(0).words=before;g.configCommandMemory=1;initBattleSceneMemberWork(g);
    require(g.members.at(0).view().u16(0x494)==0x6d6d && g.members.at(0).view().u32(0x49c)==0x6d6d6d6d && !g.members.at(0).view().u16(0x4c0),"Memory-on sentinel exception suppressed shared typed reset");
}
void scalarImages() {
    BattleState b;std::mt19937 rng(20261006);for(auto& w:b.words) w=rng();const auto before=b.view().bytes();
    initBattleSceneCommandWork(b);initBattleScriptImage(b);initBattleSceneScalarWork(b);
    const auto v=b.view();
    require(v.u32(0x6e80)==0 && v.u32(0x6e84)==UINT32_MAX && v.u32(0x6f80)==UINT32_MAX && !v.u32(0x6f84) && !v.u32(0x6fc0),"Command IDs/enable work differs");
    require(v.u32(0x6fcc)==UINT32_MAX && v.u32(0x79c8)==UINT32_MAX && !v.u32(0x79cc) && !v.u32(0x7c48),"Command sublist sentinel/enable spans differ");
    for(unsigned row=0;row<32;++row) {
        const unsigned at=0x81cc+0x2c*row;require(v.u32(at)==UINT32_MAX && v.u32(at+0x18)==255 && v.u32(at+0x28)==UINT32_MAX,"Script record sentinel/disabled type differs");
    }
    require(!v.u32(0x874c) && !v.u32(0x89c8) && !v.u64(0x8b92),"Battle flag/hook work reset differs");
    require(v.u64(0x8130)==0xffffffffULL && v.u64(0x8138)==UINT64_MAX && v.u32(0x8168)==UINT32_MAX && v.u16(0x7d78)==256,"Input/screen initial aliases differ");
    require(v.u16(0x6e0c)==1 && v.u16(0x6e7b)==1 && v.u8(0x6e34)==1 && v.u64(0x6de8)==0 && v.u64(0x158)==0,"Scene/wait/screen tail defaults differ");
    for(unsigned at:{0x6e35U,0x7dbcU,0x7dc4U,0x7dd4U,0x7de8U,0x8bc0U,0x8bb0U,0x6fc4U,0x8b9aU,0x81c4U})
        require(v.u8(at)==before.u8(at),"Scene reset changed a preserved byte");
}
void sourceImages(const std::filesystem::path& path) {
    std::ifstream input(path);std::string magic;std::getline(input,magic);
    require(magic=="SERAPH_BATTLE_SCENE_SOURCE_V1","Scene source projection format");
    struct Store {std::string kind;unsigned at,size;std::uint64_t value;};std::vector<Store> stores;Store store;
    while(input>>store.kind>>std::hex>>store.at>>std::dec>>store.size>>std::hex>>store.value) stores.push_back(store);
    require(input.eof() && stores.size()>300,"Scene source store inventory");
    std::mt19937 rng(20261006);
    for(unsigned row=0;row<32;++row) {
        BattleState actual;for(auto& word:actual.words) word=rng();auto expected=actual;auto v=expected.view();
        for(const auto& s:stores) for(unsigned i=0;i<s.size;++i)
            v.put8(s.at+i,s.kind=="fill"?s.value:(s.value>>(8*i)));
        initBattleSceneCommandWork(actual);initBattleScriptImage(actual);initBattleSceneScalarWork(actual);
        require(actual.words==expected.words,"Full BattleClass image differs from original direct source stores");
    }
    std::cout<<"32 randomized complete-image source projections, "<<stores.size()<<" source stores, 0 failures; not ARM execution\n";
}
void sceneOwnership(const std::filesystem::path& root) {
    const auto localized=Bytes::load(root/"system_message.msd");
    const auto messages=battleSystemMessages(localized,1);
    require(messages.at(471)=="AUTO" && messages.at(469)=="PAUSE" && messages.at(470)=="ESCAPE" && messages.at(502)=="Auto Mode","Actual battle labels/locale differ");
    const auto scriptMessages=battleScriptMessages(localized,1);
    require(scriptMessages.at(49)=="Failed." && scriptMessages.at(51)!=messages.at(51),"BSC messages must use their own localized section");
    const auto script=Bytes::load(root/"bsc.dat");BattleSceneWork owner;BattleState b;BattlePersistentState game;auto r=resources();auto e=effects();
    b.view().put32(0x8bc0,1000);b.setAutoOn(1);initBattleSceneActorPrefix(b,3,5);
    unsigned loads=0;std::vector<int> labelCalls;BattleSceneServices services;
    services.loadScript=[&]{++loads;return script;};
    services.parsedSystemMessage=[&](int id){labelCalls.push_back(id);return messages.at(std::size_t(id));};
    services.rawSystemMessage=[&](int id){labelCalls.push_back(id);return messages.at(std::size_t(id));};
    initBattleSceneAfterActorPrefix(owner,b,game,r,e,services);
    require(owner.initialized && loads==1 && owner.script.references==1 && owner.script.bytes.data==script.data,"Real script buffer ownership not installed");
    require(labelCalls==std::vector<int>{471,469,470,502},"Menu label call order differs");
    require(owner.phases==std::vector<std::string>{"InitEffectWork.textures35..511","InitEffectWork.managers","CommandWork","LoadBattleScript","ScalarWork","PersistentCommandWork","FormationScriptCheck","MenuWidget.list.autoMode","SubLists6","SubWidgets6","BattleSceneInit.complete"},"Original lifecycle order differs");
    require(b.view().u32(0x8bc0)==1000 && b.view().u32(0x8bb0)==3 && b.autoOn()==1 && b.view().u32(0)==0,"Original script/return/Auto/scene state differs");
    require(owner.list->buttons.size()==4 && owner.list->buttons[1]->selected && owner.list->rect==std::array<int,4>{586,275,160,109} && owner.list->motionStep==24 && owner.list->motionTarget==-100,"Original slide-list/menu ownership differs");
    require(owner.widget->items==std::vector<std::uint64_t>{2,3} && !owner.autoMode->active && !owner.autoMode->visible && owner.autoMode->touch,"Widget attachments/Auto Mode defaults differ");
    for(unsigned i=0;i<6;++i) require(owner.subLists[i] && owner.subLists[i]->initialized && owner.subWidgets[i] && owner.subWidgets[i]->initialized,"Six per-command menus/widgets not allocated");
    require(b.view().u64(0x6e38)==1 && b.view().u64(0x6e40)==2 && b.view().u64(0x6e48)==3 && b.view().u64(0x6e50)==4 && b.view().u64(0x6e70)==5,"Portable scene owner handles differ");
    auto original=owner.script.bytes.data.data();owner.script.load([&]()->Bytes{throw std::runtime_error("Unexpected second file load");});
    require(owner.script.references==2 && owner.script.bytes.data.data()==original,"Script Load must share existing bytes");
    owner.script.release();require(owner.script.references==1 && !owner.script.bytes.data.empty(),"Script released while another user owns it");
    owner.script.release();require(!owner.script.references && owner.script.bytes.data.empty(),"Last script reference did not release buffer");
    bool rejected=false;try{initBattleSceneAfterActorPrefix(owner,b,game,r,e,services);}catch(const Unsupported&){rejected=true;}
    require(rejected && loads==1,"Duplicate scene setup reloaded/reallocated work");
    // The first word at record+8 is signed; a negative formation entry disables
    // the script. It must not be treated as an opcode or executed here.
    auto invalid=script;const auto entry=mainEntry(invalid,0,1000);invalid.data[entry.record+8]=0xff;
    BattleSceneWork other;services.loadScript=[&]{return invalid;};b.view().put32(0x8bc0,1000);
    initBattleSceneAfterActorPrefix(other,b,game,r,e,services);require(!b.view().u32(0x8bc0),"Negative formation script header not disabled");
    std::cout<<"SCENE script1000 record="<<entry.record<<" pc="<<entry.pc<<" bytes="<<script.data.size()<<" labels=AUTO,PAUSE,ESCAPE,Auto Mode owners=widget/list/autoMode/6lists/6widgets\n";
}
}
int main(int argc,char** argv) {
    try {
        require(argc==3,"Expected original retail assets and scene source projection");textureRange();managerOwnership();persistentCommands();scalarImages();sceneOwnership(argv[1]);sourceImages(argv[2]);
        std::cout<<"5 grouped source/ownership contracts, 0 failures; no whole-ARM scene claim\n";return 0;
    } catch(const std::exception& e) {std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
